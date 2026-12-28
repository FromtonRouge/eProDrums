// ============================================================
// 
// This file is a part of the eProDrums rock band project
// 
// Copyright (C) 2012 by Vissale Neang <fromtonrouge at gmail dot com>
// 
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License as
// published by the Free Software Foundation; either version 2 of
// the License or (at your option) version 3 or any later version
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
// 
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
// 
// ============================================================ 
#include "McpServer.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QTimer>
#include <QtCore/QUrl>
#include <QtCore/QUuid>
#include <QtNetwork/QHostAddress>
#include <QtNetwork/QTcpServer>
#include <QtNetwork/QTcpSocket>

#include <algorithm>

namespace
{
	const int MAX_HEADER_SIZE(16*1024);
	const int MAX_BODY_SIZE(1024*1024);
	const size_t MAX_CONNECTIONS(50);
	const size_t MAX_EVENTS(200);
	const char* const PATH("/mcp");
	const QStringList VERSIONS({"2025-06-18", "2025-03-26", "2024-11-05"}); // The last one first

	const char* const MODERN_VERSION("2026-07-28"); // Without session: each request gives its version
	const char* const META("_meta");
	const char* const META_VERSION("io.modelcontextprotocol/protocolVersion");
	const char* const META_SUBSCRIPTION("io.modelcontextprotocol/subscriptionId");
	const char* const META_SERVER("io.modelcontextprotocol/serverInfo");
	const char* const EXTENSION_EVENTS("io.modelcontextprotocol/events");
	const int LIST_LIFETIME(5*60*1000);
	const int HEARTBEAT_STEP(1000);
	const int DEFAULT_HEARTBEAT(30000);
	const int MIN_HEARTBEAT(5000);
	const int MAX_HEARTBEAT(60000);
	const int POLL_TIME(2000);

	enum JsonRpcError
	{
		PARSE_ERROR = -32700,
		INVALID_REQUEST = -32600,
		METHOD_NOT_FOUND = -32601,
		INVALID_PARAMS = -32602,
		HEADER_MISMATCH = -32020,
		UNSUPPORTED_VERSION = -32022,
		EVENT_NOT_FOUND = -32023,
		EVENT_UNSUPPORTED = -32026
	};

	/// @return Value of a header, which can be in base 64
	QString decodeHeader(const QByteArray& value)
	{
		const QByteArray begin("=?base64?");
		const QByteArray end("?=");
		if (value.size()>=begin.size()+end.size() && value.startsWith(begin) && value.endsWith(end))
		{
			return QString::fromUtf8(QByteArray::fromBase64(value.mid(begin.size(), value.size()-begin.size()-end.size())));
		}
		return QString::fromLatin1(value);
	}

	QByteArray toMessage(const QJsonObject& object)
	{
		return "data: "+QJsonDocument(object).toJson(QJsonDocument::Compact)+"\n\n";
	}

	QByteArray getStatusText(int status)
	{
		switch (status)
		{
		case 200: return "OK";
		case 202: return "Accepted";
		case 400: return "Bad Request";
		case 403: return "Forbidden";
		case 404: return "Not Found";
		case 405: return "Method Not Allowed";
		case 411: return "Length Required";
		case 413: return "Content Too Large";
		case 415: return "Unsupported Media Type";
		default: return "Error";
		}
	}

	bool isLocal(const QString& host)
	{
		return host=="127.0.0.1" || host.compare("localhost", Qt::CaseInsensitive)==0;
	}
}

McpServer::McpServer(QObject* pParent): QObject(pParent),
	_pServer(new QTcpServer(this)),
	_lastEvent(0),
	_eventToken(QUuid::createUuid().toString(QUuid::Id128).left(12)),
	_pHeartbeat(new QTimer(this))
{
	_pHeartbeat->setInterval(HEARTBEAT_STEP);
	connect(_pHeartbeat, &QTimer::timeout, this, &McpServer::onHeartbeat);
	connect(_pServer, &QTcpServer::newConnection, this, &McpServer::onConnection);
}

McpServer::~McpServer()
{
	stop();
}

void McpServer::addTool(const QString& name, const QString& description, const QJsonObject& schema, bool bReadOnly, const Handler& handler, bool bDestructive)
{
	_tools.push_back(Tool{name, description, schema, bReadOnly, handler, bDestructive});
}

QString McpServer::start(int port)
{
	stop();
	return _pServer->listen(QHostAddress::LocalHost, quint16(port)) ? QString() : _pServer->errorString();
}

void McpServer::stop()
{
	_pServer->close();
	std::map<QTcpSocket*, Connection> connections;
	connections.swap(_connections);
	_pHeartbeat->stop();
	for (const auto& connection : connections)
	{
		connection.first->disconnect(this);
		if (connection.second.bStream)
		{
			// The end is normal, the program must not think that the connection is lost
			const QJsonObject result{{"resultType", "complete"}, {META, QJsonObject{{META_SUBSCRIPTION, connection.second.stream.id}}}};
			connection.first->write(toMessage(QJsonObject{{"jsonrpc", "2.0"}, {"id", connection.second.stream.id}, {"result", result}}));
			connection.first->flush();
			connection.first->disconnectFromHost();
		}
		else
		{
			connection.first->abort();
		}
		connection.first->deleteLater();
	}
}

bool McpServer::isRunning() const
{
	return _pServer->isListening();
}

QString McpServer::getAddress() const
{
	return QString("http://127.0.0.1:%1%2").arg(isRunning() ? _pServer->serverPort() : DEFAULT_PORT).arg(PATH);
}

void McpServer::onConnection()
{
	while (QTcpSocket* pSocket = _pServer->nextPendingConnection())
	{
		if (_connections.size()>=MAX_CONNECTIONS)
		{
			pSocket->abort();
			pSocket->deleteLater();
			continue;
		}
		_connections[pSocket];
		connect(pSocket, &QTcpSocket::readyRead, this, [this, pSocket]() {onReceived(pSocket);});
		connect(pSocket, &QTcpSocket::disconnected, this, [this, pSocket]()
		{
			_connections.erase(pSocket);
			pSocket->deleteLater();
		});
	}
}

bool McpServer::isAllowed(const Headers& headers) const
{
	// A web page can send requests to this computer, with its own address or with a fake name for 127.0.0.1
	const auto host = headers.find("host");
	const QUrl hostUrl(host==headers.end() ? QString() : "http://"+QString::fromLatin1(host->second));
	if (!isLocal(hostUrl.host()) || hostUrl.port(80)!=_pServer->serverPort())
	{
		return false;
	}
	const auto origin = headers.find("origin");
	return origin==headers.end() || isLocal(QUrl(QString::fromLatin1(origin->second)).host());
}

void McpServer::onReceived(QTcpSocket* pSocket)
{
	const auto it = _connections.find(pSocket);
	if (it==_connections.end())
	{
		return;
	}
	Connection& rConnection = it->second;
	rConnection.buffer += pSocket->readAll();
	if (rConnection.bBusy)
	{
		if (rConnection.buffer.size()>MAX_BODY_SIZE)
		{
			pSocket->abort();
		}
		return;
	}

	const int headerSize = int(rConnection.buffer.indexOf("\r\n\r\n"));
	if (headerSize<0 || headerSize>MAX_HEADER_SIZE)
	{
		if (rConnection.buffer.size()>MAX_HEADER_SIZE)
		{
			send(pSocket, 400, QByteArray(), QByteArray(), true);
		}
		return;
	}

	const QList<QByteArray>& lines = rConnection.buffer.left(headerSize).split('\n');
	const QList<QByteArray>& request = lines[0].trimmed().split(' ');
	Headers headers;
	for (int i=1; i<lines.size(); ++i)
	{
		const int colon = int(lines[i].indexOf(':'));
		if (colon>0)
		{
			headers[lines[i].left(colon).trimmed().toLower()] = lines[i].mid(colon+1).trimmed();
		}
	}
	if (request.size()!=3)
	{
		send(pSocket, 400, QByteArray(), QByteArray(), true);
		return;
	}
	if (!isAllowed(headers))
	{
		send(pSocket, 403, QByteArray(), QByteArray(), true);
		return;
	}
	if (request[1]!=PATH && request[1]!=QByteArray(PATH)+'/')
	{
		send(pSocket, 404, QByteArray(), QByteArray(), true);
		return;
	}
	if (request[0]!="POST") // The events are in the reply of a request, and there is no session to delete
	{
		send(pSocket, 405, QByteArray(), "Allow: POST\r\n", true);
		return;
	}
	if (!headers["content-type"].toLower().startsWith("application/json")) // A web page can't send it without a permission
	{
		send(pSocket, 415, QByteArray(), QByteArray(), true);
		return;
	}
	bool bLength = false;
	const int length = headers["content-length"].toInt(&bLength);
	if (!bLength || length<0 || headers.count("transfer-encoding")>0)
	{
		send(pSocket, 411, QByteArray(), QByteArray(), true);
		return;
	}
	if (length>MAX_BODY_SIZE)
	{
		send(pSocket, 413, QByteArray(), QByteArray(), true);
		return;
	}
	if (rConnection.buffer.size()<headerSize+4+length)
	{
		if (headers["expect"].toLower()=="100-continue" && rConnection.buffer.size()==headerSize+4)
		{
			pSocket->write("HTTP/1.1 100 Continue\r\n\r\n");
		}
		return;
	}
	const QByteArray body = rConnection.buffer.mid(headerSize+4, length);
	rConnection.buffer.remove(0, headerSize+4+length);
	rConnection.bBusy = true;
	process(pSocket, headers, body);
}

void McpServer::process(QTcpSocket* pSocket, const Headers& headers, const QByteArray& body)
{
	QJsonParseError parseError;
	const QJsonDocument& document = QJsonDocument::fromJson(body, &parseError);
	if (parseError.error!=QJsonParseError::NoError)
	{
		sendError(pSocket, QJsonValue(), PARSE_ERROR, parseError.errorString());
		return;
	}
	const QJsonObject& request = document.object();
	const QJsonValue id = request["id"];
	if (!request["method"].isString())
	{
		if (request.contains("result") || request.contains("error")) // Reply to a request that was not sent
		{
			send(pSocket, 202);
			return;
		}
		sendError(pSocket, id, INVALID_REQUEST, "One request is expected");
		return;
	}
	if (!request.contains("id")) // Notification
	{
		send(pSocket, 202);
		return;
	}

	if (!checkVersion(pSocket, headers, request))
	{
		return;
	}
	const bool bModern = _connections[pSocket].bModern;
	const QString method = request["method"].toString();
	const QJsonObject params = request["params"].toObject();
	const auto sendList = [this, pSocket, id, bModern](QJsonObject result, int lifetime)
	{
		if (bModern)
		{
			result["ttlMs"] = lifetime;
			result["cacheScope"] = "private";
		}
		sendResult(pSocket, id, result);
	};
	if (bModern && method=="server/discover")
	{
		sendList(QJsonObject{{"supportedVersions", QJsonArray::fromStringList(QStringList(MODERN_VERSION)+VERSIONS)}, {"capabilities", getCapabilities(true)}, {"instructions", _instructions}}, LIST_LIFETIME);
	}
	else if (bModern && method=="subscriptions/listen")
	{
		listen(pSocket, id, params);
	}
	else if (bModern && method.startsWith("events/"))
	{
		processEvents(pSocket, id, method, params);
	}
	else if (!bModern && method=="initialize")
	{
		const QString version = params["protocolVersion"].toString();
		sendResult(pSocket, id, QJsonObject
		{
			{"protocolVersion", VERSIONS.contains(version) ? version : VERSIONS.first()},
			{"capabilities", getCapabilities(false)},
			{"serverInfo", getInfo()},
			{"instructions", _instructions}
		});
	}
	else if (!bModern && method=="ping")
	{
		sendResult(pSocket, id, QJsonObject());
	}
	else if (method=="tools/list")
	{
		QJsonArray tools;
		for (const Tool& tool : _tools)
		{
			tools.append(QJsonObject{{"name", tool.name}, {"description", tool.description}, {"inputSchema", tool.schema},
					{"annotations", QJsonObject{{"readOnlyHint", tool.bReadOnly}, {"destructiveHint", tool.bDestructive}, {"openWorldHint", false}}}});
		}
		sendList(QJsonObject{{"tools", tools}}, LIST_LIFETIME);
	}
	else if (method=="prompts/list")
	{
		QJsonArray prompts;
		for (const Prompt& prompt : _prompts)
		{
			QJsonArray promptArguments;
			for (const PromptArgument& argument : prompt.arguments)
			{
				promptArguments.append(QJsonObject{{"name", argument.name}, {"description", argument.description}, {"required", false}});
			}
			prompts.append(QJsonObject{{"name", prompt.name}, {"title", prompt.title}, {"description", prompt.description}, {"arguments", promptArguments}});
		}
		sendList(QJsonObject{{"prompts", prompts}}, LIST_LIFETIME);
	}
	else if (method=="prompts/get")
	{
		getPrompt(pSocket, id, params);
	}
	else if (method=="resources/list")
	{
		QJsonArray resources;
		for (const Resource& resource : _resources)
		{
			resources.append(QJsonObject{{"uri", resource.uri}, {"name", resource.name}, {"description", resource.description}, {"mimeType", "application/json"}});
		}
		sendList(QJsonObject{{"resources", resources}}, LIST_LIFETIME);
	}
	else if (method=="resources/templates/list")
	{
		sendList(QJsonObject{{"resourceTemplates", QJsonArray()}}, LIST_LIFETIME);
	}
	else if (method=="resources/read")
	{
		readResource(pSocket, id, params["uri"].toString());
	}
	else if (method=="tools/call")
	{
		callTool(pSocket, id, params);
	}
	else
	{
		sendError(pSocket, id, METHOD_NOT_FOUND, "Unknown method: "+method, QJsonObject(), bModern ? 404 : 200);
	}
}

bool McpServer::checkVersion(QTcpSocket* pSocket, const Headers& headers, const QJsonObject& request)
{
	Connection& rConnection = _connections[pSocket];
	rConnection.bModern = false;
	const QString method = request["method"].toString();
	const QJsonObject params = request["params"].toObject();
	const QJsonValue id = request["id"];
	const QJsonValue version = params[META].toObject().value(META_VERSION);
	const auto getHeader = [&headers](const char* pName)
	{
		const auto it = headers.find(pName);
		return it==headers.end() ? QString() : decodeHeader(it->second);
	};
	const QString headerVersion = getHeader("mcp-protocol-version");
	if (version.isUndefined() && headerVersion!=MODERN_VERSION)
	{
		return true; // A version with a session
	}

	rConnection.bModern = true;
	const auto refuse = [&](const QString& name, const QString& header, const QString& expected)
	{
		if (header==expected)
		{
			return false;
		}
		sendError(pSocket, id, HEADER_MISMATCH, QString("Header mismatch: %1 is \"%2\", the request has \"%3\"").arg(name, header, expected), QJsonObject(), 400);
		return true;
	};
	if (refuse("MCP-Protocol-Version", headerVersion, version.toString()))
	{
		return false;
	}
	if (headerVersion!=MODERN_VERSION)
	{
		sendError(pSocket, id, UNSUPPORTED_VERSION, "Unsupported protocol version", QJsonObject{{"supported", QJsonArray::fromStringList(QStringList(MODERN_VERSION)+VERSIONS)}, {"requested", headerVersion}}, 400);
		return false;
	}
	if (refuse("Mcp-Method", getHeader("mcp-method"), method))
	{
		return false;
	}
	static const QStringList WITH_NAME({"tools/call", "prompts/get", "events/poll", "events/stream", "events/subscribe", "events/unsubscribe"});
	const bool bUri = method=="resources/read";
	return (!bUri && !WITH_NAME.contains(method)) || !refuse("Mcp-Name", getHeader("mcp-name"), params[bUri ? "uri" : "name"].toString());
}

void McpServer::callTool(QTcpSocket* pSocket, const QJsonValue& id, const QJsonObject& params)
{
	const QString name = params["name"].toString();
	const auto it = std::find_if(_tools.begin(), _tools.end(), [&name](const Tool& tool) {return tool.name==name;});
	if (it==_tools.end())
	{
		sendError(pSocket, id, INVALID_PARAMS, "Unknown tool: "+name);
		return;
	}

	// The arguments that do not exist are often a mistake in the name of the right one
	const QJsonObject arguments = params["arguments"].toObject();
	const QJsonObject properties = it->schema.value("properties").toObject();
	QString error;
	for (const QString& key : arguments.keys())
	{
		if (!properties.contains(key))
		{
			error = QString("Unknown argument \"%1\", expected: %2").arg(key, properties.keys().join(", "));
		}
	}

	const QPointer<QTcpSocket> pTarget(pSocket); // The program can disconnect before the end
	const QPointer<McpServer> pThis(this);
	const Reply reply = [pThis, pTarget, id](const QJsonObject& result, const QString& toolError)
	{
		if (pThis && pTarget)
		{
			QJsonObject object = result;
			const QJsonValue image = object.take("image_png");
			const QString text = toolError.isEmpty() ? QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact)) : toolError;
			QJsonArray content({QJsonObject{{"type", "text"}, {"text", text}}});
			if (image.isString())
			{
				content.append(QJsonObject{{"type", "image"}, {"data", image}, {"mimeType", "image/png"}});
			}
			pThis->sendResult(pTarget, id, QJsonObject
			{
				{"content", content},
				{"isError", !toolError.isEmpty()}
			});
		}
	};
	for (const QJsonValue& required : it->schema.value("required").toArray()) // Not []: it adds the missing key, and this schema is sent to the assistants
	{
		if (error.isEmpty() && !arguments.contains(required.toString()))
		{
			error = QString("The argument \"%1\" is missing").arg(required.toString());
		}
	}
	if (error.isEmpty() && _guard)
	{
		error = _guard(name, it->bReadOnly);
	}
	if (!error.isEmpty())
	{
		reply(QJsonObject(), error);
		return;
	}
	emit signalCalled(name);
	_pCaller = pSocket;
	it->handler(arguments, reply);
	_pCaller.clear();
}

void McpServer::addPrompt(const QString& name, const QString& title, const QString& description, const PromptArguments& arguments, const std::function<QString(const QJsonObject&)>& createText)
{
	_prompts.push_back(Prompt{name, title, description, arguments, createText});
}

void McpServer::getPrompt(QTcpSocket* pSocket, const QJsonValue& id, const QJsonObject& params)
{
	const QString name = params["name"].toString();
	const auto it = std::find_if(_prompts.begin(), _prompts.end(), [&name](const Prompt& prompt) {return prompt.name==name;});
	if (it==_prompts.end())
	{
		sendError(pSocket, id, INVALID_PARAMS, "Unknown prompt: "+name);
		return;
	}
	const QJsonObject message{{"role", "user"}, {"content", QJsonObject{{"type", "text"}, {"text", it->createText(params["arguments"].toObject())}}}};
	sendResult(pSocket, id, QJsonObject{{"description", it->description}, {"messages", QJsonArray({message})}});
}

void McpServer::addResource(const QString& uri, const QString& name, const QString& description, const QString& tool, const QJsonObject& arguments)
{
	_resources.push_back(Resource{uri, name, description, tool, arguments});
}

void McpServer::readResource(QTcpSocket* pSocket, const QJsonValue& id, const QString& uri)
{
	const auto it = std::find_if(_resources.begin(), _resources.end(), [&uri](const Resource& resource) {return resource.uri==uri;});
	const auto itTool = it==_resources.end() ? _tools.end() : std::find_if(_tools.begin(), _tools.end(), [&it](const Tool& tool) {return tool.name==it->tool;});
	if (itTool==_tools.end())
	{
		sendError(pSocket, id, INVALID_PARAMS, "Resource not found", QJsonObject{{"uri", uri}});
		return;
	}
	const bool bModern = _connections[pSocket].bModern;
	const QPointer<QTcpSocket> pTarget(pSocket);
	const QPointer<McpServer> pThis(this);
	itTool->handler(it->arguments, [pThis, pTarget, id, uri, bModern](const QJsonObject& result, const QString& error)
	{
		if (pThis && pTarget)
		{
			// An error is also a state: for example, no exercise is played
			const QJsonObject content = error.isEmpty() ? result : QJsonObject{{"nothing", error}};
			QJsonObject reply{{"contents", QJsonArray({QJsonObject{{"uri", uri}, {"mimeType", "application/json"}, {"text", QString::fromUtf8(QJsonDocument(content).toJson(QJsonDocument::Compact))}}})}};
			if (bModern)
			{
				reply["ttlMs"] = 0;
				reply["cacheScope"] = "private";
			}
			pThis->sendResult(pTarget, id, reply);
		}
	});
}

void McpServer::listen(QTcpSocket* pSocket, const QJsonValue& id, const QJsonObject& params)
{
	QStringList uris;
	for (const QJsonValue& uri : params["notifications"].toObject().value("resourceSubscriptions").toArray())
	{
		if (std::any_of(_resources.begin(), _resources.end(), [&uri](const Resource& resource) {return resource.uri==uri.toString();}) && !uris.contains(uri.toString()))
		{
			uris << uri.toString();
		}
	}
	// The lists never change: these notifications are not accepted
	QJsonObject accepted;
	if (!uris.isEmpty())
	{
		accepted["resourceSubscriptions"] = QJsonArray::fromStringList(uris);
	}
	openStream(pSocket, Stream{id, uris, QString(), DEFAULT_HEARTBEAT, QElapsedTimer()}, "notifications/subscriptions/acknowledged", QJsonObject{{"notifications", accepted}});
	emit signalFollowed(uris);
}

bool McpServer::isFollowed(const QString& uri) const
{
	return std::any_of(_connections.begin(), _connections.end(), [&uri](const auto& connection) {return connection.second.bStream && connection.second.stream.uris.contains(uri);});
}

void McpServer::updateResource(const QString& uri)
{
	for (const auto& connection : _connections)
	{
		if (connection.second.bStream && connection.second.stream.uris.contains(uri))
		{
			notify(connection.first, "notifications/resources/updated", QJsonObject{{"uri", uri}});
		}
	}
}

void McpServer::addEventType(const QString& name, const QString& description, const QJsonObject& properties)
{
	_eventTypes.push_back(EventType{name, description, properties});
}

QString McpServer::getCursor(int number) const
{
	return _eventToken+'.'+QString::number(number);
}

QJsonObject McpServer::toOccurrence(const Event& event)
{
	return QJsonObject{{"name", event.name}, {"timestamp", event.time.toUTC().toString(Qt::ISODateWithMs)}, {"data", event.data}};
}

void McpServer::emitEvent(const QString& name, const QJsonObject& data)
{
	_events.push_back(Event{++_lastEvent, name, QDateTime::currentDateTime(), data});
	if (_events.size()>MAX_EVENTS)
	{
		_events.pop_front();
	}
	for (const auto& connection : _connections)
	{
		if (connection.second.bStream && connection.second.stream.event==name)
		{
			QJsonObject occurrence = toOccurrence(_events.back());
			occurrence["eventId"] = getCursor(_lastEvent);
			occurrence["cursor"] = getCursor(_lastEvent);
			notify(connection.first, "notifications/events/event", occurrence);
		}
	}
	emit signalEvent(_lastEvent);
}

/**
 * Extension io.modelcontextprotocol/events: the assistant can start to work when something happens.
 */
void McpServer::processEvents(QTcpSocket* pSocket, const QJsonValue& id, const QString& method, const QJsonObject& params)
{
	const QJsonObject emptySchema{{"type", "object"}, {"properties", QJsonObject()}, {"additionalProperties", false}};
	if (method=="events/list")
	{
		QJsonArray events;
		for (const EventType& type : _eventTypes)
		{
			events.append(QJsonObject{{"name", type.name}, {"description", type.description}, {"delivery", QJsonArray({"push", "poll"})}, {"inputSchema", emptySchema},
					{"payloadSchema", QJsonObject{{"type", "object"}, {"properties", type.properties}}}});
		}
		sendResult(pSocket, id, QJsonObject{{"events", events}});
		return;
	}
	const bool bPoll = method=="events/poll";
	const QString name = params["name"].toString();
	if (!bPoll && method!="events/stream" && method!="events/subscribe")
	{
		sendError(pSocket, id, METHOD_NOT_FOUND, "Unknown method: "+method, QJsonObject(), 404);
		return;
	}
	if (std::none_of(_eventTypes.begin(), _eventTypes.end(), [&name](const EventType& type) {return type.name==name;}))
	{
		sendError(pSocket, id, EVENT_NOT_FOUND, "Unknown event: "+name, QJsonObject{{"kind", "event"}});
		return;
	}
	if (method=="events/subscribe") // It would send the events to another address
	{
		sendError(pSocket, id, EVENT_UNSUPPORTED, "Only push and poll are possible", QJsonObject{{"feature", "deliveryMode"}, {"value", "webhook"}});
		return;
	}
	if (!params["arguments"].toObject().isEmpty())
	{
		sendError(pSocket, id, INVALID_PARAMS, "This event has no arguments");
		return;
	}

	// First event after the cursor
	int position = _lastEvent;
	bool bTruncated = false;
	const QString cursor = params["cursor"].toString();
	if (!cursor.isEmpty())
	{
		bool bNumber = false;
		const int number = cursor.section('.', 1).toInt(&bNumber);
		const int oldest = _events.empty() ? _lastEvent : _events.front().number-1;
		if (cursor.section('.', 0, 0)!=_eventToken || !bNumber || number<0 || number>_lastEvent)
		{
			bTruncated = true; // Of another start of eProDrums
		}
		else
		{
			position = std::max(number, oldest);
			bTruncated = number<oldest;
		}
	}
	const QDateTime minimum = params["maxAgeMs"].isDouble() ? QDateTime::currentDateTime().addMSecs(-qint64(params["maxAgeMs"].toDouble())) : QDateTime();
	std::vector<Event> events;
	for (const Event& event : _events)
	{
		if (event.number>position && event.name==name)
		{
			if (minimum.isValid() && event.time<minimum)
			{
				bTruncated = true;
				continue;
			}
			events.push_back(event);
		}
	}

	if (bPoll)
	{
		const int maximum = params["maxEvents"].toInt(int(MAX_EVENTS));
		const bool bMore = maximum>0 && int(events.size())>maximum;
		if (bMore)
		{
			events.resize(maximum);
		}
		QJsonArray occurrences;
		for (const Event& event : events)
		{
			QJsonObject occurrence = toOccurrence(event);
			occurrence["eventId"] = getCursor(event.number);
			occurrences.append(occurrence);
		}
		sendResult(pSocket, id, QJsonObject{{"events", occurrences}, {"cursor", getCursor(bMore ? events.back().number : _lastEvent)}, {"truncated", bTruncated}, {"hasMore", bMore}, {"nextPollMs", POLL_TIME}});
		return;
	}

	const int heartbeat = qBound(MIN_HEARTBEAT, params["heartbeatMs"].toInt(DEFAULT_HEARTBEAT), MAX_HEARTBEAT);
	openStream(pSocket, Stream{id, QStringList(), name, heartbeat, QElapsedTimer()}, "notifications/events/active",
			QJsonObject{{"cursor", getCursor(position)}, {"truncated", bTruncated}, {"heartbeatMs", heartbeat}});
	for (const Event& event : events)
	{
		QJsonObject occurrence = toOccurrence(event);
		occurrence["eventId"] = getCursor(event.number);
		occurrence["cursor"] = getCursor(event.number);
		notify(pSocket, "notifications/events/event", occurrence);
	}
}

void McpServer::openStream(QTcpSocket* pSocket, const Stream& stream, const QString& method, const QJsonObject& params)
{
	Connection& rConnection = _connections[pSocket];
	rConnection.bStream = true; // Always busy: this connection has no other request
	rConnection.stream = stream;
	rConnection.stream.timer.start();
	pSocket->setSocketOption(QAbstractSocket::LowDelayOption, 1);
	pSocket->write("HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\nCache-Control: no-cache\r\nX-Accel-Buffering: no\r\nConnection: close\r\n\r\n");
	notify(pSocket, method, params);
	if (!_pHeartbeat->isActive())
	{
		_pHeartbeat->start();
	}
}

void McpServer::notify(QTcpSocket* pSocket, const QString& method, const QJsonObject& params)
{
	const auto it = _connections.find(pSocket);
	if (it==_connections.end() || !it->second.bStream)
	{
		return;
	}
	QJsonObject object = params;
	object[META] = QJsonObject{{META_SUBSCRIPTION, it->second.stream.id}};
	pSocket->write(toMessage(QJsonObject{{"jsonrpc", "2.0"}, {"method", method}, {"params", object}}));
	it->second.stream.timer.restart();
}

/**
 * The program must know that the connection still works when nothing happens.
 */
void McpServer::onHeartbeat()
{
	bool bStream = false;
	for (auto& connection : _connections)
	{
		Stream& rStream = connection.second.stream;
		if (!connection.second.bStream)
		{
			continue;
		}
		bStream = true;
		if (rStream.timer.elapsed()+HEARTBEAT_STEP<=rStream.heartbeat)
		{
			continue;
		}
		if (rStream.event.isEmpty())
		{
			connection.first->write(": nothing new\n\n");
			rStream.timer.restart();
		}
		else
		{
			notify(connection.first, "notifications/events/heartbeat", QJsonObject{{"cursor", getCursor(_lastEvent)}});
		}
	}
	if (!bStream)
	{
		_pHeartbeat->stop();
	}
}

QPointer<QObject> McpServer::getCaller() const
{
	return _pCaller;
}

QJsonObject McpServer::getInfo() const
{
	return QJsonObject{{"name", "eProDrums"}, {"version", QCoreApplication::applicationVersion()}};
}

QJsonObject McpServer::getCapabilities(bool bModern) const
{
	QJsonObject capabilities{{"tools", QJsonObject()}, {"prompts", QJsonObject()}, {"resources", QJsonObject()}};
	if (bModern)
	{
		capabilities["resources"] = QJsonObject{{"subscribe", true}};
		capabilities["extensions"] = QJsonObject{{EXTENSION_EVENTS, QJsonObject()}};
	}
	return capabilities;
}

void McpServer::sendResult(QTcpSocket* pSocket, const QJsonValue& id, const QJsonObject& result)
{
	const auto it = _connections.find(pSocket);
	QJsonObject object = result;
	if (it!=_connections.end() && it->second.bModern)
	{
		object["resultType"] = "complete";
		object[META] = QJsonObject{{META_SERVER, getInfo()}};
	}
	send(pSocket, 200, QJsonDocument(QJsonObject{{"jsonrpc", "2.0"}, {"id", id}, {"result", object}}).toJson(QJsonDocument::Compact));
}

void McpServer::sendError(QTcpSocket* pSocket, const QJsonValue& id, int code, const QString& message, const QJsonObject& data, int status)
{
	QJsonObject error{{"code", code}, {"message", message}};
	if (!data.isEmpty())
	{
		error["data"] = data;
	}
	send(pSocket, status, QJsonDocument(QJsonObject{{"jsonrpc", "2.0"}, {"id", id.isUndefined() ? QJsonValue() : id}, {"error", error}}).toJson(QJsonDocument::Compact));
}

void McpServer::send(QTcpSocket* pSocket, int status, const QByteArray& body, const QByteArray& headers, bool bClose)
{
	const auto it = _connections.find(pSocket);
	if (it==_connections.end())
	{
		return;
	}
	pSocket->write("HTTP/1.1 "+QByteArray::number(status)+' '+getStatusText(status)+"\r\n"+headers
			+(body.isEmpty() ? QByteArray() : QByteArray("Content-Type: application/json\r\n"))
			+"Content-Length: "+QByteArray::number(body.size())+"\r\n"+(bClose ? "Connection: close\r\n" : "")+"\r\n"+body);
	if (bClose)
	{
		it->second.buffer.clear();
		pSocket->disconnectFromHost();
		return;
	}
	it->second.bBusy = false;
	if (!it->second.buffer.isEmpty()) // The next request is already received
	{
		QMetaObject::invokeMethod(pSocket, [this, pSocket]() {onReceived(pSocket);}, Qt::QueuedConnection);
	}
}
