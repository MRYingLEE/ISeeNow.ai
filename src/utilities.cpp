/***************************************************************************
 * Copyright (c) 2024, Thorsten Beier
 *
 * Distributed under the terms of the BSD 3-Clause License.
 *
 * The full license is in the file LICENSE, distributed with this software.
 ****************************************************************************/

#include <string>
#include <vector>
#include <iostream>
#include <sstream>
#include <regex>
#include <unordered_set>
#include <chrono>
#include <random>
#include <algorithm>
#include <cctype>
#include <numeric>

#include "nlohmann/json.hpp"
#include <emscripten/bind.h>
#include <emscripten/emscripten.h>

#include "xeus-javascript/utilities.hpp"
#include "xeus-javascript/xinterpreter.hpp"

namespace xeus_javascript
{
    using json = nlohmann::json;

    // Trimming functions
    std::string ltrim(const std::string &s)
    {
        std::string result = s;
        result.erase(result.begin(), std::find_if(result.begin(), result.end(), [](unsigned char ch)
                                                  { return !std::isspace(ch); }));
        return result;
    }

    std::string rtrim(const std::string &s)
    {
        std::string result = s;
        result.erase(std::find_if(result.rbegin(), result.rend(), [](unsigned char ch)
                                  { return !std::isspace(ch); })
                         .base(),
                     result.end());
        return result;
    }

    std::string trim(const std::string &s)
    {
        return ltrim(rtrim(s));
    }

    // Parsing function
    ExecutionResult parse_exec_result(const EnvExecution &exec_result, const std::map<std::string, json> *extra_result)
    {
        xeus_javascript::ExecutionResult result(exec_result.exec_id, exec_result.code);
        result.is_success = exec_result.error.empty();
        result.error = exec_result.error;
        result.output = "";

        result.std_out = exec_result.std_out;
        result.std_err = exec_result.std_err;

        for (auto &[mime_type, text_result] : exec_result.result.items())
        {
            if (mime_type.rfind("text/", 0) == 0)
            { // 確認 mime_type 是以 "text/" 開頭
                try
                {
                    auto parsed_result = text_result;
                    result.output = parsed_result;
                }
                catch (...)
                {
                    result.output = text_result; // 拋出異常時將原結果賦給 output
                }
                std::cout << "MIME Type: " << mime_type << ", Output: " << result.output.dump() << std::endl;
            }
        }

        int display_artifact_count = 0;
        for (const auto &display : exec_result.displays)
        {
            display_artifact_count++;
            xeus_javascript::ExecutionArtifact artifact;
            artifact.name = exec_result.exec_id + "-display-" + std::to_string(display_artifact_count);
            bool has_svg = false;
            bool has_pic = false;

            for (auto it = display.data.begin(); it != display.data.end(); ++it)
            {
                const std::string &mime_type = it.key();
                if (mime_type.rfind("image/", 0) == 0) // starts with "image/"
                {
                    if (mime_type == "image/svg+xml")
                    {
                        if (has_pic && has_svg)
                            continue;
                        has_svg = true;
                        has_pic = true;
                        artifact.type = xeus_javascript::ArtifactType::SVG;
                        artifact.file_content_encoding = "str";
                    }
                    else
                    {
                        if (has_pic)
                            continue;
                        has_pic = true;
                        artifact.type = xeus_javascript::ArtifactType::IMAGE;
                        artifact.file_content_encoding = "base64";
                    }
                    artifact.mime_type = mime_type;
                    artifact.file_content = it.value();
                }
                if (mime_type.rfind("text/", 0) == 0) // starts with "text/"
                {
                    artifact.preview = it.value();
                }
            }

            if (has_pic)
            {
                result.artifact.push_back(artifact);
            }
        }

        if (extra_result != nullptr)
        {
            for (const auto &pair : *extra_result)
            {
                const std::string &key = pair.first;
                const json &value = pair.second;

                if (key == "log")
                {
                    // Assume log is a vector of tuples
                    result.log = value.get<std::vector<std::tuple<std::string, std::string, std::string>>>();
                }
                else if (key == "artifact")
                {
                    for (const auto &artifact_dict : value)
                    {
                        xeus_javascript::ExecutionArtifact artifact_item;
                        artifact_item.name = artifact_dict.at("name");
                        // Convert string type to xeus_javascript::ArtifactType
                        artifact_item.type = xeus_javascript::ArtifactType::UNKNOWN; // type: ignore
                        artifact_item.original_name = artifact_dict.at("original_name");
                        artifact_item.file_name = artifact_dict.at("file");
                        artifact_item.preview = artifact_dict.at("preview");
                        result.artifact.push_back(artifact_item);
                    }
                }
            }
        }

        return result;
    }

    // Function to format code output
    std::string format_code_output(const ExecutionResult &result, int indent, bool with_code, const std::string &code_mask, bool use_local_uri, const std::string &markdown_language)
    {
        // std::cout << "format_code_output1" << std::endl;

        std::vector<std::string> lines;

        if (with_code)
        {
            std::string display_code = result.code;
            if (!code_mask.empty())
            {
                // Remove the code_mask from display_code
                size_t pos;
                while ((pos = display_code.find(code_mask)) != std::string::npos)
                {
                    display_code = display_code.replace(pos, code_mask.size(), "");
                }
            }
            lines.push_back("The following " + markdown_language + " code has been executed:\n```" + markdown_language + "\n" + display_code + "\n```\n\n");
            // We disable the code output temporarilly.

            // lines.push_back("The following " + markdown_language + " code has been executed:\n```" + markdown_language + "\n {code}\n```\n\n");
        }

        // std::cout << "format_code_output2" << std::endl;

        lines.push_back("The execution of the generated " + markdown_language + " code above has " + std::string(result.is_success ? "succeeded" : "failed") + "\n");

        if (!result.output.is_null())
        {
            if (result.output.is_array() && !result.output.empty())
            {
                lines.push_back("The values of variables of the above " + markdown_language + " code after execution are:\n");
                for (const auto &o : result.output)
                {
                    lines.push_back(o.dump());
                }
                lines.push_back("");
            }
            else
            {
                lines.push_back("The result of above " + markdown_language + " code after execution is:\n" + result.output.dump());
            }
        }
        else if (result.is_success)
        {
            if (!result.std_out.empty())
            {
                lines.push_back("The stdout is:");
                std::string stdout_combined = "";
                for (const auto &out : result.std_out)
                {
                    stdout_combined += out;
                }
                lines.push_back(stdout_combined);
            }
            else
            {
                lines.push_back("The execution is successful but no output is generated.");
            }
        }

        // std::cout << "format_code_output3" << std::endl;

        if (!result.is_success)
        {
            lines.push_back("During execution, the following messages were logged:");
            for (const auto &log_entry : result.log)
            {
                lines.push_back("- " + std::get<0>(log_entry) + ": " + std::get<2>(log_entry));
            }
            if (!result.error.empty())
            {
                lines.push_back(result.error);
            }
            if (!result.std_out.empty())
            {
                lines.push_back("stdout: " + result.std_out[0]); // Truncate example
            }
            if (!result.std_err.empty())
            {
                lines.push_back("stderr: " + result.std_err[0]); // Truncate example
            }
            lines.push_back("");
        }

        if (!result.artifact.empty())
        {
            lines.push_back("The following artifacts were generated:");
            for (const auto &artifact : result.artifact)
            {
                lines.push_back("- type: " + std::to_string(static_cast<int>(artifact.type)) + "; description: " + artifact.preview); // Placeholder for URI
            }
            lines.push_back("");
        }

        // std::cout << "format_code_output4" << std::endl;

        std::string formatted_output;
        for (const auto &line : lines)
        {
            formatted_output += std::string(indent, ' ') + line + "\n";
        }
        return formatted_output;
    }

    std::string artifactTypeToString(ArtifactType type)
    {
        switch (type)
        {
        case ArtifactType::FILE:
            return "file";
        case ArtifactType::IMAGE:
            return "image";
        case ArtifactType::SVG:
            return "svg";
        default:
            return "unknown";
        }
    }

    bool isCurrentDateInRange(const std::chrono::system_clock::time_point &start, const std::chrono::system_clock::time_point &end)
    {
        auto now = std::chrono::system_clock::now();
        return (now >= start && now <= end);
    }

    std::chrono::system_clock::time_point createTimePoint(int year, int month, int day)
    {
        std::tm timeinfo = {};
        timeinfo.tm_year = year - 1900; // 年份从1900开始
        timeinfo.tm_mon = month - 1;    // 月份从0开始
        timeinfo.tm_mday = day;

        // 使用系统时钟创建 time_point
        return std::chrono::system_clock::from_time_t(std::mktime(&timeinfo));
    }

    /**
     * Splits a chat message into text components and special symbols or quoted strings.
     *
     * @param message The chat message to be split.
     * @return A vector of message components.
     */
    std::vector<std::string> splitChatMessage(const std::string &message)
    {
        // std::cerr << "splitChatMessage 1" << std::endl;
        std::vector<std::string> components;
        std::regex pattern(R"((@[\w\-.]+[\w])|(#[\w\-.]+[\w])|(/[\w\-.]+[\w])|([\"'`])(?:(?=(\\?))\5.)*?\4)");
        // std::cerr << "splitChatMessage 2" << std::endl;

        std::sregex_iterator it(message.begin(), message.end(), pattern);
        std::sregex_iterator end;

        // std::cerr << "splitChatMessage 3" << std::endl;
        size_t lastPos = 0;
        while (it != end)
        {
            std::smatch match = *it;

            // Add text before the match
            if (match.position() > lastPos)
            {
                components.push_back(message.substr(lastPos, match.position() - lastPos));
            }

            // Add the matched component
            components.push_back(match.str());

            lastPos = match.position() + match.length();
            ++it;
        }
        // std::cerr << "splitChatMessage 4" << std::endl;

        // Add any remaining text after the last match
        if (lastPos < message.length())
        {
            components.push_back(message.substr(lastPos));
        }

        // std::cerr << "splitChatMessage 5" << std::endl;
        return components;
    }

    void printSplits(const std::vector<std::string> &splits)
    {
        // std::cerr << "Generated splits:\n";
        for (const auto &split : splits)
        {
            std::cerr << "- " << split << '\n';
        }
    }

    /**
     * Converts a message into phrases separating user mentions if they match any from the provided list.
     *
     * @param message The message to be split into phrases.
     * @param names The list of user mentions to check against.
     * @return A vector of message phrases.
     */
    std::vector<std::string> text2Phrases(const std::string &message, const std::unordered_map<std::string, FuncInfo> &names)
    {
        std::vector<std::string> splits = splitChatMessage(message);
        // printSplits(splits);
        // std::cerr << "After splits " << std::endl;

        std::vector<std::string> selected;
        std::string current;

        for (const auto &split : splits)
        {
            if (!split.empty())
            {
                if (split[0] == '@' && names.find(split.substr(1)) != names.end())
                {
                    if (!current.empty())
                    {
                        selected.push_back(current);
                    }
                    selected.push_back(split);
                    current.clear();
                }
                else
                {
                    current += split;
                }
            }
        }

        if (!current.empty())
        {
            selected.push_back(current);
        }

        return selected;
    }

    /**
     * Converts phrases into structured data based on recognized user mentions.
     *
     * @param phrases The vector of phrases to be processed.
     * @param funcDict The dictionary of valid functions to check against.
     * @return A vector of UserPhrase objects containing user, pre-text, and post-text.
     */
    std::vector<UserPhrase> phrasesByUser(const std::vector<std::string> &phrases, const std::unordered_map<std::string, FuncInfo> &funcDict)
    {
        std::unordered_set<std::string> userSet;
        for (const auto &entry : funcDict)
        {
            userSet.insert("@" + entry.first);
        }

        std::vector<std::string> preTextList(phrases.size());
        std::vector<std::string> postTextList(phrases.size());

        // Prepare preTextList
        for (size_t i = 0; i < phrases.size(); ++i)
        {
            if (userSet.find(phrases[i]) != userSet.end())
            {
                preTextList[i] = i > 0 ? preTextList[i - 1] : "";
            }
            else
            {
                preTextList[i] = (i > 0 ? preTextList[i - 1] + " " : "") + phrases[i];
            }
        }

        // Prepare postTextList in reverse order
        for (int i = phrases.size() - 1; i >= 0; --i)
        {
            if (i == static_cast<int>(phrases.size()) - 1)
            {
                postTextList[i] = "";
            }
            else
            {
                std::string nxt = userSet.find(phrases[i + 1]) != userSet.end() ? "" : phrases[i + 1];
                postTextList[i] = nxt + " " + postTextList[i + 1];
            }
        }

        std::vector<UserPhrase> result;
        for (size_t i = 0; i < phrases.size(); ++i)
        {
            if (userSet.find(phrases[i]) != userSet.end())
            {
                result.push_back({trim(phrases[i]), trim(preTextList[i]), trim(postTextList[i])});
            }
        }

        return result;
    }

    /**
     * Generates a code segment for a given function and phrase details.
     *
     * @param phrase The phrase details including pre and post-text.
     * @param funcName The name of the function to call.
     * @param funcInfo The information about the function (e.g., async status, parameter count).
     * @return The generated code segment.
     */
    std::string generateCodeSegment(const UserPhrase &phrase, const std::string &funcName, const FuncInfo &funcInfo)
    {
        std::string codePrefix = funcInfo.isAsync ? "await " : "";

        if (funcInfo.paramsCount == 0)
        {
            return codePrefix + funcName + "()";
        }

        if (funcInfo.paramsCount >= 1)
        {
            std::string wholeText = phrase.Pre_text + " " + phrase.Post_text;
            std::string escapedMessage = escapeTextForJSON(wholeText);

            if (funcInfo.paramsCount == 1)
            {
                return codePrefix + funcName + "(JSON.parse(" + escapedMessage + "['a']));";
            }

            if (funcInfo.paramsCount == 2)
            {
                std::string escapedPreMessage = escapeTextForJSON(phrase.Pre_text);
                std::string escapedPostMessage = escapeTextForJSON(phrase.Post_text);
                return codePrefix + funcName + "(JSON.parse(" + escapedPreMessage + "['a']), JSON.parse(" + escapedPostMessage + "['a']));";
            }
        }

        if (funcInfo.paramsCount == -1)
        {
            std::string wholeText = phrase.Pre_text + " " + phrase.Post_text;
            std::string escapedMessage = escapeTextForJSON(wholeText);

            return codePrefix + "chatThenAsk(JSON.parse(" + escapedMessage + "['a']), '" + funcName + "');";

            // if (AIEngine_roles[funcName])
            // {
            //     return codePrefix + "chat(JSON.parse(" + escapedMessage + "['a']), '" + funcName + "');";
            // }
            // if (AIEngine_actions[funcName])
            // {
            //     return codePrefix + "ask(JSON.parse(" + escapedMessage + "['a']), '" + funcName + "');";
            // }
        }

        std::cerr << "Unsupported paramsCount: " << funcInfo.paramsCount << "funcName:" << funcName << std::endl;
        return "";
    }

    /**
     * Escapes text for JSON encoding.
     *
     * @param text The text to be escaped.
     * @return The escaped text in JSON format.
     */
    std::string escapeTextForJSON(const std::string &text)
    {
        json j;
        j["a"] = json(text).dump();
        return j.dump();
    }

    // Utility functions
    std::string to_lower(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(),
                       [](unsigned char c)
                       { return std::tolower(c); });
        return s;
    }

    // Function to print the contents of the unordered_map
    void printFuncInfoMap(const std::unordered_map<std::string, FuncInfo> &map)
    {
        for (const auto &pair : map)
        {
            const std::string &key = pair.first;
            const FuncInfo &value = pair.second;
            std::cerr << "Key: " << key << " | "
                      << "isAsync: " << std::boolalpha << value.isAsync << " | "
                      << "paramsCount: " << value.paramsCount << std::endl;
        }
    }

    /**
     * Generates JavaScript code based on text commands and available functions.
     *
     * @param code The text input to be converted into code.
     * @return The generated JavaScript code.
     */
    std::string anytext2code(const std::string &code)
    {
        // std::cerr << "anytext2code now" << std::endl;

        try
        {
            try
            {
                if (code.substr(0, JAVASCRIPT_PREFIX_LENGTH) == JAVASCRIPT_PREFIX)
                {
                    return code.substr(JAVASCRIPT_PREFIX_LENGTH);
                }
                // std::cerr << "anytext2code 1" << std::endl;

                if (code.length() < MIN_CODE_LENGTH)
                {
                    return HELP_FUNCTION;
                }
                // std::cerr << "anytext2code 2" << std::endl;

                std::string lowerCode = to_lower(code);

                // std::cerr << "anytext2code 3" << std::endl;
                if (lowerCode == "h" || lowerCode == "help" || lowerCode == "@h" || lowerCode == "@help")
                {
                    return HELP_FUNCTION;
                }
            }
            catch (const std::exception &e)
            {
                std::cerr << "Error in preprocess of anytext2code: " << e.what() << std::endl;
                // return "error('" + escapeTextForJSON(e.what()) + "');";
                // return code;
            }

            // std::cerr << "anytext2code 4" << std::endl;
            auto allNamesDict = getNeededFunctions();
            // std::cerr << "after allNamesDict" << std::endl;
            // printFuncInfoMap(allNamesDict);
            auto splittedPhrases = text2Phrases(code, allNamesDict);
            // std::cerr << "after splittedPhrases" << std::endl;
            auto parsedJS = phrasesByUser(splittedPhrases, allNamesDict);
            // std::cerr << "after parsedJS" << std::endl;

            std::vector<std::string> finalCode;
            for (const auto &phrase : parsedJS)
            {
                std::string funcName = phrase.User.substr(1);
                auto funcInfo = getFunctionInfo(funcName);

                if (funcInfo.paramsCount != INVALID_FUNCTION)
                {
                    finalCode.push_back(generateCodeSegment(phrase, funcName, funcInfo));
                }
            }

            if (finalCode.empty())
            {
                const UserPhrase phrase = {"@ask", code, ""};
                // std::string escapedMessage = escapeTextForJSON(code);
                std::string funcName = phrase.User.substr(1);
                auto funcInfo = getFunctionInfo(funcName);
                finalCode.push_back(generateCodeSegment(phrase, funcName, funcInfo));
            }

            return join(finalCode, " display_markdown(\"---\"); ");
        }
        catch (const std::exception &e)
        {
            std::cerr << "Error in anytext2code: " << e.what() << std::endl;
            // return "error('" + escapeTextForJSON(e.what()) + "');";
            return code;
        }
    }

    std::string join(const std::vector<std::string> &vec, const std::string &delim)
    {
        std::ostringstream result;
        for (size_t i = 0; i < vec.size(); ++i)
        {
            if (i > 0)
                result << delim;
            result << vec[i];
        }
        return result.str();
    }

    // External function declarations
    FuncInfo getFunctionInfo(const std::string &funcName)
    {
        const nlohmann::json result_json = emscripten::val::module_property("_getFunctionInfo")(funcName).as<nlohmann::json>();

        FuncInfo funcInfo;
        funcInfo.isAsync = result_json["isAsync"];
        funcInfo.paramsCount = result_json["paramsCount"];

        return funcInfo;
    }

    std::unordered_map<std::string, FuncInfo> getNeededFunctions()
    {
        const nlohmann::json result_json = emscripten::val::module_property("_getNeededFunctions")().as<nlohmann::json>();

        std::unordered_map<std::string, FuncInfo> funcMap;

        for (const auto &item : result_json.items())
        {
            const std::string &funcName = item.key();
            const nlohmann::json &funcDetails = item.value();

            FuncInfo funcInfo;
            funcInfo.isAsync = funcDetails["isAsync"];
            funcInfo.paramsCount = funcDetails["paramsCount"];

            funcMap[funcName] = funcInfo;
        }

        return funcMap;
    }

} // namespace xeus_javascript
