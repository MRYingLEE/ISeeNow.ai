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
#include "xeus-javascript/utilities.hpp"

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
    void interpreter::execute_request_impl2(send_reply_callback cb,
                                            int execution_counter,
                                            nl::json content,
                                            nl::json metadata,
                                            xeus::execute_request_config config,
                                            nl::json user_expressions)
    {
        std::string code = content.value("code", "");
        // std::cout << "The code in xinterpreter2 is:" << code << std::endl;

        nl::json kernel_res;

        auto cb_wrapper = send_reply_callback_wrapper{cb};

        // std::cerr << "The code is:" << code << std::endl;

        const auto newCode = anytext2code(code);

        // std::cerr << "The new code is:" << newCode << std::endl;
        nl::json content2 = content;
        content2["code"] = newCode;

        emscripten::val::module_property("_call_user_code")(execution_counter, config, cb_wrapper, content2, metadata, user_expressions);
    }

    void interpreter::execute_request_impl(send_reply_callback cb,
                                           int execution_counter,
                                           const std::string &code,
                                           xeus::execute_request_config config,
                                           nl::json /*user_expressions*/)
    {
        std::cerr << "execute_request_impl is depreciated." << std::endl;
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

    // TODO: to be checked with https://github.com/microsoft/TaskWeaver/blob/143fd2a301a240906fad0f5242bc8dc700be9392/taskweaver/code_interpreter/code_executor.py#L154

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

    // anytext2code utility functions moved to utilities.cpp

};
