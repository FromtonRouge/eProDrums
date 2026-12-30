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

#include <string>
#include <vector>

/**
 * Options of the command line.
 */
struct CommandLine
{
	CommandLine(): bHelp(false), mcpPort(0), bExport(false) {}

	/// @param arguments Without the name of the program
	static CommandLine parse(const std::vector<std::string>& arguments);

	static std::string getHelp();

	std::string	error;		///< Empty if the options are right
	bool		bHelp;
	int			mcpPort;	///< Start the MCP server on this port, 0 if the option is not used
	bool		bExport;	///< Open an export, see ExportVisit
	std::string	exportPath;	///< In the encoding of the command line: read it in the arguments of Qt for the other characters
};
