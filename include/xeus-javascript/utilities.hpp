/***************************************************************************
 * Copyright (c) 2024, Thorsten Beier
 *
 * Distributed under the terms of the BSD 3-Clause License.
 *
 * The full license is in the file LICENSE, distributed with this software.
 ****************************************************************************/

#ifndef XEUS_JAVASCRIPT_UTILITIES_HPP
#define XEUS_JAVASCRIPT_UTILITIES_HPP

#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <map>

#include "nlohmann/json.hpp"
#include "xinterpreter.hpp"

namespace xeus_javascript
{
    using json = nlohmann::json;

    // String utility functions
    std::string ltrim(const std::string &s);
    std::string rtrim(const std::string &s);
    std::string trim(const std::string &s);

    // Parsing and formatting utilities
    ExecutionResult parse_exec_result(const EnvExecution &exec_result, const std::map<std::string, json> *extra_result = nullptr);
    std::string format_code_output(const ExecutionResult &result, int indent = 0, bool with_code = true, const std::string &code_mask = "", bool use_local_uri = false, const std::string &markdown_language = "JavaScript");
    std::string artifactTypeToString(ArtifactType type);

    // Date utilities
    bool isCurrentDateInRange(const std::chrono::system_clock::time_point &start, const std::chrono::system_clock::time_point &end);
    std::chrono::system_clock::time_point createTimePoint(int year, int month, int day);

    // anytext2code related utilities
    std::vector<std::string> splitChatMessage(const std::string &message);
    void printSplits(const std::vector<std::string> &splits);
    std::vector<std::string> text2Phrases(const std::string &message, const std::unordered_map<std::string, FuncInfo> &names);
    std::vector<UserPhrase> phrasesByUser(const std::vector<std::string> &phrases, const std::unordered_map<std::string, FuncInfo> &funcDict);
    std::string generateCodeSegment(const UserPhrase &phrase, const std::string &funcName, const FuncInfo &funcInfo);
    std::string escapeTextForJSON(const std::string &text);
    std::string to_lower(std::string s);
    void printFuncInfoMap(const std::unordered_map<std::string, FuncInfo> &map);
    std::string anytext2code(const std::string &code);
    std::string join(const std::vector<std::string> &vec, const std::string &delim);

    // External function wrappers
    FuncInfo getFunctionInfo(const std::string &funcName);
    std::unordered_map<std::string, FuncInfo> getNeededFunctions();
}

#endif // XEUS_JAVASCRIPT_UTILITIES_HPP
