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

#include <xeus-javascript/convert.hpp>

#include <chrono>

namespace nl = nlohmann;
namespace em = emscripten;

using json = nlohmann::json;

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

namespace xeus_javascript
{
    interpreter::interpreter()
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

        // Check if the current time is within 90 days of the compile time
        auto duration = std::chrono::duration_cast<days>(now - compile_time).count();

        if ((duration <= 90) && (duration >= -2))
        {
            // assuming you have a class xeus and it has a function `register_interpreter`
            xeus::register_interpreter(this);
            std::cout << "The duration is: " << duration << std::endl;
            std::cout << "The current date is within 90 days of the compile date." << std::endl;
        }
        else
        {
            std::cout << "The current date is NOT within 90 days of the compile date." << std::endl;
        }


    }

    void interpreter::execute_request_impl(xeus::xrequest_context request_context,
                                           send_reply_callback cb,
                                           int execution_counter,
                                           const std::string &code,
                                           xeus::execute_request_config config,
                                           nl::json /*user_expressions*/)
    {
        nl::json kernel_res;

        xeus::xrequest_context request_context_copy = request_context;
        auto result_promise = emscripten::val::module_property("_call_user_code")(request_context_copy, code);
        const nl::json result_json = result_promise.await().as<nl::json>();

        const bool has_error = result_json["has_error"].get<bool>();

        if (has_error)
        {

            const auto error_type = result_json["error_type"].get<std::string>();
            const auto error_message = result_json["error_message"].get<std::string>();
            const auto error_stack = result_json["error_stack"].get<std::string>();

            kernel_res["status"] = "error";
            kernel_res["ename"] = error_type;
            kernel_res["evalue"] = error_message;
            kernel_res["traceback"] = {error_stack};
            if (!config.silent)
            {
                publish_execution_error_ext(request_context, error_type, error_message, {error_stack}); // Modified by Ying. We have do it!
            }
            cb(kernel_res);
            return;
        }

        if (!config.silent)
        {
            const bool with_result = result_json["with_result"].get<bool>();
            nl::json pub_data = result_json["pub_data"];
            publish_execution_result_ext(request_context, execution_counter, std::move(pub_data), nl::json::object()); // Modified by Ying. We have do it!
        }

        auto reply = xeus::create_successful_reply(nl::json::array(), nl::json::object());
        cb(reply);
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

    nl::json interpreter::decode_sse_str(const std::string &sse_data_str, const std::string &session_id, xeus::xrequest_context request_context)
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
            update_display_data(request_context, snapshots[display_id], nl::json({}), nl::json({{"display_id", display_id}}));
        }
        else
        {
            //  std::cout<<"diaplay"<<std::endl;
            // TODO: To automatically add text/plain property!!
            display_data(request_context, snapshots[display_id], nl::json({}), nl::json({{"display_id", display_id}}));
        }

        return snapshots[display_id];
        // return snapshots[session_id];
    }

    void export_xinterpreter()
    {
        em::class_<xeus::xrequest_context>("xrequest_context")
            .function("header", &xeus::xrequest_context::header);

        em::class_<xeus::xinterpreter>("xinterpreter")
            .function("publish_stream", &interpreter::publish_stream_ext)
            .function("display_data", &interpreter::display_data_ext)
            .function("update_display_data", &interpreter::update_display_data_ext)
            .function("publish_execution_error", &interpreter::publish_execution_error_ext)
            .function("decode_sse_str", &interpreter::decode_sse_str) // Added for decoding sse
            .function("publish_execution_result", &interpreter::publish_execution_result_ext);

        em::class_<interpreter, em::base<xeus::xinterpreter>>("Iterpreter");

        // get the interpreter
        em::function("_get_interpreter", em::select_overload<interpreter *()>([]() -> interpreter *
                                                                              {
                auto i =  static_cast<interpreter*>(&xeus::get_interpreter());
                return i; }),
                     em::allow_raw_pointers());
    }

    // Overriding the methods
    void interpreter::publish_stream_ext(xeus::xrequest_context request_context, const std::string &name, const std::string &text)
    {
        std::cout << "Child class publish_stream called" << std::endl;

        elif msg_type == "stream":
                    stream_name = message["content"]["name"]
                    stream_text = message["content"]["text"]

                    if stream_name == "stdout":
                        exec_result.stdout.append(stream_text)
                    elif stream_name == "stderr":
                        exec_result.stderr.append(stream_text)
                    else:
                        assert False, f"Unsupported stream name: {stream_name}"


        publish_stream(request_context, name, text);
    }

    void interpreter::display_data_ext(xeus::xrequest_context request_context, nl::json data, nl::json metadata, nl::json transient)
    {
        std::cout << "Child class display_data called" << std::endl;

                        elif msg_type == "display_data":
                    data: Dict[ResultMimeType, Any] = message["content"]["data"]
                    metadata: Dict[str, Any] = message["content"]["metadata"]
                    transient: Dict[str, Any] = message["content"]["transient"]
                    exec_result.displays.append(
                        DisplayData(data=data, metadata=metadata, transient=transient),
                    )

        display_data(request_context, data, metadata, transient);
    }

    void interpreter::update_display_data_ext(xeus::xrequest_context request_context, nl::json data, nl::json metadata, nl::json transient)
    {
        std::cout << "Child class update_display_data called" << std::endl;

                        elif msg_type == "update_display_data":
                    data: Dict[ResultMimeType, Any] = message["content"]["data"]
                    metadata: Dict[str, Any] = message["content"]["metadata"]
                    transient: Dict[str, Any] = message["content"]["transient"]
                    exec_result.displays.append(
                        DisplayData(data=data, metadata=metadata, transient=transient),
                    )
                    
        update_display_data(request_context, data, metadata, transient);
    }

    void interpreter::publish_execution_result_ext(xeus::xrequest_context request_context, int execution_count, nl::json data, nl::json metadata)
    {
        std::cout << "Child class publish_execution_result called" << std::endl;
                    
                        elif msg_type == "execute_result":
                    execute_result = message["content"]["data"]
                    exec_result.result = execute_result

        publish_execution_result(request_context, execution_count, data, metadata);
    }

    void interpreter::publish_execution_error_ext(xeus::xrequest_context request_context, const std::string &ename, const std::string &evalue, const std::vector<std::string> &trace_back)
    {
        std::cout << "Child class publish_execution_error called" << std::endl;
        
        elif msg_type == "error":
                    error_name = message["content"]["ename"]
                    error_value = message["content"]["evalue"]
                    error_traceback_lines = message["content"]["traceback"]
                    if error_traceback_lines is None:
                        error_traceback_lines = [f"{error_name}: {error_value}"]
                    error_traceback = "\n".join(error_traceback_lines)
                    exec_result.error = error_traceback

        publish_execution_error(request_context, ename, evalue, trace_back);
    }

    EnvExecution::EnvExecution(const std::string &exec_id, const std::string &code, const std::string &exec_type = "user")
        : exec_id(exec_id), code(code), exec_type(exec_type) {}
};


