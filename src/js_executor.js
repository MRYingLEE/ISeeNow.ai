//======================================= javascript executor for AI =============================


// We should define reply_callback for the code executor
// The following code is c++ version for a normal code executor

// void send_reply_callback_wrapper::call(const nl::json &reply) const
// {
//     callback(reply);
// }

// void send_reply_callback_wrapper::reply_success() const
// // TODO: Maybe add post calling here
// {
//     callback(
//         xeus::create_successful_reply(nl::json::array(), nl::json::object()));
// }
// void send_reply_callback_wrapper::reply_error(const std::string &error_type, const std::string &error_message, const std::string &error_stack) const
// // TODO: Maybe add post calling here
// {
//     callback(
//         xeus::create_error_reply(error_type, error_message, {error_stack}));
// }


async function call_javascript_code(/*execution_counter, config,  reply_callback,*/ code) {
    // We may need a Linter to improve the response speed!!!

    //TODO: Capture the running related messages, just like https://github.com/microsoft/TaskWeaver/blob/143fd2a301a240906fad0f5242bc8dc700be9392/taskweaver/ces/environment.py#L495
    // We have to capture the messages at Kernel side instead of UI side for we need it at Kernel.

    //TODO: return the displays as JSON text for AI also. 
    // https://github.com/microsoft/TaskWeaver/blob/143fd2a301a240906fad0f5242bc8dc700be9392/taskweaver/ces/environment.py#L605


    try {

        const ret = make_async_from_code(code);
        const async_function = ret.async_function;

        let result_promise = async_function();

        let data = {};

        if (ret.with_return) {
            let result_holder = await result_promise;
            let result = result_holder[0];
            data = Module["ijs"]["get_mime_bundle"](result);
            // if (!config.silent) {
            //  Module.get_interpreter().publish_execution_result(execution_counter, data, {});
            // }
            publish_execution_result(/*request_context, execution_counter ,*/ result.data, {});
            // added to capture the result -- Ying -end


        }
        else {
            await result_promise;
        }
        // reply_callback.reply_success();
    }
    catch (err) {

        // if the error is an integer,  then
        // its a c++ exception ptr
        // so we need to get the error message

        if (typeof err === "number") {
            let msg = Module["get_exception_message"](err);

            // if promise
            if (msg instanceof Promise) {
                msg = await msg;
            }
            //Module.get_interpreter().publish_execution_error("C++ Exception", `${msg}`, "");
            publish_execution_error("C++ Exception", `${msg}`, "");
            // reply_callback.reply_error("C++ Exception", `${msg}`, "");
        }
        else {
            // remove a bunch of noise from the stack
            let err_stack_str = `${err.stack || ""}`;
            let err_stack_lines = err_stack_str.split("\n");
            let used_lines = [];
            for (const line of err_stack_lines) {
                if (line.includes("make_async_from_code ")) {
                    break;
                }
                used_lines.push(line);
            }
            err_stack_str = used_lines.join("\n");
            // Module.get_interpreter().publish_execution_error(`${err.name || "UnkwownError"}`, `${err.message || ""}`, `${err_stack_str}`);
            publish_execution_error(`${err.name || "UnkwownError"}`, `${err.message || ""}`, `${err_stack_str}`);
            // reply_callback.reply_error(`${err.name || "UnkwownError"}`, `${err.message || ""}`, `${err_stack_str}`);
        }
    }
    finally {
        // config.delete();
        // reply_callback.delete();
    }

}

globalThis.call_javascript_code = call_javascript_code;


// Improved JavaScript code for handling execution results and errors  

// Define a global execution result object for storing outputs  
globalThis.globalExecResult = {
    collecting: false,
    stdout: [],
    stderr: [],
    displays: [],
    result: {},
    error: ""
};

// Publish stream based on the name (stdout or stderr)  
function publish_stream(requestContext, name, text) {
    // Directly publish stream without unnecessary variable assignments  
    Module.interpreter.publish_stream(requestContext, name, text);

    console.debug(`publish_stream(${requestContext}, ${name}, ${text})`);

    if (!globalExecResult.collecting) return;

    // Using switch case for cleaner handling of multiple conditions  
    switch (name) {
        case 'stdout':
            globalExecResult.stdout.push(text);
            break;
        case 'stderr':
            globalExecResult.stderr.push(text);
            break;
        default:
            // Optionally throw an error for unsupported stream names  
            console.error(`Unsupported stream name: ${name}`);
    }
}

// Display data  
function display_data(requestContext, data, metadata, transient) {
    // Simplifying object structure with shorthand property names  
    Module.interpreter.display_data(requestContext, data, metadata, transient);

    if (!globalExecResult.collecting) return;
    globalExecResult.displays.push({ data, metadata, transient });
}

// Update display data (consider merging with display_data if behavior is identical)  
function update_display_data(requestContext, data, metadata, transient) {
    Module.interpreter.update_display_data(requestContext, data, metadata, transient);

    if (!globalExecResult.collecting) return;
    // Here we can add a logic to replace/update existing display data instead of pushing new  
    globalExecResult.displays.push({ data, metadata, transient });
}

// Publish execution result (removed unused parameters for clarity)  
function publish_execution_result(data, metadata) {
    console.debug(`publish_execution_result(${data}, ${metadata})`);

    if (!globalExecResult.collecting) return;
    globalExecResult.result = data; // Metadata is not used here but could be stored if needed  
}

// Publish execution error (removed unused parameters for clarity)  
function publish_execution_error(ename, evalue, traceback) {
    console.debug(`publish_execution_error(${ename}, ${evalue}, ${traceback})`);

    if (!globalExecResult.collecting) return;

    const errorTraceback = traceback.length > 0 ? traceback : `${ename}: ${evalue}`;
    globalExecResult.error = errorTraceback;
}

// Data class for ExecutionArtifact
class ExecutionArtifact {
    constructor({
        name = "",
        type = "file",
        mime_type = "",
        original_name = "",
        file_name = "",
        file_content = "",
        file_content_encoding = "str",
        preview = ""
    } = {}) {
        this.name = name;
        this.type = type;
        this.mime_type = mime_type;
        this.original_name = original_name;
        this.file_name = file_name;
        this.file_content = file_content;
        this.file_content_encoding = file_content_encoding;
        this.preview = preview;
    }

    static fromDict(d) {
        return new ExecutionArtifact({
            name: d.name,
            type: d.type,
            mime_type: d.mime_type,
            original_name: d.original_name,
            file_name: d.file_name,
            file_content: d.file_content,
            preview: d.preview
        });
    }

    toDict() {
        return { ...this };
    }
}

// // Data class for ExecutionResult
// class ExecutionResult {
//     constructor({
//         execution_id,
//         code,
//         is_success = false,
//         error = null,
//         output = "",
//         stdout = [],
//         stderr = [],
//         log = [],
//         artifact = []
//     }) {
//         this.execution_id = execution_id;
//         this.code = code;
//         this.is_success = is_success;
//         this.error = error;
//         this.output = output;
//         this.stdout = stdout;
//         this.stderr = stderr;
//         this.log = log;
//         this.artifact = artifact;
//     }
// }

// Parsing function for execution results
function _parse_exec_result(execResult, extraResult = null) {
    const result = {
        execution_id: execResult.exec_id,
        code: execResult.code,
        is_success: execResult.error === "",
        error: execResult.error,
        stdout: execResult.stdout,
        stderr: execResult.stderr
    };

    for (const mime_type of Object.keys(execResult.result)) {
        if (mime_type.startsWith("text/")) {
            const text_result = execResult.result[mime_type];
            try {
                result.output = JSON.parse(text_result);
            } catch (err) {
                result.output = text_result;
            }
        }
    }

    let displayArtifactCount = 0;
    for (const display of execResult.displays) {
        displayArtifactCount += 1;
        const artifact = new ExecutionArtifact({
            name: `${execResult.exec_id}-display-${displayArtifactCount}`
        });

        let hasSvg = false;
        let hasPic = false;
        for (const mime_type of Object.keys(display.data)) {
            if (mime_type.startsWith("image/")) {
                if (mime_type === "image/svg+xml") {
                    if (hasPic && hasSvg) continue;
                    hasSvg = true;
                    hasPic = true;
                    artifact.type = "svg";
                    artifact.file_content_encoding = "str";
                } else {
                    if (hasPic) continue;
                    hasPic = true;
                    artifact.type = "image";
                    artifact.file_content_encoding = "base64";
                }
                artifact.mime_type = mime_type;
                artifact.file_content = display.data[mime_type];
            }
            if (mime_type.startsWith("text/")) {
                artifact.preview = display.data[mime_type];
            }
        }

        if (hasPic) {
            result.artifact.push(artifact);
        }
    }

    if (extraResult && typeof extraResult === 'object') {
        for (const [key, value] of Object.entries(extraResult)) {
            if (key === "log") {
                result.log = value;
            } else if (key === "artifact") {
                for (const artifactDict of value) {
                    const artifactItem = new ExecutionArtifact({
                        name: artifactDict.name,
                        type: artifactDict.type,
                        original_name: artifactDict.original_name,
                        file_name: artifactDict.file,
                        preview: artifactDict.preview
                    });
                    result.artifact.push(artifactItem);
                }
            }
        }
    }

    return result;
}

// Function to format code output
function format_code_output(result, indent = 0, withCode = true, codeMask = null, useLocalUri = false, markdown_language = 'JavaScript') {
    const lines = [];

    // code execution result
    if (withCode) {
        const displayCode = codeMask ? result.code.replace(new RegExp(codeMask, 'g'), "") : result.code;
        lines.push(
            `The following ${markdown_language} code has been executed:\n\`\`\`${markdown_language}\n${displayCode}\n\`\`\`\n\n`
        );
    }

    lines.push(
        `The execution of the generated ${markdown_language} code above has ${result.is_success ? "succeeded." : "failed."}\n`
    );

    //console.debug('before output');
    // code output
    if (result.output && (result.output !== "")) {
        //console.debug('in output');
        const output = result.output;

        if (Array.isArray(output) && output.length > 0) {
            lines.push(`The values of variables of the above ${markdown_language} code after execution are:\n`);
            output.forEach(o => lines.push(`${String(o)}`));
            lines.push("");
        } else {
            lines.push(`The result of above ${markdown_language} code after execution is:\n${String(output)}`);
        }
    } else if (result.is_success) {
        //console.debug('result.is_success');
        if (result.stdout.length > 0) {
            lines.push("The stdout is:");
            lines.push(result.stdout.join("\n"));
        } else {
            lines.push("The execution is successful but no output is generated.");
        }
    }

    // console output when execution failed
    if (!result.is_success) {
        //console.debug("!result.is_success");

        lines.push("During execution, the following messages were logged:");
        if ((result.log) && (result.log.length > 0)) {
            //console.debug("((result.log) && (result.log.length > 0))");
            //console.debug(`type of result.log:${typeof result.log}`);
            result.log.forEach((ln, idx) => lines.push(`- [(l${idx + 1})]${ln[0]}: ${ln[2]}`));
        }

        if (result.error) {
            //console.debug("result.error");
            //console.debug(`type of result.error:${typeof result.error}`);
            lines.push(result.error);
        }
        if (result.stdout.length > 0) {
            //console.debug("(result.stdout.length > 0)");
            //console.debug(`type of result.stdout:${typeof result.stdout}`);

            lines.push(result.stdout.join("\n"));
        }
        if (result.stderr.length > 0) {
            //console.debug("(result.stderr.length > 0)");
            //console.debug(`type of result.stderr:${typeof result.stderr}`);

            lines.push(result.stderr.join("\n"));
        }
        lines.push("");
    }

    //console.debug("result.artifact.length");
    // artifacts
    if (result.artifact) {
        if (result.artifact.length > 0) {
            lines.push("The following artifacts were generated:");
            result.artifact.forEach(a => {
                lines.push(
                    `- type: ${a.type} ; uri: ${getArtifactUri(result.execution_id, a.file_name, useLocalUri)} ; description: ${a.preview}`
                );
            });
            lines.push("");
        }
    }

    return lines.map(ln => " ".repeat(indent) + ln).join("\n");
}

// Mocked function getArtifactUri for demonstration purposes
function getArtifactUri(executionId, file, useLocalUri) {
    return `artifact-uri/${executionId}/${file}`;
}

// let exec_result;

function getJSExecutionResult4AI() {

    const result = _parse_exec_result(globalExecResult, null);

    // ijs.display.json(result);
    console.debug(`result:${JSON.stringify(result)}`);
    const markdown_language = "JavaScript";
    const results4AI = format_code_output(result, 0, true, "", "", markdown_language);
    //console.debug(`results4AI:${results4AI}`);

    return results4AI;
}

// All the above functions will be ignored by anytext2js!!!!!!!!!
//

//TODO: to disable these 3, which is for debugging only
globalThis.getJSExecutionResult4AI = getJSExecutionResult4AI;
globalThis._parse_exec_result = _parse_exec_result;
globalThis.format_code_output = format_code_output;


// To disable code interpreter temporarily

async function jsgo(originalPrompt) {
    let tries = 0;
    let newPrompt = originalPrompt;
    let has_error = true;
    //console.debug(newPrompt);
    while ((tries < 4) && ((has_error))) //TODO: so far we only deal with potential error, but not failed tests!!! 
    {
        tries++;
        display_markdown(`---`);
        display_markdown(`**The ${tries} try**`);
        display_markdown(`---`);

        const markdownContent = await jsCoder(newPrompt);

        // 使用正则表达式匹配 JavaScript 代码块
        const regex = /```javascript([\s\S]*?)```/;

        // 提取 JavaScript 代码块
        const match = markdownContent.match(regex);

        // 获取提取的 JavaScript 代码
        const jsCode = match ? match[1].trim() : markdownContent;
        console.debug(`jsCode:${jsCode}`);

        try {
            globalThis.globalExecResult = {
                collecting: true,
                stdout: [],
                stderr: [],
                displays: [],
                result: {},
                error: "",
                code: jsCode
            };

            // console.debug(`---pre ---`);
            // const { result_json, result4AI } = await call_javascript_code(jsCode); //TODO: we have to deal with potential error and failed tests here!!!
            const result_json = await call_javascript_code(jsCode); //TODO: we have to deal with potential error and failed tests here!!!
            console.debug(`---post ---`);

            console.debug(`result_json:${JSON.stringify(result_json)}`);
            //ijs.display.best_guess(result_json);
            has_error = result_json["has_error"];

            if (has_error) {
                const error_type = result_json["error_type"];
                const error_message = result_json["error_message"];
                const error_stack = result_json["error_stack"];

                //TODO: do we need to notify kernel?
                // kernel_res["status"] = "error";
                // kernel_res["ename"] = error_type;
                // kernel_res["evalue"] = error_message;
                // kernel_res["traceback"] = {error_stack};
                // if (!config.silent)
                // {
                //     publish_execution_error(request_context, error_type, error_message, {error_stack});
                // }
                // cb(kernel_res);

                newPrompt = `- The original requirement is ${originalPrompt}.
                    - Your generated code is --- \n${jsCode}.\n---.
                    - The error type is ${error_type}.
                    - The error message is ${error_message}.
                    - The error stack is ${error_stack}.
                    ---
                    Please improve your code and output the improved code only.
                    `;
                //return;
            }

            try {
                // TODO: A bug in this section.
                //const result4AI = Module.interpreter.getJSExecutionResult4AI();
                const result4AI = getJSExecutionResult4AI();

                //console.debug(`type of result4AI in JS:${typeof result4AI}`);
                //console.debug(`result4AI in JS:${result4AI}`);

                if (result4AI instanceof Promise) {
                    //console.debug("Result4AI is a promise");

                    const result4AI_val = await result4AI;

                    //console.debug(`type of result4AI_val in JS:${typeof result4AI_val}`);

                    console.debug(`result4AI_val:${result4AI_val}`);
                } else {
                    const result4AI_val = result4AI;

                    console.debug(`type of result4AI_val in JS:${typeof result4AI_val}`);
                    console.debug(`result4AI_val:${result4AI_val}`);
                }
            }
            catch (error) {
                console.debug("An error occurred while processing getJSExecutionResult4AI");
                console.debug(error);
            }
        }
        catch (error) {
            //console.debug("An error occurred while processing the generated JavaScript code:");
            //console.debug(error);
            newPrompt = `- The original requirement is ${originalPrompt}.
                    - Your generated code is --- \n${jsCode}.\n---.
                    - The error is ${error}.
                    ---
                    Please improve your code and output the improved code only.
                    `;
            has_error = true;
        }
        finally {
            globalThis.globalExecResult = {
                collecting: false,
                stdout: [],
                stderr: [],
                displays: [],
                result: {},
                error: "",
                code: ""
            };
        }
    }
    display_markdown("---");
    if (!has_error) {
        display_markdown("Please use the final improved code. Please note correct statements in syntax and execution without errors do NOT mean it is useful.");
    }
    else {
        display_markdown(`Sorry, after ${tries} tries, the task still failed.`);
    }
}

globalThis.jsgo = jsgo;

