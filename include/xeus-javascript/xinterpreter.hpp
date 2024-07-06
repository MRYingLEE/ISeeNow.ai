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
#include <vector>
#include <unordered_map>

using json = nlohmann::json;

namespace nl = nlohmann;

// // Trimming functions
// std::string ltrim(const std::string &s)
// {
//     std::string result = s;
//     result.erase(result.begin(), std::find_if(result.begin(), result.end(), [](unsigned char ch)
//                                               { return !std::isspace(ch); }));
//     return result;
// }

// std::string rtrim(const std::string &s)
// {
//     std::string result = s;
//     result.erase(std::find_if(result.rbegin(), result.rend(), [](unsigned char ch)
//                               { return !std::isspace(ch); })
//                      .base(),
//                  result.end());
//     return result;
// }

// std::string trim(const std::string &s)
// {
//     return ltrim(rtrim(s));
// }

namespace xeus_javascript
{

    // Alias for nlohmann::json
    using json = nlohmann::json;

    // Enumeration for Artifact Type
    enum class ArtifactType
    {
        FILE,
        IMAGE,
        SVG,
        UNKNOWN
    };

    // Structure to hold display-related data
    struct DisplayData
    {
        json data;
        json metadata;
        json transient;
    };

    // Structure to hold environment execution-related data
    struct EnvExecution
    {
        std::string exec_id;
        std::string code;
        std::string exec_type;
        std::vector<std::string> std_out;
        std::vector<std::string> std_err;
        std::vector<DisplayData> displays;
        json result;
        std::string error;

        // Constructor
        EnvExecution(const std::string &exec_id, const std::string &code, const std::string &exec_type = "user")
            : exec_id(exec_id), code(code), exec_type(exec_type) {}
    };

    // Structure for ExecutionArtifact
    struct ExecutionArtifact
    {
        std::string name;
        ArtifactType type;
        std::string mime_type;
        std::string original_name;
        std::string file_name;
        std::string file_content;
        std::string file_content_encoding;
        std::string preview;

        // Constructor
        ExecutionArtifact()
            : type(ArtifactType::UNKNOWN),
              //: type(ArtifactType::FILE),
              file_content_encoding("str")
        {
        }

        static ExecutionArtifact from_dict(const std::map<std::string, std::string> &d)
        {
            ExecutionArtifact artifact;
            artifact.name = d.at("name");
            // TODO: check artifacts type
            artifact.type = /* convert d["type"] to ArtifactType */ ArtifactType::UNKNOWN; // type: ignore
            artifact.mime_type = d.at("mime_type");
            artifact.original_name = d.at("original_name");
            artifact.file_name = d.at("file_name");
            artifact.file_content = d.at("file_content");
            artifact.preview = d.at("preview");
            return artifact;
        }

        std::map<std::string, std::string> to_dict() const
        {
            return {
                {"name", name},
                {"type", /* convert ArtifactType to string */ "file"},
                {"mime_type", mime_type},
                {"original_name", original_name},
                {"file_name", file_name},
                {"file_content", file_content},
                {"preview", preview}};
        }
    };

    // Structure for ExecutionResult
    struct ExecutionResult
    {
        std::string execution_id;
        std::string code;
        bool is_success;
        std::string error;
        json output;
        std::vector<std::string> std_out;
        std::vector<std::string> std_err;
        std::vector<std::tuple<std::string, std::string, std::string>> log;
        std::vector<ExecutionArtifact> artifact;

        // Constructor
        ExecutionResult(const std::string &exec_id, const std::string &code)
            : execution_id(exec_id), code(code), is_success(false), error("") {}
    };

    // // Parsing function
    // ExecutionResult parse_exec_result(const EnvExecution &exec_result, const std::map<std::string, json> *extra_result = nullptr);

    // // Function to format code output
    // std::string format_code_output(const ExecutionResult &result, int indent = 0, bool with_code = true, const std::string &code_mask = "", bool use_local_uri = false);

    //// Helper function to convert ArtifactType to string (placeholder)
    // std::string artifactTypeToString(ArtifactType type);
    struct XEUS_JAVASCRIPT_API send_reply_callback_wrapper
    {
        xeus::xinterpreter::send_reply_callback callback;
        void call(const nl::json &reply) const;

        void reply_success() const;
        void reply_error(const std::string &error_type, const std::string &error_message, const std::string &error_stack) const;
    };

    class XEUS_JAVASCRIPT_API interpreter : public xeus::xinterpreter
    {
    private:
        EnvExecution exec_result;
        nlohmann::json result4AI_json;

    public:
        void initExecutionResult(const std::string &exec_id, const std::string &code, const std::string &exec_type = "user")
        {
            exec_result.exec_id = exec_id;
            exec_result.code = code;
            // std::cout << "exec_result.code:" << exec_result.code <<std::endl;
            exec_result.exec_type = exec_type;

            exec_result.std_out.clear();
            exec_result.std_err.clear();
            exec_result.displays.clear();
            exec_result.result.clear();
            exec_result.error = "";
        };

        EnvExecution getExecutionResult();
        nl::json getJSExecutionResult4AI();

        interpreter();
        virtual ~interpreter() = default;

        inline std::string name() const
        {
            // return "xjavascript";
            return "AI";
        }
        void js_publish_execution_error(const std::string &error_type, const std::string &error_message, const std::string &error_stack);

        std::unordered_map<std::string, nlohmann::json> snapshots;

        nlohmann::json decode_sse_str(const std::string &sse_data_str, const std::string &session_id);
        // Added to memorize published messages
        // void publish_stream_ext(xeus::xrequest_context request_context, const std::string &name, const std::string &text);
        // void display_data_ext(xeus::xrequest_context request_context, nl::json data, nl::json metadata, nl::json transient);
        // void update_display_data_ext(xeus::xrequest_context request_context, nl::json data, nl::json metadata, nl::json transient);
        // void publish_execution_result_ext(xeus::xrequest_context request_context, int execution_count, nl::json data, nl::json metadata);
        // void publish_execution_error_ext(xeus::xrequest_context request_context,
        //                                  const std::string &ename,
        //                                  const std::string &evalue,
        //                                  const std::vector<std::string> &trace_back);

    protected:
        void configure_impl() override;

        void execute_request_impl(send_reply_callback cb,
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

    void publish_stdout_stream(const std::string &message);
    void publish_stderr_stream(const std::string &message);
    void display_data(const std::string &json_str);
    void update_display_data(const std::string &json_str);

    void publish_execution_result(const std::string jstring);
    void publish_execution_error(const std::string jstring);

    // anytext2code

    // Constants
    constexpr const char *JAVASCRIPT_PREFIX = "```javascript";
    constexpr size_t JAVASCRIPT_PREFIX_LENGTH = 13;
    constexpr size_t MIN_CODE_LENGTH = 2;
    constexpr const char *HELP_FUNCTION = "help();";
    constexpr int INVALID_FUNCTION = -2;

    struct FuncInfo
    {
        bool isAsync;
        int paramsCount;
    };

    struct UserPhrase
    {
        std::string User;
        std::string Pre_text;
        std::string Post_text;
    };

    std::vector<std::string> splitChatMessage(const std::string &message);
    std::vector<std::string> text2Phrases(const std::string &message, const std::unordered_map<std::string, FuncInfo> &names);
    std::vector<UserPhrase> phrasesByUser(const std::vector<std::string> &phrases, const std::unordered_map<std::string, FuncInfo> &funcDict);
    std::string generateCodeSegment(const UserPhrase &phrase, const std::string &funcName, const FuncInfo &funcInfo);
    std::string escapeTextForJSON(const std::string &text);
    std::string anytext2code(const std::string &code);

    std::string join(const std::vector<std::string> &vec, const std::string &delim);
    // External function declarations

    std::unordered_map<std::string, FuncInfo> getNeededFunctions();
    FuncInfo getFunctionInfo(const std::string &funcName);

    // Global variables (consider making these part of a class in a real-world application)
    extern std::unordered_map<std::string, bool> AIEngine_roles;
    extern std::unordered_map<std::string, bool> AIEngine_actions;

}

#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif

#endif