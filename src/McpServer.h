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
#pragma once

#include <QtCore/QJsonObject>
#include <QtCore/QDateTime>
#include <QtCore/QElapsedTimer>
#include <QtCore/QJsonObject>
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QStringList>

#include <deque>
#include <functional>
#include <map>
#include <vector>

class QTcpServer;
class QTcpSocket;
class QTimer;

/**
 * Server of the Model Context Protocol (streamable HTTP): an assistant like Claude, ChatGPT or Gemini can use some tools.
 * It knows the versions with a session (2025-06-18 and before), and the version 2026-07-28: the assistant can then subscribe to the resources, and to the events
 * with the extension io.modelcontextprotocol/events.
 * Only the programs of this computer can connect, a web page can't.
 */
class McpServer : public QObject
{
	Q_OBJECT

signals:
	/// A tool has been called
	void signalCalled(const QString& name);

	/// An assistant begins to follow these resources
	void signalFollowed(const QStringList& uris);

	/// Something has happened, see emitEvent()
	void signalEvent(int number);

public:
	/// @param result An image is in "image_png", in base 64
	/// @param error Empty if the call is successful
	typedef std::function<void(const QJsonObject& result, const QString& error)> Reply;
	typedef std::function<void(const QJsonObject& arguments, const Reply& reply)> Handler;

	/// @return Why this tool can't be used now, empty if it can
	typedef std::function<QString(const QString& name, bool bReadOnly)> Guard;

	static const int DEFAULT_PORT = 47800;

	explicit McpServer(QObject* pParent=nullptr);
	virtual ~McpServer();

	/// Explains the tools to the assistant
	void setInstructions(const QString& instructions) {_instructions = instructions;}

	/// @param schema JSON schema of the arguments
	/// @param bDestructive Can lose something without an undo: some assistants warn their user before
	void addTool(const QString& name, const QString& description, const QJsonObject& schema, bool bReadOnly, const Handler& handler, bool bDestructive=false);

	struct PromptArgument
	{
		QString	name;
		QString	description;
	};
	typedef std::vector<PromptArgument> PromptArguments;

	/// Request ready to use: the user chooses it in the menu of the assistant
	/// @param arguments Optional, the user can write them
	/// @param createText From the arguments
	void addPrompt(const QString& name, const QString& title, const QString& description, const PromptArguments& arguments, const std::function<QString(const QJsonObject&)>& createText);

	/// Data which can be read, and followed with a subscription
	/// @param tool Its result, with these arguments, is the content
	void addResource(const QString& uri, const QString& name, const QString& description, const QString& tool, const QJsonObject& arguments=QJsonObject());

	bool isFollowed(const QString& uri) const;

	/// The assistants which follow this resource must read it again
	void updateResource(const QString& uri);

	/// An assistant can wait for these events
	/// @param properties JSON schema of each data
	void addEventType(const QString& name, const QString& description, const QJsonObject& properties);

	struct Event
	{
		int			number;		///< From 1
		QString		name;
		QDateTime	time;
		QJsonObject	data;
	};
	typedef std::deque<Event> Events;

	void emitEvent(const QString& name, const QJsonObject& data);

	/// @return The latest events, sorted
	const Events& getEvents() const {return _events;}
	int getLastEvent() const {return _lastEvent;}

	/// @return The program which has called the tool, only during this call. It becomes null when the program disconnects
	QPointer<QObject> getCaller() const;

	/// Called before each tool
	void setGuard(const Guard& guard) {_guard = guard;}

	/// @return Error message, empty if the server is started
	QString start(int port=DEFAULT_PORT);
	void stop();
	bool isRunning() const;
	QString getAddress() const;

private:
	struct Tool
	{
		QString		name;
		QString		description;
		QJsonObject	schema;
		bool		bReadOnly;
		Handler		handler;
		bool		bDestructive;
	};

	struct Prompt
	{
		QString										name;
		QString										title;
		QString										description;
		PromptArguments								arguments;
		std::function<QString(const QJsonObject&)>	createText;
	};

	struct Resource
	{
		QString		uri;
		QString		name;
		QString		description;
		QString		tool;
		QJsonObject	arguments;
	};

	struct EventType
	{
		QString		name;
		QString		description;
		QJsonObject	properties;
	};

	/// The reply is not finished: it brings the changes of some resources, or one type of event
	struct Stream
	{
		QJsonValue		id;			///< Request which has opened it
		QStringList		uris;
		QString			event;		///< Empty for the resources
		int				heartbeat;	///< In ms
		QElapsedTimer	timer;		///< Since the last message
	};

	struct Connection
	{
		Connection(): bBusy(false), bModern(false), bStream(false) {}

		QByteArray	buffer;
		bool		bBusy;		///< Waits for the reply of a tool
		bool		bModern;	///< The request has the version 2026-07-28
		bool		bStream;	///< Until the end of the connection
		Stream		stream;
	};

	typedef std::map<QByteArray, QByteArray> Headers;

	void onConnection();
	void onReceived(QTcpSocket* pSocket);
	bool isAllowed(const Headers& headers) const;
	void process(QTcpSocket* pSocket, const Headers& headers, const QByteArray& body);

	/// @return false if an error is sent
	bool checkVersion(QTcpSocket* pSocket, const Headers& headers, const QJsonObject& request);

	void callTool(QTcpSocket* pSocket, const QJsonValue& id, const QJsonObject& params);
	void getPrompt(QTcpSocket* pSocket, const QJsonValue& id, const QJsonObject& params);
	void readResource(QTcpSocket* pSocket, const QJsonValue& id, const QString& uri);
	void listen(QTcpSocket* pSocket, const QJsonValue& id, const QJsonObject& params);
	void processEvents(QTcpSocket* pSocket, const QJsonValue& id, const QString& method, const QJsonObject& params);
	QJsonObject getCapabilities(bool bModern) const;
	QJsonObject getInfo() const;
	QString getCursor(int number) const;
	static QJsonObject toOccurrence(const Event& event);

	/// @param params Without the number of the subscription, which is added
	void openStream(QTcpSocket* pSocket, const Stream& stream, const QString& method, const QJsonObject& params);
	void notify(QTcpSocket* pSocket, const QString& method, const QJsonObject& params);
	void onHeartbeat();
	void send(QTcpSocket* pSocket, int status, const QByteArray& body=QByteArray(), const QByteArray& headers=QByteArray(), bool bClose=false);
	void sendResult(QTcpSocket* pSocket, const QJsonValue& id, const QJsonObject& result);
	void sendError(QTcpSocket* pSocket, const QJsonValue& id, int code, const QString& message, const QJsonObject& data=QJsonObject(), int status=200);

private:
	QTcpServer*							_pServer;
	QString								_instructions;
	std::vector<Tool>					_tools;
	std::vector<Prompt>					_prompts;
	std::vector<Resource>				_resources;
	std::vector<EventType>				_eventTypes;
	Events								_events;
	int									_lastEvent;
	QString								_eventToken;	///< The numbers of the events begin again at each start
	QTimer*								_pHeartbeat;
	QPointer<QObject>					_pCaller;
	Guard								_guard;
	std::map<QTcpSocket*, Connection>	_connections;
};
