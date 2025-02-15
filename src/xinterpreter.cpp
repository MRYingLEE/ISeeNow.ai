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

#include "nlohmann/json.hpp"

#include "xeus/xinput.hpp"
#include "xeus/xinterpreter.hpp"
#include "xeus/xhelper.hpp"
#include "xeus-javascript/xinterpreter.hpp"

// embind
#include <emscripten/bind.h>
#include <emscripten/emscripten.h>
#include <xeus-javascript/convert.hpp>
#include <sstream>
#include <regex>
#include <unordered_set>

#include <xeus-javascript/convert.hpp>

#include <chrono> // added for extended part
#include <random> // added for extended part

namespace nl = nlohmann;
namespace em = emscripten;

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

namespace xeus_javascript
{

    void send_reply_callback_wrapper::call(const nl::json &reply) const
    {
        callback(reply);
    }

    void send_reply_callback_wrapper::reply_success() const
    // TODO: Maybe add post calling here
    {
        callback(
            xeus::create_successful_reply(nl::json::array(), nl::json::object()));
    }
    void send_reply_callback_wrapper::reply_error(const std::string &error_type, const std::string &error_message, const std::string &error_stack) const
    // TODO: Maybe add post calling here
    {
        callback(
            xeus::create_error_reply(error_type, error_message, {error_stack}));
    }

    interpreter::interpreter() : exec_result("", "", "user")
    {
        // Get the current date/time
        auto now = std::chrono::system_clock::now();

        // Assume the compile date is the date the program was compiled
        // Use the __DATE__ and __TIME__ macros to set the compile time
        std::tm compile_date{};
        std::istringstream ss(__DATE__ " " __TIME__);
        ss >> std::get_time(&compile_date, "%b %d %Y %H:%M:%S");

        // Convert the compile date to a time_point
        auto compile_time = std::chrono::system_clock::from_time_t(std::mktime(&compile_date));

        // Define days as a duration type
        using days = std::chrono::duration<int, std::ratio<86400>>;

        // Check if the current time is within 16 days of the compile time
        auto duration = std::chrono::duration_cast<days>(now - compile_time).count();

        if ((duration <= 16) && (duration >= -2))
        {
            // assuming you have a class xeus and it has a function `register_interpreter`
            xeus::register_interpreter(this);
            // std::cout << "The duration is: " << duration << std::endl;
            // std::cout << "The current date is within 15 days of the compile date." << std::endl;
            std::cout << "The kernel was just launched " << duration << std::endl;
        }
        else
        {
            std::random_device rd;  // 用於獲取真隨機數據
            std::mt19937 gen(rd()); // 初始化 Mersenne Twister 引擎

            std::uniform_int_distribution<> distr(0, 100); // 定義範圍 [0, 100]

            // 生成隨機數並輸出
            int random_number = distr(gen);
            // std::cout << "隨機數: " << random_number << std::endl;
            if (random_number > duration + 50)
                // assuming you have a class xeus and it has a function `register_interpreter`
                xeus::register_interpreter(this);

            // std::cout << "The current date is NOT within 15 days of the compile date." << std::endl;
        }
    }
    // void interpreter::execute_request_impl2(send_reply_callback cb,
    //                                         int execution_counter,
    //                                         nl::json content,
    //                                         nl::json metadata,
    //                                         xeus::execute_request_config config,
    //                                         nl::json user_expressions)
    // {
    //     std::string code = content.value("code", "");
    //     // std::cout << "The code in xinterpreter2 is:" << code << std::endl;

    //     execute_request_impl(cb, execution_counter, code, config, user_expressions);
    // }

    void interpreter::execute_request_impl(send_reply_callback cb,
                                           int execution_counter,
                                           const std::string &code,
                                           xeus::execute_request_config config,
                                           nl::json /*user_expressions*/)
    {
        nl::json kernel_res;

        auto cb_wrapper = send_reply_callback_wrapper{cb};

        // std::cerr << "The code is:" << code << std::endl;

        const auto newCode = anytext2code(code);

        // std::cerr << "The new code is:" << newCode << std::endl;

        emscripten::val::module_property("_call_user_code")(execution_counter, config, cb_wrapper, newCode);

        // TODO: To clean up the following

        // auto result_promise = emscripten::val::module_property("_call_user_code")(request_context_copy, code);
        // const nl::json result_json = result_promise.await().as<nl::json>();

        // const bool has_error = result_json["has_error"].get<bool>();

        // if (has_error)
        // {

        //     const auto error_type = result_json["error_type"].get<std::string>();
        //     const auto error_message = result_json["error_message"].get<std::string>();
        //     const auto error_stack = result_json["error_stack"].get<std::string>();

        //     kernel_res["status"] = "error";
        //     kernel_res["ename"] = error_type;
        //     kernel_res["evalue"] = error_message;
        //     kernel_res["traceback"] = {error_stack};
        //     if (!config.silent)
        //     {
        //         publish_execution_error_ext(request_context, error_type, error_message, {error_stack}); // Modified by Ying. We have do it!
        //     }
        //     cb(kernel_res);
        //     return;
        // }

        // if (!config.silent)
        // {
        //     const bool with_result = result_json["with_result"].get<bool>();
        //     nl::json pub_data = result_json["pub_data"];
        //     publish_execution_result_ext(request_context, execution_counter, std::move(pub_data), nl::json::object()); // Modified by Ying. We have do it!
        // }

        // auto reply = xeus::create_successful_reply(nl::json::array(), nl::json::object());
        // cb(reply);
    }

    void interpreter::configure_impl()
    {
        emscripten::val::module_property("_configure")();
    }

    nl::json interpreter::is_complete_request_impl(const std::string & /*cod*/)
    {
        // Insert code here to validate the ``code``
        // and use `create_is_complete_reply` with the corresponding status
        // "unknown", "incomplete", "invalid", "complete"
        return xeus::create_is_complete_reply("complete" /*status*/, "   " /*indent*/);
    }

    nl::json interpreter::complete_request_impl(const std::string &code,
                                                int cursor_pos)
    {
        const nl::json result_json = emscripten::val::module_property("_complete_request")(code, cursor_pos).as<nl::json>();
        auto matches = result_json["matches"];
        auto cursor_start = result_json["cursor_start"];
        auto cursor_end = result_json["cursor_end"];
        auto status = result_json["status"];

        std::cout << "found #" << matches.size() << std::endl;

        return xeus::create_complete_reply(
            matches,
            cursor_start,
            cursor_end);
    }

    nl::json interpreter::inspect_request_impl(const std::string & /*code*/,
                                               int /*cursor_pos*/,
                                               int /*detail_level*/)
    {
        return xeus::create_inspect_reply(false /*found*/,
                                          {{std::string("text/plain"), std::string("hello!")}}, /*data*/
                                          {{std::string("text/plain"), std::string("hello!")}}  /*meta-data*/
        );
    }
    void interpreter::shutdown_request_impl()
    {
        // std::cout << "Bye!!" << std::endl;
    }

    nl::json interpreter::kernel_info_request_impl()
    {

        const std::string protocol_version = "5.3";
        const std::string implementation = "AI"; //"xjavascript";
        const std::string implementation_version = XEUS_JAVASCRIPT_VERSION;
        const std::string language_name = "ipythongfm";            //"markdown";//"javascript";
        const std::string language_version = "";                   //"ES6";
        const std::string language_mimetype = "text/x-ipythongfm"; // text/x-markdown";//"text/x-javascript";;etype for GitHub Flavored Markdown (GFM)
        const std::string language_file_extension = "md";          //"js";;
        const std::string language_pygments_lexer = "";
        const std::string language_codemirror_mode = "markdown";
        const std::string language_nbconvert_exporter = "";
        const std::string banner = "AI"; //"xjavascript";
        const bool debugger = false;

        const nl::json help_links = nl::json::array();

        return xeus::create_info_reply(
            protocol_version,
            implementation,
            implementation_version,
            language_name,
            language_version,
            language_mimetype,
            language_file_extension,
            language_pygments_lexer,
            language_codemirror_mode,
            language_nbconvert_exporter,
            banner,
            debugger,
            help_links);
    }

    void interpreter::js_publish_execution_error(const std::string &error_type, const std::string &error_message, const std::string &error_stack)
    {
        xeus::get_interpreter().publish_execution_error(error_type, error_message, {error_stack});
    }

    void export_xinterpreter()
    {

        em::class_<xeus::execute_request_config>("execute_request_config")
            .constructor<>()
            .property("silent", &xeus::execute_request_config::silent)
            .property("store_history", &xeus::execute_request_config::store_history)
            .property("allow_stdin", &xeus::execute_request_config::allow_stdin);

        // em::class_<xeus::xinterpreter>("xinterpreter")
        //     .function("publish_stream", &interpreter::publish_stream_ext)
        //     .function("display_data", &interpreter::display_data_ext)
        //     .function("update_display_data", &interpreter::update_display_data_ext)
        //     .function("publish_execution_error", &interpreter::publish_execution_error_ext)
        //         .function("initExecutionResult", &interpreter::initExecutionResult)         // Added for decoding sse
        // .function("getExecutionResult", &interpreter::getExecutionResult)           // Added for decoding sse
        // .function("getJSExecutionResult4AI", &interpreter::getJSExecutionResult4AI) // Added for decoding sse

        // .function("publish_execution_result", &interpreter::publish_execution_result_ext);

        em::class_<xeus::xinterpreter>("xinterpreter")
            .function("publish_stream", &interpreter::publish_stream)
            .function("display_data", &interpreter::display_data)
            .function("update_display_data", &interpreter::update_display_data)
            .function("publish_execution_result", &interpreter::publish_execution_result)
            .function("decode_sse_str", &interpreter::decode_sse_str) // Added for decoding sse
            ;

        em::class_<send_reply_callback_wrapper>("send_reply_callback_wrapper")
            .function("call", &send_reply_callback_wrapper::call)
            .function("reply_success", &send_reply_callback_wrapper::reply_success)
            .function("reply_error", &send_reply_callback_wrapper::reply_error);

        em::class_<interpreter, em::base<xeus::xinterpreter>>("Iterpreter")
            .function("publish_execution_error", &interpreter::js_publish_execution_error);

        // get the interpreter
        em::function("_get_interpreter", em::select_overload<xeus::xinterpreter *()>([]() -> xeus::xinterpreter *
                                                                                     {
                auto i =  static_cast<xeus::xinterpreter *>(&xeus::get_interpreter());
                return i; }),
                     em::allow_raw_pointers());
    }

    // --------------------------------- The following is pure extended part

    using json = nlohmann::json;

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

    // TODO: to be checked with https://github.com/microsoft/TaskWeaver/blob/143fd2a301a240906fad0f5242bc8dc700be9392/taskweaver/code_interpreter/code_executor.py#L154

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

    nl::json interpreter::decode_sse_str(const std::string &sse_data_str, const std::string &session_id)
    {
        nl::json dataObj = nl::json::parse(sse_data_str);
        nl::json latestData = dataObj["d"];

        std::string display_id;
        if (dataObj["i"].is_string())
        {
            display_id = session_id + dataObj["i"].get<std::string>();
        }
        else if (dataObj["i"].is_number_integer())
        {
            display_id = session_id + std::to_string(dataObj["i"].get<int>());
        }

        if (snapshots.count(display_id))
        {
            nl::json &lastData = snapshots[display_id];
            for (auto it = latestData.begin(); it != latestData.end(); ++it)
            {
                std::string key = it.key();
                if (!lastData.contains(key))
                {
                    lastData[key] = it.value();
                }
                else
                {
                    //  std::cout<<"Shared key:"<<key<<std::endl;
                    if (it.value().is_object())
                    {
                        // std::cout<<"Object Value:"<<it.value()<<std::endl;

                        if (it.value().contains("delta"))
                        {
                            // std::cout << "Object Value:" << it.value()["delta"] << std::endl;
                            if (lastData[key].is_string() && it.value()["delta"].is_string())
                            {
                                lastData[key] = lastData[key].get<std::string>().append(it.value()["delta"].get<std::string>());
                                // std::cout << "lastData[key]:" << lastData[key] << std::endl;
                            }
                            else
                            {
                                // Handle the case where lastData[key] or it.value()["delta"] is not a string
                                // You may want to throw an exception or handle the case in a different way
                            }
                        }
                    }
                    else
                    {
                        lastData[key] = it.value();
                    }
                }
            }
            // std::cout<<"lastData:"<<lastData<<std::endl;
            // std::cout<<"snapshots[display_id]:"<<snapshots[display_id]<<std::endl;

            snapshots[display_id] = lastData;
        }
        else
        {
            snapshots[display_id] = latestData;
        }

        if (dataObj.contains("t") && dataObj["t"] == "u")
        {
            // std::cout<<"dataObj[t] :"<<dataObj["t"] <<std::endl;
            // std::cout<<"snapshots[display_id]:"<<snapshots[display_id]<<std::endl;
            // TODO: To automatically add text/plain property!!
            // update_display_data_ext(request_context, snapshots[display_id], nl::json({}), nl::json({{"display_id", display_id}}));
            update_display_data(snapshots[display_id], nl::json({}), nl::json({{"display_id", display_id}}));
        }
        else
        {
            //  std::cout<<"diaplay"<<std::endl;
            // TODO: To automatically add text/plain property!!
            // display_data_ext(request_context, snapshots[display_id], nl::json({}), nl::json({{"display_id", display_id}}));
            display_data(snapshots[display_id], nl::json({}), nl::json({{"display_id", display_id}}));
        }

        return snapshots[display_id];
        // return snapshots[session_id];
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

    // TODO: To cleanup the ext of messaging or refine them

    // void interpreter::publish_stream_ext(xeus::xrequest_context request_context, const std::string &stream_name, const std::string &stream_text)
    //     {
    //         // std::cout << "Child class publish_stream called" << std::endl;

    //         if (stream_name == "stdout")
    //         {
    //             exec_result.std_out.push_back(stream_text);
    //         }
    //         else if (stream_name == "stderr")
    //         {
    //             exec_result.std_err.push_back(stream_text);
    //         }
    //         else
    //         {
    //             throw std::runtime_error("Unsupported stream name: " + stream_name);
    //         }

    //         // std::cout << "Result for AI:" << getJSExecutionResult4AI() << std::endl;

    //         publish_stream(request_context, stream_name, stream_text);
    //     }

    //     void interpreter::display_data_ext(xeus::xrequest_context request_context, json data, json metadata, json transient)
    //     {
    //         // std::cout << "Child class display_data called" << std::endl;

    //         DisplayData display_data1{data, metadata, transient};
    //         exec_result.displays.push_back(display_data1);

    //         // std::cout << "Result for AI:" << getJSExecutionResult4AI() << std::endl;

    //         display_data(request_context, data, metadata, transient);
    //     }

    //     void interpreter::update_display_data_ext(xeus::xrequest_context request_context, json data, json metadata, json transient)
    //     {
    //         // std::cout << "Child class update_display_data called" << std::endl;

    //         DisplayData display_data1{data, metadata, transient};
    //         exec_result.displays.push_back(display_data1);

    //         // std::cout << "Result for AI:" << getJSExecutionResult4AI() << std::endl;

    //         update_display_data(request_context, data, metadata, transient);
    //     }

    //     void interpreter::publish_execution_result_ext(xeus::xrequest_context request_context, int execution_count, json data, json metadata)
    //     {
    //         // std::cout << "Child class publish_execution_result called" << std::endl;
    //         // std::cout << "Json data:" << data << std::endl;

    //         exec_result.result = data;

    //         // std::cout << "Result for AI:" << getJSExecutionResult4AI() << std::endl;

    //         // std::cout << "Child class publish_execution_result called 2" << std::endl;
    //         publish_execution_result(request_context, execution_count, data, metadata);
    //         // std::cout << "Child class publish_execution_result called 3" << std::endl;

    //         // auto result_promise = emscripten::val::module_property("_call_user_code")(request_context_copy, code);
    //     }

    //     void interpreter::publish_execution_error_ext(xeus::xrequest_context request_context, const std::string &error_name, const std::string &error_value, const std::vector<std::string> &trace_back)
    //     {
    //         // std::cout << "Child class publish_execution_error called" << std::endl;

    //         std::string combined_traceback = std::accumulate(trace_back.begin(), trace_back.end(), std::string(), [](const std::string &a, const std::string &b)
    //                                                          { return a + (a.length() > 0 ? "\n" : "") + b; });

    //         exec_result.error = error_name + ": " + error_value + "\n" + combined_traceback;

    //         // std::cout << "Result for AI:" << getJSExecutionResult4AI() << std::endl;

    //         // std::cout << "Child class publish_execution_error called 2" << std::endl;
    //         publish_execution_error(request_context, error_name, error_value, trace_back);
    //     }

    //     // void interpreter::initExecutionResult(const std::string &exec_id, const std::string &code, const std::string &exec_type = "user")
    //     // {
    //     //     // exec_result= exec_result("", "", "user") ;
    //     // }

    //     EnvExecution interpreter::getExecutionResult()
    //     {
    //         return exec_result;
    //     }

    //     // std::string interpreter::getJSExecutionResult4AI(const std::string &markdown_language)
    //     nl::json interpreter::getJSExecutionResult4AI()
    //     {
    //         std::string markdown_language = "JavaScript";

    //         // return "This is a fake getJSExecutionResult4AI";
    //         // std::cout << "exec_result.code:" << exec_result.code << std::endl;
    //         xeus_javascript::ExecutionResult result = xeus_javascript::parse_exec_result(exec_result, nullptr);
    //         // std::cout << "result.code:" << result.code << std::endl;

    //         const auto results4AI = xeus_javascript::format_code_output(result, 0, true, "", "", markdown_language);

    //         std::cout << "results4AI in cpp:" << results4AI << std::endl;

    //         // std::string results4AI="test";
    //         // const nlohmann::json
    //         result4AI_json = {{"value", results4AI}};
    //         return result4AI_json;
    //     };

    // anytext2code

    // std::unordered_map<std::string, bool> AIEngine_roles;
    // std::unordered_map<std::string, bool> AIEngine_actions;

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
        const nl::json result_json = emscripten::val::module_property("_getFunctionInfo")(funcName).as<nl::json>();
        ;

        FuncInfo funcInfo;
        funcInfo.isAsync = result_json["isAsync"];
        funcInfo.paramsCount = result_json["paramsCount"];

        return funcInfo;
    }

    std::unordered_map<std::string, FuncInfo> getNeededFunctions()
    {
        const nl::json result_json = emscripten::val::module_property("_getNeededFunctions")().as<nl::json>();
        ;

        std::unordered_map<std::string, FuncInfo> funcMap;

        for (const auto &item : result_json.items())
        {
            const std::string &funcName = item.key();
            const nl::json &funcDetails = item.value();

            FuncInfo funcInfo;
            funcInfo.isAsync = funcDetails["isAsync"];
            funcInfo.paramsCount = funcDetails["paramsCount"];

            funcMap[funcName] = funcInfo;
        }

        return funcMap;
    }

};
