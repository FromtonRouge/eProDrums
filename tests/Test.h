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

#include <iostream>
#include <map>
#include <string>
#include <type_traits>
#include <vector>

/**
 * Minimal test framework: TEST(group, name) {...} with CHECK and CHECK_EQUAL.
 */
struct Test
{
	typedef void (*Function)();
	struct Item
	{
		std::string name;
		Function function;
	};
	typedef std::map<std::string, std::vector<Item>> Groups;

	static Groups& getGroups() {static Groups groups; return groups;}
	static int& getFailures() {static int failures = 0; return failures;}

	/// Set by a test that opens a dialog and closes it
	static bool& isDialogExpected() {static bool bExpected = false; return bExpected;}

	Test(const char* group, const char* name, Function function) {getGroups()[group].push_back(Item{name, function});}

	static void fail(const char* file, int line, const std::string& text)
	{
		++getFailures();
		std::cerr << "  " << file << "(" << line << "): " << text << std::endl;
	}
};

template<class T> std::string toText(const T& value) {return std::to_string(value);}
inline std::string toText(const std::string& value) {return "\"" + value + "\"";}
template<class T> std::string toText(const std::vector<T>& values)
{
	std::string text = "{";
	for (const T& value : values)
	{
		text += (text.size()>1?", ":"") + toText(value);
	}
	return text + "}";
}

#define TEST_CAT_2(a, b) a##b
#define TEST_CAT(a, b) TEST_CAT_2(a, b)
#define TEST(group, name) \
	static void TEST_CAT(testFunction, __LINE__)(); \
	static const Test TEST_CAT(testItem, __LINE__)(#group, name, &TEST_CAT(testFunction, __LINE__)); \
	static void TEST_CAT(testFunction, __LINE__)()

#define CHECK(condition) do {if (!(condition)) Test::fail(__FILE__, __LINE__, #condition);} while (false)

template<class T> void checkEqual(const T& value, const std::common_type_t<T>& expected, const char* expression, const char* file, int line)
{
	if (!(value==expected))
	{
		Test::fail(file, line, std::string(expression) + " is " + toText(value) + ", expected " + toText(expected));
	}
}
#define CHECK_EQUAL(value, ...) checkEqual(value, __VA_ARGS__, #value, __FILE__, __LINE__)
