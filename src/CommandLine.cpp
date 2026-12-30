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
#include "CommandLine.h"
#include "McpServer.h"

#include <boost/program_options/options_description.hpp>
#include <boost/program_options/parsers.hpp>
#include <boost/program_options/variables_map.hpp>

#include <sstream>

namespace
{
	namespace po = boost::program_options;

	const int MAX_PORT(65535);

	po::options_description createDescription()
	{
		const std::string port = std::to_string(McpServer::DEFAULT_PORT);
		po::options_description description("Allowed options");
		description.add_options()
			("help", "This help message")
			("mcp", po::value<int>()->implicit_value(int(McpServer::DEFAULT_PORT), port)->value_name("port"),
				("Start the MCP server: an assistant can connect to http://127.0.0.1:<port>/mcp. Without a number the port is "+port).c_str())
			("export", po::value<std::string>()->value_name("file"),
				"Open a file written by Export Everything: its sessions, its settings and its songs, without changing your own settings")
			;
		return description;
	}
}

CommandLine CommandLine::parse(const std::vector<std::string>& arguments)
{
	CommandLine commandLine;

	// An optional value must be in the same argument for boost: "--mcp 47900" becomes "--mcp=47900"
	std::vector<std::string> joined;
	for (const std::string& argument : arguments)
	{
		if (!joined.empty() && joined.back()=="--mcp" && !argument.empty() && argument[0]!='-')
		{
			joined.back() += "="+argument;
		}
		else
		{
			joined.push_back(argument);
		}
	}

	try
	{
		const po::options_description& description = createDescription();
		po::variables_map options;
		po::store(po::command_line_parser(joined).options(description).run(), options);
		po::notify(options);
		commandLine.bHelp = options.count("help")>0;
		if (options.count("export"))
		{
			commandLine.bExport = true;
			commandLine.exportPath = options["export"].as<std::string>();
			if (commandLine.exportPath.empty())
			{
				commandLine.error = "the option '--export' needs a file";
			}
		}
		if (options.count("mcp"))
		{
			const int port = options["mcp"].as<int>();
			if (port<1 || port>MAX_PORT)
			{
				commandLine.error = "the port of the option '--mcp' must be from 1 to "+std::to_string(MAX_PORT);
			}
			else
			{
				commandLine.mcpPort = port;
			}
		}
	}
	catch (const std::exception& e)
	{
		commandLine.error = e.what();
	}
	return commandLine;
}

std::string CommandLine::getHelp()
{
	std::ostringstream str;
	str << createDescription();
	return str.str();
}
