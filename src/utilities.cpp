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

    // Parse execution result from environment execution data
    ExecutionResult parse_exec_result(const EnvExecution &exec_result, const std::map<std::string, json> *extra_result)
    {
        try
        {
            xeus_javascript::ExecutionResult result(exec_result.exec_id, exec_result.code);
            result.is_success = exec_result.error.empty();
            result.error = exec_result.error;
            result.output = "";

            result.std_out = exec_result.std_out;
            result.std_err = exec_result.std_err;

            // Process result items for text-based MIME types
            for (auto &[mime_type, text_result] : exec_result.result.items())
            {
                if (mime_type.rfind("text/", 0) == 0) // Check if mime_type starts with "text/"
                {
                    try
                    {
                        auto parsed_result = text_result;
                        result.output = parsed_result;
                    }
                    catch (const std::exception &e)
                    {
                        // Fallback to original result if parsing fails
                        result.output = text_result;
                        std::cerr << "Warning: Failed to parse text result: " << e.what() << std::endl;
                    }
                    catch (...)
                    {
                        // Handle any other exceptions
                        result.output = text_result;
                        std::cerr << "Warning: Unknown error parsing text result" << std::endl;
                    }
                }
            }

            // Process display artifacts to extract images and text
            int display_artifact_count = 0;
            for (const auto &display : exec_result.displays)
            {
                display_artifact_count++;
                xeus_javascript::ExecutionArtifact artifact;
                artifact.name = exec_result.exec_id + "-display-" + std::to_string(display_artifact_count);
                bool has_svg = false;
                bool has_pic = false;

                try
                {
                    for (auto it = display.data.begin(); it != display.data.end(); ++it)
                    {
                        const std::string &mime_type = it.key();
                        if (mime_type.rfind("image/", 0) == 0) // Check if starts with "image/"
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
                        if (mime_type.rfind("text/", 0) == 0) // Check if starts with "text/"
                        {
                            artifact.preview = it.value();
                        }
                    }

                    if (has_pic)
                    {
                        result.artifact.push_back(artifact);
                    }
                }
                catch (const std::exception &e)
                {
                    std::cerr << "Warning: Failed to process display artifact: " << e.what() << std::endl;
                }
            }

            // Process extra result data if provided
            if (extra_result != nullptr)
            {
                try
                {
                    for (const auto &pair : *extra_result)
                    {
                        const std::string &key = pair.first;
                        const json &value = pair.second;

                        if (key == "log")
                        {
                            // Parse log as vector of tuples
                            try
                            {
                                result.log = value.get<std::vector<std::tuple<std::string, std::string, std::string>>>();
                            }
                            catch (const std::exception &e)
                            {
                                std::cerr << "Warning: Failed to parse log data: " << e.what() << std::endl;
                            }
                        }
                        else if (key == "artifact")
                        {
                            try
                            {
                                for (const auto &artifact_dict : value)
                                {
                                    xeus_javascript::ExecutionArtifact artifact_item;
                                    // Use safe access methods for JSON
                                    if (artifact_dict.contains("name"))
                                        artifact_item.name = artifact_dict.at("name");
                                    
                                    // Convert string type to xeus_javascript::ArtifactType
                                    artifact_item.type = xeus_javascript::ArtifactType::UNKNOWN; // Default type
                                    
                                    if (artifact_dict.contains("original_name"))
                                        artifact_item.original_name = artifact_dict.at("original_name");
                                    if (artifact_dict.contains("file"))
                                        artifact_item.file_name = artifact_dict.at("file");
                                    if (artifact_dict.contains("preview"))
                                        artifact_item.preview = artifact_dict.at("preview");
                                    
                                    result.artifact.push_back(artifact_item);
                                }
                            }
                            catch (const std::exception &e)
                            {
                                std::cerr << "Warning: Failed to parse artifact data: " << e.what() << std::endl;
                            }
                        }
                    }
                }
                catch (const std::exception &e)
                {
                    std::cerr << "Warning: Failed to process extra result data: " << e.what() << std::endl;
                }
            }

            return result;
        }
        catch (const std::exception &e)
        {
            std::cerr << "Error in parse_exec_result: " << e.what() << std::endl;
            // Return a minimal result with error information
            xeus_javascript::ExecutionResult error_result(exec_result.exec_id, exec_result.code);
            error_result.is_success = false;
            error_result.error = "Failed to parse execution result: " + std::string(e.what());
            return error_result;
        }
    }

    // Format execution result as markdown output
    std::string format_code_output(const ExecutionResult &result, int indent, bool with_code, const std::string &code_mask, bool use_local_uri, const std::string &markdown_language)
    {
        try
        {
            std::vector<std::string> lines;

            // Add code block if requested
            if (with_code)
            {
                std::string display_code = result.code;
                if (!code_mask.empty())
                {
                    // Remove the code_mask from display_code safely
                    size_t pos;
                    while ((pos = display_code.find(code_mask)) != std::string::npos)
                    {
                        display_code = display_code.replace(pos, code_mask.size(), "");
                    }
                }
                lines.push_back("The following " + markdown_language + " code has been executed:\n```" + markdown_language + "\n" + display_code + "\n```\n\n");
            }

            // Add execution status
            lines.push_back("The execution of the generated " + markdown_language + " code above has " + std::string(result.is_success ? "succeeded" : "failed") + "\n");

            // Handle output display
            if (!result.output.is_null())
            {
                try
                {
                    if (result.output.is_array() && !result.output.empty())
                    {
                        lines.push_back("The values of variables of the above " + markdown_language + " code after execution are:\n");
                        for (const auto &o : result.output)
                        {
                            try
                            {
                                lines.push_back(o.dump());
                            }
                            catch (const std::exception &e)
                            {
                                lines.push_back("Error formatting output: " + std::string(e.what()));
                            }
                        }
                        lines.push_back("");
                    }
                    else
                    {
                        lines.push_back("The result of above " + markdown_language + " code after execution is:\n" + result.output.dump());
                    }
                }
                catch (const std::exception &e)
                {
                    lines.push_back("Error processing output: " + std::string(e.what()));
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

            // Handle error information
            if (!result.is_success)
            {
                lines.push_back("During execution, the following messages were logged:");
                for (const auto &log_entry : result.log)
                {
                    try
                    {
                        lines.push_back("- " + std::get<0>(log_entry) + ": " + std::get<2>(log_entry));
                    }
                    catch (const std::exception &e)
                    {
                        lines.push_back("- Error formatting log entry: " + std::string(e.what()));
                    }
                }
                if (!result.error.empty())
                {
                    lines.push_back(result.error);
                }
                if (!result.std_out.empty())
                {
                    lines.push_back("stdout: " + result.std_out[0]); // Use first stdout entry
                }
                if (!result.std_err.empty())
                {
                    lines.push_back("stderr: " + result.std_err[0]); // Use first stderr entry
                }
                lines.push_back("");
            }

            // Handle artifacts
            if (!result.artifact.empty())
            {
                lines.push_back("The following artifacts were generated:");
                for (const auto &artifact : result.artifact)
                {
                    try
                    {
                        lines.push_back("- type: " + std::to_string(static_cast<int>(artifact.type)) + "; description: " + artifact.preview);
                    }
                    catch (const std::exception &e)
                    {
                        lines.push_back("- Error formatting artifact: " + std::string(e.what()));
                    }
                }
                lines.push_back("");
            }

            // Build final output with proper indentation
            std::string formatted_output;
            for (const auto &line : lines)
            {
                formatted_output += std::string(indent, ' ') + line + "\n";
            }
            return formatted_output;
        }
        catch (const std::exception &e)
        {
            std::cerr << "Error in format_code_output: " << e.what() << std::endl;
            return std::string(indent, ' ') + "Error formatting output: " + e.what() + "\n";
        }
    }

    // Convert artifact type enum to string representation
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

    // Check if current date is within specified range
    bool isCurrentDateInRange(const std::chrono::system_clock::time_point &start, const std::chrono::system_clock::time_point &end)
    {
        try
        {
            auto now = std::chrono::system_clock::now();
            return (now >= start && now <= end);
        }
        catch (const std::exception &e)
        {
            std::cerr << "Error checking date range: " << e.what() << std::endl;
            return false;
        }
    }

    // Create time point from year, month, day
    std::chrono::system_clock::time_point createTimePoint(int year, int month, int day)
    {
        try
        {
            // Validate input parameters
            if (year < 1900 || year > 3000 || month < 1 || month > 12 || day < 1 || day > 31)
            {
                throw std::invalid_argument("Invalid date parameters");
            }

            std::tm timeinfo = {};
            timeinfo.tm_year = year - 1900; // Years since 1900
            timeinfo.tm_mon = month - 1;    // Months since January (0-11)
            timeinfo.tm_mday = day;

            // Use system clock to create time_point
            return std::chrono::system_clock::from_time_t(std::mktime(&timeinfo));
        }
        catch (const std::exception &e)
        {
            std::cerr << "Error creating time point: " << e.what() << std::endl;
            return std::chrono::system_clock::now(); // Return current time as fallback
        }
    }

    /**
     * Splits a chat message into text components and special symbols or quoted strings.
     *
     * @param message The chat message to be split.
     * @return A vector of message components.
     */
    std::vector<std::string> splitChatMessage(const std::string &message)
    {
        try
        {
            std::vector<std::string> components;
            // Regex pattern to match @mentions, #hashtags, /commands, and quoted strings
            std::regex pattern(R"((@[\w\-.]+[\w])|(#[\w\-.]+[\w])|(/[\w\-.]+[\w])|([\"'`])(?:(?=(\\?))\5.)*?\4)");

            std::sregex_iterator it(message.begin(), message.end(), pattern);
            std::sregex_iterator end;

            size_t lastPos = 0;
            while (it != end)
            {
                std::smatch match = *it;

                // Add text before the match if it exists
                if (static_cast<size_t>(match.position()) > lastPos)
                {
                    components.push_back(message.substr(lastPos, match.position() - lastPos));
                }

                // Add the matched component
                components.push_back(match.str());

                lastPos = static_cast<size_t>(match.position()) + match.length();
                ++it;
            }

            // Add any remaining text after the last match
            if (lastPos < message.length())
            {
                components.push_back(message.substr(lastPos));
            }

            return components;
        }
        catch (const std::exception &e)
        {
            std::cerr << "Error in splitChatMessage: " << e.what() << std::endl;
            // Return original message as single component on error
            return {message};
        }
    }

    // Debug function to print split components
    void printSplits(const std::vector<std::string> &splits)
    {
        std::cerr << "Generated splits:\n";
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
        try
        {
            std::vector<std::string> splits = splitChatMessage(message);
            
            std::vector<std::string> selected;
            std::string current;

            for (const auto &split : splits)
            {
                if (!split.empty())
                {
                    // Check if this is a user mention that exists in our function list
                    if (split[0] == '@' && split.length() > 1 && names.find(split.substr(1)) != names.end())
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
        catch (const std::exception &e)
        {
            std::cerr << "Error in text2Phrases: " << e.what() << std::endl;
            return {message}; // Return original message on error
        }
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
        try
        {
            // Build set of valid user mentions
            std::unordered_set<std::string> userSet;
            for (const auto &entry : funcDict)
            {
                userSet.insert("@" + entry.first);
            }

            if (phrases.empty())
            {
                return {};
            }

            std::vector<std::string> preTextList(phrases.size());
            std::vector<std::string> postTextList(phrases.size());

            // Build preTextList - accumulate text before each user mention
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

            // Build postTextList in reverse order - accumulate text after each user mention
            for (int i = static_cast<int>(phrases.size()) - 1; i >= 0; --i)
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

            // Extract user phrases with their context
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
        catch (const std::exception &e)
        {
            std::cerr << "Error in phrasesByUser: " << e.what() << std::endl;
            return {};
        }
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
        try
        {
            std::string codePrefix = funcInfo.isAsync ? "await " : "";

            // Handle functions with no parameters
            if (funcInfo.paramsCount == 0)
            {
                return codePrefix + funcName + "()";
            }

            // Handle functions with 1 or 2 parameters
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

            // Handle special case for chat functions (paramsCount == -1)
            if (funcInfo.paramsCount == -1)
            {
                std::string wholeText = phrase.Pre_text + " " + phrase.Post_text;
                std::string escapedMessage = escapeTextForJSON(wholeText);
                return codePrefix + "chatThenAsk(JSON.parse(" + escapedMessage + "['a']), '" + funcName + "');";
            }

            // Log unsupported parameter counts
            std::cerr << "Warning: Unsupported paramsCount: " << funcInfo.paramsCount 
                      << " for function: " << funcName << std::endl;
            return "";
        }
        catch (const std::exception &e)
        {
            std::cerr << "Error in generateCodeSegment: " << e.what() << std::endl;
            return "";
        }
    }

    /**
     * Escapes text for JSON encoding.
     *
     * @param text The text to be escaped.
     * @return The escaped text in JSON format.
     */
    std::string escapeTextForJSON(const std::string &text)
    {
        try
        {
            json j;
            j["a"] = text;  // FIXED: Direct assignment, no double encoding
            return j.dump();
        }
        catch (const std::exception &e)
        {
            std::cerr << "Error in escapeTextForJSON: " << e.what() << std::endl;
            // Return a safe fallback
            return "{\"a\":\"Error processing text\"}";
        }
    }

    // Convert string to lowercase
    std::string to_lower(std::string s)
    {
        try
        {
            std::transform(s.begin(), s.end(), s.begin(),
                           [](unsigned char c)
                           { return std::tolower(c); });
            return s;
        }
        catch (const std::exception &e)
        {
            std::cerr << "Error in to_lower: " << e.what() << std::endl;
            return s; // Return original string on error
        }
    }

    // Debug function to print function info map contents
    void printFuncInfoMap(const std::unordered_map<std::string, FuncInfo> &map)
    {
        try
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
        catch (const std::exception &e)
        {
            std::cerr << "Error in printFuncInfoMap: " << e.what() << std::endl;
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
        try
        {
            // Handle JavaScript code prefix
            if (code.length() >= JAVASCRIPT_PREFIX_LENGTH && 
                code.substr(0, JAVASCRIPT_PREFIX_LENGTH) == JAVASCRIPT_PREFIX)
            {
                return code.substr(JAVASCRIPT_PREFIX_LENGTH);
            }

            // Check minimum code length
            if (code.length() < MIN_CODE_LENGTH)
            {
                return HELP_FUNCTION;
            }

            // Handle help commands
            std::string lowerCode = to_lower(code);
            if (lowerCode == "h" || lowerCode == "help" || lowerCode == "@h" || lowerCode == "@help")
            {
                return HELP_FUNCTION;
            }

            // Get available functions and process the input
            auto allNamesDict = getNeededFunctions();
            auto splittedPhrases = text2Phrases(code, allNamesDict);
            auto parsedJS = phrasesByUser(splittedPhrases, allNamesDict);

            // Generate code segments for each recognized phrase
            std::vector<std::string> finalCode;
            for (const auto &phrase : parsedJS)
            {
                if (phrase.User.length() > 1) // Ensure we have more than just '@'
                {
                    std::string funcName = phrase.User.substr(1);
                    auto funcInfo = getFunctionInfo(funcName);

                    if (funcInfo.paramsCount != INVALID_FUNCTION)
                    {
                        std::string codeSegment = generateCodeSegment(phrase, funcName, funcInfo);
                        if (!codeSegment.empty())
                        {
                            finalCode.push_back(codeSegment);
                        }
                    }
                }
            }

            // If no valid functions found, default to 'ask' function
            if (finalCode.empty())
            {
                const UserPhrase phrase = {"@ask", code, ""};
                std::string funcName = phrase.User.substr(1);
                auto funcInfo = getFunctionInfo(funcName);
                std::string codeSegment = generateCodeSegment(phrase, funcName, funcInfo);
                if (!codeSegment.empty())
                {
                    finalCode.push_back(codeSegment);
                }
            }

            return join(finalCode, " display_markdown(\"---\"); ");
        }
        catch (const std::exception &e)
        {
            std::cerr << "Error in anytext2code: " << e.what() << std::endl;
            return code; // Return original code as fallback
        }
    }

    // Join vector elements with delimiter
    std::string join(const std::vector<std::string> &vec, const std::string &delim)
    {
        try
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
        catch (const std::exception &e)
        {
            std::cerr << "Error in join: " << e.what() << std::endl;
            return ""; // Return empty string on error
        }
    }

    // Get function information from JavaScript module
    FuncInfo getFunctionInfo(const std::string &funcName)
    {
        try
        {
            const nlohmann::json result_json = emscripten::val::module_property("_getFunctionInfo")(funcName).as<nlohmann::json>();

            FuncInfo funcInfo;
            // Safely extract values with defaults
            funcInfo.isAsync = result_json.value("isAsync", false);
            funcInfo.paramsCount = result_json.value("paramsCount", INVALID_FUNCTION);

            return funcInfo;
        }
        catch (const std::exception &e)
        {
            std::cerr << "Error in getFunctionInfo for function '" << funcName << "': " << e.what() << std::endl;
            // Return invalid function info on error
            FuncInfo errorInfo;
            errorInfo.isAsync = false;
            errorInfo.paramsCount = INVALID_FUNCTION;
            return errorInfo;
        }
    }

    // Get map of all needed functions from JavaScript module
    std::unordered_map<std::string, FuncInfo> getNeededFunctions()
    {
        try
        {
            const nlohmann::json result_json = emscripten::val::module_property("_getNeededFunctions")().as<nlohmann::json>();

            std::unordered_map<std::string, FuncInfo> funcMap;

            for (const auto &item : result_json.items())
            {
                const std::string &funcName = item.key();
                const nlohmann::json &funcDetails = item.value();

                FuncInfo funcInfo;
                // Safely extract values with defaults
                funcInfo.isAsync = funcDetails.value("isAsync", false);
                funcInfo.paramsCount = funcDetails.value("paramsCount", INVALID_FUNCTION);

                funcMap[funcName] = funcInfo;
            }

            return funcMap;
        }
        catch (const std::exception &e)
        {
            std::cerr << "Error in getNeededFunctions: " << e.what() << std::endl;
            return {}; // Return empty map on error
        }
    }

} // namespace xeus_javascript
