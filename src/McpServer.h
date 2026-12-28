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
#include <QtCore/QObject>
#include <QtCore/QPointer>

#include <functional>
#include <map>
#include <vector>

class QTcpServer;
class QTcpSocket;

/**
 * Server of the Model Context Protocol (streamable HTTP, without events): an assistant like Claude or Gemini can use some tools.
 * Only the programs of this computer can connect, a web page can't.
 */
class McpServer : public QObject
{
	Q_OBJECT

signals:
	/// A tool has been called
	void signalCalled(const QString& name);

public:
	/// @param error Empty if the call is successful
	typedef std::function<void(const QJsonObject& result, const QString& error)> Reply;
	typedef std::function<void(const QJsonObject& arguments, const Reply& reply)> Handler;

	static const int DEFAULT_PORT = 47800;

	explicit McpServer(QObject* pParent=nullptr);
	virtual ~McpServer();

	/// Explains the tools to the assistant
	void setInstructions(const QString& instructions) {_instructions = instructions;}

	/// @param schema JSON schema of the arguments
	void addTool(const QString& name, const QString& description, const QJsonObject& schema, bool bReadOnly, const Handler& handler);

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
	};

	struct Connection
	{
		Connection(): bBusy(false) {}

		QByteArray	buffer;
		bool		bBusy;	///< Waits for the reply of a tool
	};

	void onConnection();
	void onReceived(QTcpSocket* pSocket);
	bool isAllowed(const std::map<QByteArray, QByteArray>& headers) const;
	void process(QTcpSocket* pSocket, const QByteArray& body);
	void send(QTcpSocket* pSocket, int status, const QByteArray& body=QByteArray(), const QByteArray& headers=QByteArray(), bool bClose=false);
	void sendResult(QTcpSocket* pSocket, const QJsonValue& id, const QJsonObject& result);
	void sendError(QTcpSocket* pSocket, const QJsonValue& id, int code, const QString& message);

private:
	QTcpServer*							_pServer;
	QString								_instructions;
	std::vector<Tool>					_tools;
	std::map<QTcpSocket*, Connection>	_connections;
};
