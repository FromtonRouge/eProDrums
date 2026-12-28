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
#include <QtCore/QUrl>
#include <QtNetwork/QHostAddress>
#include <QtNetwork/QTcpServer>
#include <QtNetwork/QTcpSocket>

#include <algorithm>

namespace
{
	const int MAX_HEADER_SIZE(16*1024);
	const int MAX_BODY_SIZE(1024*1024);
	const size_t MAX_CONNECTIONS(20);
	const char* const PATH("/mcp");
	const QStringList VERSIONS({"2025-06-18", "2025-03-26", "2024-11-05"}); // The last one first

	enum JsonRpcError
	{
		PARSE_ERROR = -32700,
		INVALID_REQUEST = -32600,
		METHOD_NOT_FOUND = -32601,
		INVALID_PARAMS = -32602
	};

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

McpServer::McpServer(QObject* pParent): QObject(pParent), _pServer(new QTcpServer(this))
{
	connect(_pServer, &QTcpServer::newConnection, this, &McpServer::onConnection);
}

McpServer::~McpServer()
{
	stop();
}

void McpServer::addTool(const QString& name, const QString& description, const QJsonObject& schema, bool bReadOnly, const Handler& handler)
{
	_tools.push_back(Tool{name, description, schema, bReadOnly, handler});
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
	for (const auto& connection : connections)
	{
		connection.first->disconnect(this);
		connection.first->abort();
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

bool McpServer::isAllowed(const std::map<QByteArray, QByteArray>& headers) const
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
	std::map<QByteArray, QByteArray> headers;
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
	if (request[0]!="POST") // There is no event to send, and no session to delete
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
	process(pSocket, body);
}

void McpServer::process(QTcpSocket* pSocket, const QByteArray& body)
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

	const QString method = request["method"].toString();
	const QJsonObject params = request["params"].toObject();
	if (method=="initialize")
	{
		const QString version = params["protocolVersion"].toString();
		sendResult(pSocket, id, QJsonObject
		{
			{"protocolVersion", VERSIONS.contains(version) ? version : VERSIONS.first()},
			{"capabilities", QJsonObject{{"tools", QJsonObject()}}},
			{"serverInfo", QJsonObject{{"name", "eProDrums"}, {"version", QCoreApplication::applicationVersion()}}},
			{"instructions", _instructions}
		});
	}
	else if (method=="ping")
	{
		sendResult(pSocket, id, QJsonObject());
	}
	else if (method=="tools/list")
	{
		QJsonArray tools;
		for (const Tool& tool : _tools)
		{
			tools.append(QJsonObject{{"name", tool.name}, {"description", tool.description}, {"inputSchema", tool.schema},
					{"annotations", QJsonObject{{"readOnlyHint", tool.bReadOnly}, {"destructiveHint", false}, {"openWorldHint", false}}}});
		}
		sendResult(pSocket, id, QJsonObject{{"tools", tools}});
	}
	else if (method=="tools/call")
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
		const QJsonObject properties = it->schema["properties"].toObject();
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
				const QString text = toolError.isEmpty() ? QString::fromUtf8(QJsonDocument(result).toJson(QJsonDocument::Compact)) : toolError;
				pThis->sendResult(pTarget, id, QJsonObject
				{
					{"content", QJsonArray({QJsonObject{{"type", "text"}, {"text", text}}})},
					{"isError", !toolError.isEmpty()}
				});
			}
		};
		if (!error.isEmpty())
		{
			reply(QJsonObject(), error);
			return;
		}
		emit signalCalled(name);
		it->handler(arguments, reply);
	}
	else
	{
		sendError(pSocket, id, METHOD_NOT_FOUND, "Unknown method: "+method);
	}
}

void McpServer::sendResult(QTcpSocket* pSocket, const QJsonValue& id, const QJsonObject& result)
{
	send(pSocket, 200, QJsonDocument(QJsonObject{{"jsonrpc", "2.0"}, {"id", id}, {"result", result}}).toJson(QJsonDocument::Compact));
}

void McpServer::sendError(QTcpSocket* pSocket, const QJsonValue& id, int code, const QString& message)
{
	send(pSocket, 200, QJsonDocument(QJsonObject{{"jsonrpc", "2.0"}, {"id", id.isUndefined() ? QJsonValue() : id},
			{"error", QJsonObject{{"code", code}, {"message", message}}}}).toJson(QJsonDocument::Compact));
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
