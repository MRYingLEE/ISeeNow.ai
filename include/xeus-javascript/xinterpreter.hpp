/***************************************************************************
 * Copyright (c) 2024, Thorsten Beier
 *
 * Distributed under the terms of the BSD 3-Clause License.
 *
 * The full license is in the file LICENSE, distributed with this software.
 ****************************************************************************/

#ifndef XEUS_JAVASCRIPT_INTERPRETER_HPP
#define XEUS_JAVASCRIPT_INTERPRETER_HPP

#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wattributes"
#endif

#include <string>
#include <memory>

#include "nlohmann/json.hpp"

#include "xeus_javascript_config.hpp"
#include "xeus/xinterpreter.hpp"

namespace nl = nlohmann;

namespace xeus_javascript
{

    void publish_stdout_stream(const std::string &message);
    void publish_stderr_stream(const std::string &message);
    void display_data(const std::string &json_str);
    void update_display_data(const std::string &json_str);

    void publish_execution_result(const std::string jstring);
    void publish_execution_error(const std::string jstring);

    class XEUS_JAVASCRIPT_API interpreter : public xeus::xinterpreter
    {
    private:
        EnvExecution exec_result("", "", "user");
    public:
        interpreter();
        virtual ~interpreter() = default;

        inline std::string name() const
        {
            // return "xjavascript";
            return "AI";
        }

        std::unordered_map<std::string, nlohmann::json> snapshots;

        nlohmann::json decode_sse_str(const std::string &sse_data_str, const std::string &session_id, xeus::xrequest_context request_context);
        // Added to memorize published messages
        void publish_stream_ext(xeus::xrequest_context request_context, const std::string &name, const std::string &text);
        void display_data_ext(xeus::xrequest_context request_context, nl::json data, nl::json metadata, nl::json transient);
        void update_display_data_ext(xeus::xrequest_context request_context, nl::json data, nl::json metadata, nl::json transient);
        void publish_execution_result_ext(xeus::xrequest_context request_context, int execution_count, nl::json data, nl::json metadata);
        void publish_execution_error_ext(xeus::xrequest_context request_context,
                                         const std::string &ename,
                                         const std::string &evalue,
                                         const std::vector<std::string> &trace_back);

        void initExecutionResult(const std::string &exec_id, const std::string &code, const std::string &exec_type = "user");
        EnvExecution getExecutionResult();
        std::string getExecutionResult4AI();

    protected:
        void configure_impl() override;

        void execute_request_impl(xeus::xrequest_context request_context,
                                  send_reply_callback cb,
                                  int execution_counter,
                                  const std::string &code,
                                  xeus::execute_request_config config,
                                  nl::json user_expressions) override;

        nl::json complete_request_impl(const std::string &code, int cursor_pos) override;

        nl::json inspect_request_impl(const std::string &code,
                                      int cursor_pos,
                                      int detail_level) override;

        nl::json is_complete_request_impl(const std::string &code) override;

        nl::json kernel_info_request_impl() override;

        void shutdown_request_impl() override;
    };

    void export_xinterpreter();

    using json = nlohmann::json;

    struct DisplayData
    {
        json data;
        json metadata;
        json transient;
    };

    //https://github.com/microsoft/TaskWeaver/blob/main/taskweaver/ces/environment.py#L42

    class EnvExecution
    {
    public:
        std::string exec_id;
        std::string code;
        std::string exec_type = "user";

        // streaming output
        std::vector<std::string> stdout;
        std::vector<std::string> stderr;
        std::vector<DisplayData> displays;

        // final output
        std::map<std::string, std::string> result;
        std::string error;

        EnvExecution(const std::string &exec_id, const std::string &code, const std::string &exec_type = "user")
            : exec_id(exec_id), code(code), exec_type(exec_type) {}
    };

}

#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif

#endif
