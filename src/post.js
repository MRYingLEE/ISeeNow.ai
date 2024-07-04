
let magic_imports = {
    enabled: true,
    base_url: "https://cdn.jsdelivr.net/",
    enable_auto_npm: true
}


function add_to_global_this_code(key, identifier = key) {
    return `globalThis[\"${key}\"] = ${identifier};`
}

function replace_code(code, start, end, new_code) {
    return code.substring(0, start) + new_code + code.substring(end);
}

// add toplevel variables to global scope
function add_to_global_scope(ast) {
    let extra_code = [];
    for (const node of ast.body) {
        if (node.type == "FunctionDeclaration") {
            const name = node.id.name;
            extra_code.push(`globalThis[\"${name}\"] = ${name};`);
        }
        else if (node.type == "VariableDeclaration") {

            const declarations = node.declarations;

            // for all decl in the declarations
            for (const declaration of declarations) {

                //const declaration = declarations[0];
                const declaration_type = declaration.id.type;

                if (declaration_type == "ObjectPattern") {


                    // manual loop
                    for (const prop of declaration.id.properties) {
                        const key = prop.key.name;

                        // in cases like const { default: defaultExport } = await import(url);
                        if (key == "default") {
                            // get the value
                            if (!prop.value.type == "Identifier") {
                                throw new Error("default value is not an identifier");
                            }
                            const value = prop.value.name;
                            extra_code.push(add_to_global_this_code(prop.value.name));
                        }
                        // cases like const { a,b } = { a: 1, b: 2 , c: 3}
                        else {
                            // extra_code.push(`globalThis[\"${key}\"] = ${key};`);
                            extra_code.push(add_to_global_this_code(key));
                        }
                    }

                }
                else if (declaration_type == "ArrayPattern") {
                    // get all the keys
                    const keys = declaration.id.elements.map((element) => element.name);
                    for (const key of keys) {
                        extra_code.push(add_to_global_this_code(key));
                    }
                }
                else if (declaration_type == "Identifier") {
                    extra_code.push(add_to_global_this_code(declaration.id.name));
                }
                else {
                    throw new Error(`unknown VariableDeclaration type ${node.id.type}`);
                }
            }
        }
    }
    return extra_code.join('\n');

}


function handle_last_statement(
    code_user,
    ast
) {

    // get the last node
    const last_node = ast.body[ast.body.length - 1];


    // if the last node is an expression statement
    // then we need to add a return statement
    // so that the expression gets returned
    if (last_node.type == "ExpressionStatement" && last_node.expression.type != "AssignmentExpression") {

        const last_node_expr_start = last_node.expression.start;
        const last_node_expr_end = last_node.expression.end;

        // "rest"
        const last_node_rest_end = last_node.end
        // search between last_node_expr_end and last_node_rest_end for a semicolon
        // if there is a semicolon then we dont need to add a return

        let semicolon_found = false;
        for (let i = last_node_expr_end; i < last_node_rest_end; i++) {
            if (code_user[i] == ";") {
                semicolon_found = true;
                break;
            }
        }

        if (!semicolon_found) {
            //  remove the last node from the code
            const modified_user_code = code_user.substring(0, last_node_expr_start) + code_user.substring(last_node_expr_end);
            const code_of_last_node = code_user.substring(last_node_expr_start, last_node_expr_end);


            const extra_return_code = `return [${code_of_last_node}];`;


            return {
                with_return: true,
                modified_user_code: modified_user_code,
                extra_return_code: extra_return_code
            }
        }
    }

    return {
        with_return: false,
        modified_user_code: code_user,
        extra_return_code: ""
    }


}

function transform_import_source(source) {
    const no_magic_starts = ['http://', 'https://', 'data:', 'file://', 'blob:'];
    const no_ems_ends = ['.js', '.mjs', '.cjs', '.wasm', "+esm"];

    if (magic_imports.enabled) {

        const base_url = magic_imports.base_url.endsWith("/") ? magic_imports.base_url : magic_imports.base_url + "/";


        const add_ems = !no_ems_ends.some((end) => source.endsWith(end));
        let ems_extra_end = add_ems ? source.endsWith("/") ? "+esm" : "/+esm" : "";
        // if the source starts with http or https we dont do anything
        if (no_magic_starts.some((start) => source.startsWith(start))) {
            return source;
        }
        else {
            if (["npm/", "gh/"].some((start) => source.startsWith(start)) || !magic_imports.enable_auto_npm) {
                return `${base_url}${source}${ems_extra_end}`;
            }
            else {
                return `${base_url}npm/${source}${ems_extra_end}`;
            }
        }
    }
    return source;
}

function rewrite_import_statements(code, ast) {
    let modified_user_code = code;
    let code_add_to_global_scope = "";
    // handle import statements (in reverse order)
    // so that the line numbers stay correct
    for (let i = ast.body.length - 1; i >= 0; i--) {
        const node = ast.body[i];
        if (node.type == "ImportDeclaration") {

            const import_source = transform_import_source(node.source.value);

            if (node.specifiers.length == 0) {
                if (node.source.type != "Literal") {
                    throw Error("import source is not a literal");
                }
                modified_user_code = replace_code(modified_user_code,
                    node.start, node.end, `await import("${import_source}");\n`);
            }
            else {

                let has_default_import = false;
                let default_import_name = "";

                let has_namespace_import = false;
                let namespace_import_name = "";

                let imported_names = [];
                let local_names = [];

                // get imported and local names
                for (const specifier of node.specifiers) {
                    if (specifier.type == "ImportSpecifier") {
                        if (specifier.imported.name == "default") {
                            has_default_import = true;
                            default_import_name = specifier.local.name;
                        }
                        else {
                            imported_names.push(specifier.imported.name);
                            local_names.push(specifier.local.name);
                        }
                    }
                    else if (specifier.type == "ImportDefaultSpecifier") {
                        has_default_import = true;
                        default_import_name = specifier.local.name;
                    }
                    else if (specifier.type == "ImportNamespaceSpecifier") {
                        has_namespace_import = true;
                        namespace_import_name = specifier.local.name;

                    }
                    else {
                        throw Error(`unknown specifier type ${specifier.type}`);
                    }
                }

                let new_code_of_node = "";
                if (has_default_import) {
                    new_code_of_node += `const { default: ${default_import_name} } = await import("${import_source}");\n`;
                    code_add_to_global_scope += add_to_global_this_code(default_import_name);
                }

                if (has_namespace_import) {
                    new_code_of_node += `const ${namespace_import_name} = await import("${import_source}");\n`;
                    code_add_to_global_scope += add_to_global_this_code(namespace_import_name);
                }


                if (imported_names.length > 0) {
                    new_code_of_node += `const { `;
                    for (let i = 0; i < imported_names.length; i++) {
                        new_code_of_node += imported_names[i];
                        code_add_to_global_scope += add_to_global_this_code(local_names[i], imported_names[i]);
                        if (i < imported_names.length - 1) {
                            new_code_of_node += ", ";
                        }
                    }
                    new_code_of_node += `} = await import("${import_source}");\n`;
                }

                modified_user_code = replace_code(modified_user_code, node.start, node.end, new_code_of_node);

            }


        }
    }
    return {
        modified_user_code: modified_user_code,
        code_add_to_global_scope: code_add_to_global_scope
    };
}


function make_async_from_code(code) {

    if (code.length == 0) {
        return {
            async_function: async function () { },
            with_return: false
        };
    }


    const ast = globalThis["meriyah"].parseScript(code, {
        ranges: true,
        module: true,
    });


    // code to add top level variables to global scope
    let code_add_to_global_scope = add_to_global_scope(ast);

    // handle last statement / add return if needed
    let { with_return, modified_user_code, extra_return_code } = handle_last_statement(
        code,
        ast
    );


    // handle import statements
    const res = rewrite_import_statements(modified_user_code, ast);
    modified_user_code = res.modified_user_code;
    code_add_to_global_scope += res.code_add_to_global_scope;

    const combined_code = `
    ${modified_user_code}
    ${code_add_to_global_scope}
    ${extra_return_code}
    `;

    let async_function = Function(`const afunc = async function(){

        ${combined_code}

    };
    return afunc;
    `)();
    return {
        async_function: async_function,
        with_return: with_return
    };
}


function _configure() {





    const url = "https://cdn.jsdelivr.net/npm/meriyah@4.3.9/dist/meriyah.umd.min.js"
    importScripts(url);



    globalThis.ijs
    globalThis.pprint = function (...args) {
        // stringify all with 2 spaces
        // and join with space
        // and add newline at the end

        let msg = ""
        for (let i = 0; i < args.length; i++) {
            msg += `${JSON.stringify(args[i], null, 2)}`;
            if (i < args.length - 1) {
                msg += " ";
            }
        }
        Module.interpreter.publish_stream("stdout", `${msg}\n`);
    }
    // alias
    globalThis.pp = globalThis.pprint;

    console.log = function (...args) {
        let msg = ""
        for (let i = 0; i < args.length; i++) {
            msg += `${args[i]}`;
            if (i < args.length - 1) {
                msg += " ";
            }
        }
        Module.interpreter.publish_stream("stdout", `${msg}\n`);
    }
    console.error = function (...args) {
        let msg = ""
        for (let i = 0; i < args.length; i++) {
            msg += `${args[i]}`;
            if (i < args.length - 1) {
                msg += " ";
            }
        }
        Module.interpreter.publish_stream("stderr", `${msg}\n`);
    }

    // add ijs to global scope
    globalThis["ijs"] = Module["ijs"];

    Module.interpreter = Module._get_interpreter();

    _config_user();
}

Module.get_request_context = function () {
    return Module._xrequest_context;
}

Module.get_interpreter = function () {
    return Module.interpreter;
}


async function _call_user_code(execution_counter, config, reply_callback, code) {


    try {

        code = anytext2js(code);


        const ret = make_async_from_code(code);
        const async_function = ret.async_function;

        let result_promise = async_function();

        let data = {};

        if (ret.with_return) {
            let result_holder = await result_promise;
            let result = result_holder[0];
            data = Module["ijs"]["get_mime_bundle"](result);
            if (!config.silent) {
                Module.get_interpreter().publish_execution_result(execution_counter, data, {});
            }
        }
        else {
            await result_promise;
        }
        reply_callback.reply_success();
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
            Module.get_interpreter().publish_execution_error("C++ Exception", `${msg}`, "");
            reply_callback.reply_error("C++ Exception", `${msg}`, "");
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
            Module.get_interpreter().publish_execution_error(`${err.name || "UnkwownError"}`, `${err.message || ""}`, `${err_stack_str}`);
            reply_callback.reply_error(`${err.name || "UnkwownError"}`, `${err.message || ""}`, `${err_stack_str}`);
        }
    }
    finally {
        config.delete();
        reply_callback.delete();
    }

}


function complete_line(code_line) {

    // remove unwanted left part:
    // ie if code is " if(postM)" then remove " if("
    // ie if code is " postM" then remove " "
    const stop_chars = " {}()=+-*/%&|^~<>,:;!?@#";
    let code_begin = 0;
    for (let i = code_line.length - 1; i >= 0; i--) {
        if (stop_chars.includes(code_line[i])) {
            code_begin = i + 1;
            break;
        }
    }
    let pseudo_expression = code_line.substring(code_begin);
    // pseudo_expression is "fubar.b" "fubar", "fubar." or "fubar['aaa']"

    // find part right of dot / bracket
    // start searching from the right
    const exp_stop_chars = ".]";

    let split_pos = pseudo_expression.length;
    let found = false;
    for (let i = split_pos - 1; i >= 0; i--) {
        if (exp_stop_chars.includes(pseudo_expression[i])) {
            split_pos = i;
            found = true;
            break;
        }
    }
    // left part is the root object
    // right part is the expression to complete
    let root_object_str = "";
    let to_match = pseudo_expression;
    let curser_start = code_begin;
    if (found) {
        root_object_str = pseudo_expression.substring(0, split_pos);
        to_match = pseudo_expression.substring(split_pos + 1);
        curser_start += split_pos + 1;
    }

    // find root object
    let root_object = globalThis;
    if (root_object_str != "") {
        try {
            root_object = eval(root_object_str);
        }
        catch (err) {
            return {
                matches: [],
                cursor_start: curser_start,
                status: "error"
            };
        }
    }


    let matches = [];
    // loop over all variables in  global scope
    for (let key in root_object) {
        // check if variable name starts with code
        if (key.startsWith(to_match)) {
            matches.push(key);
        }
    }
    return {
        matches: matches,
        cursor_start: curser_start
    };
}

function _complete_request(code, curser_pos) {



    // split code into lines
    let lines = code.split("\n");

    // find line the cursor is on
    let line_index = 0;
    let curser_pos_in_line = 0;
    let line_begin = 0;

    // loop over lines
    for (let i = 0; i < lines.length; i++) {
        if (curser_pos >= line_begin && curser_pos <= line_begin + lines[i].length) {
            line_index = i;
            curser_pos_in_line = curser_pos - line_begin;
            break;
        }
        line_begin += lines[i].length + 1; // +1 for the \n
    }
    let code_line = lines[line_index];

    // only match if cursor is at the end of the code line
    if (curser_pos_in_line != code_line.length) {
        return {
            matches: [],
            cursor_start: curser_pos,
            cursor_end: curser_pos,
        };
    }

    let line_res = complete_line(code_line);
    let matches = line_res.matches;
    let in_line_cursor_start = line_res.cursor_start;

    return {
        matches: matches,
        cursor_start: line_begin + in_line_cursor_start,
        cursor_end: curser_pos,
        status: line_res.status || "ok"
    };

}

let ijs = {
    magic_imports: magic_imports,
    display: {
        display: function (data, metadata = {}, transient = {}) {
            Module.get_interpreter().display_data(data, metadata, transient);
        },
        update_display_data: function (data, metadata = {}, transient = {}) {
            Module.get_interpreter().update_display_data(data, metadata, transient);
        },
        mime_type: function (mime_type, data) {
            this.display({ mime_type: data });
        },
        html: function (html) {
            this.display({ "text/html": html });
        },
        text: function (text) {
            try {
                this.display({ "text/plain": `${text}` });
            }
            catch (err) {
                Module["_publish_stderr_stream"](`display error: ${err}\n`);
            }
        },
        json: function (json) {
            this.display({ "application/json": json });
        },
        svg: function (svg) {
            this.display({ "image/svg+xml": svg });
        },
        latex: function (latex) {
            this.display({ "text/latex": latex });
        },

        best_guess: function (data) {
            try {
                if (data instanceof String) {
                    this.text(data);
                }
                else if (data instanceof Number) {
                    this.text(data);
                }
                else if (data instanceof Boolean) {
                    this.text(data);
                }
                else if (data instanceof Array) {
                    try {
                        this.json(data);
                    }
                    catch (err) {
                        this.text(data);
                    }
                }
                else if (data instanceof Object) {

                    let fixed_data = { ...data };


                    // if object has "data" field try to display it via the "display" method
                    if (fixed_data.hasOwnProperty("data")) {

                        try {
                            this.display(fixed_data,
                                fixed_data.hasOwnProperty("metadata") ? fixed_data.metadata : {},
                                fixed_data.hasOwnProperty("transient") ? fixed_data.transient : {}
                            );
                            return;
                        }
                        catch (err) {
                            // just fall through
                        }
                    }

                    try {
                        this.json(fixed_data);
                    }
                    catch (err) {
                        this.text(fixed_data);
                    }
                }
                else {
                    try {
                        this.text(data);
                    }
                    catch (err) {
                        this.text(data);
                    }
                }
            }
            catch (err) {
                Module.interpreter.publish_stream("stderr", `display error: ${err}\n`);
            }
        }


    },
    get_mime_bundle: function (to_display) {
        if (to_display instanceof String) {
            return { "text/plain": `${to_display}` };
        }
        else if (to_display instanceof Number) {
            return { "text/plain": `${to_display}` };
        }
        else if (to_display instanceof Boolean) {
            return { "text/plain": `${to_display}` };
        }
        else if (to_display instanceof Array) {
            return { "application/json": to_display };
        }
        else if (to_display instanceof Object) {
            return { "application/json": to_display };
        }
        else {
            return { "text/plain": to_display };
        }
    }
}

async function async_init(kernel_root_url, pkg_root_url, verbose) {
    Module._com_manager = new Module.CommManager();
}



Module.async_init = async_init;

Module._configure = _configure;
Module._call_user_code = _call_user_code;
Module._complete_request = _complete_request;

Module.FS = FS;
Module.ijs = ijs;


function get_comm_manager() {
    return Module._com_manager;
}
Module.get_comm_manager = get_comm_manager;

//======================================= Global Settings =============================

//import { AIEngine } from './AIEngine';
globalThis.AIEngine = {
    debugMode: false,
    openai_api_base_decorated: 'https://vercel-ai-chat-openai-gamma-sooty.vercel.app/v2',
    openai_api_base: 'https://delta.helloway.workers.dev/v1',
    model: 'gpt-4o',
    openai_api_key: 'You need a valid access key', // fake for testing
    Tavily_api_key: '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',// fake for testing

    roles: {},
    actions: {},
    // The following are for internal usage.
    hiddenFuncs: {},
    roleFunctions: {},
    actionFunctions: {},
    allNamesDict:{},
    user: "I am Max, 12 years old. I stay in Hong Kong. My mother tongue is Cantonese. My mother language is Traditional Chinese. My English level is about B1 on the CEFR scale."
}

//======================================= anytext2js =============================
/**
 * @typedef {Object} FuncInfo
 * @property {boolean} isAsync - Indicates if the function is asynchronous.
 * @property {number} paramsCount - The number of parameters the function accepts.
 */

/**
 * @param {Object.<string, any>} dict - The input dictionary with keys representing function names or identifiers.
 * @returns {Object.<string, FuncInfo>} - A new dictionary where each key is associated with an object containing isAsync and paramsCount properties.
 */
const createRoleOrActionDict = (dict) => {
    return Object.keys(dict).reduce((acc, key) => {
        acc[key] = { isAsync: true, paramsCount: -1 };
        return acc;
    }, {});
};

/**
 * @param {string} funcName - The name of the function to look up.
 * @param {Object.<string, FuncInfo>} funcDict - Dictionary containing function information.
 * @param {Object.<string, FuncInfo>} rolesDict - Dictionary containing roles information.
 * @param {Object.<string, FuncInfo>} actionsDict - Dictionary containing actions information.
 * @returns {FuncInfo | undefined} - An object containing information about the function, or undefined if not found.
 */
const getFunctionInfo = (funcName, funcDict, rolesDict, actionsDict) => {
    return funcDict[funcName] || rolesDict[funcName] || actionsDict[funcName];
};

/**
 * Retrieves the number of parameters for a given function.
 * @param {Function} func - The function to analyze.
 * @returns {number} - The count of parameters that the function accepts.
 */
function getParamsCount(func) {
    // Convert function to string
    let str = func.toString();

    // Remove comments of the form /* ... */
    // and those of the form //
    str = str.replace(/\/\*[\s\S]*?\*\//g, '').replace(/\/\/(.)*/g, '');
    console.debug(`str1:${str}`);

    // Trim spaces and remove function body if present
    str = str.replace(/=>\s*{[\s\S]*}/, '').replace(/{[\s\S]*}/, '') + ")";
    console.debug(`str2:${str}`);

    // Extract the argument string
    let args = str.slice(str.indexOf('(') + 1, str.indexOf(')'));
    console.debug(`args:${args}`);

    // Use a regex to match arguments, ignoring spaces and handling spread and defaults properly
    let params = args.split(',').map(param => param.trim());
    console.debug(`params:${JSON.stringify(params)}`);
    // Count parameters that do not have default values and don't include '...'
    let paramsCount = params.filter(param => {
        // Remove inline comments inside parameters
        param = param.replace(/\/\*[\s\S]*?\*\//g, '');

        return param.length > 0 && !/=[\s\S]*$/.test(param) && !param.includes('...');
    }).length;

    return paramsCount;
}

/**
 * @param {Object.<string, boolean>} hidenFunctions - Dictionary specifying hidden functions to omit.
 * @returns {Object.<string, FuncInfo>} - A dictionary containing information about detected global functions.
 */
const getFunctionsDict = (hidenFunctions) => {
    const funcDict = {};

    for (const key in globalThis) {
        if (hidenFunctions[key]) continue;

        try {
            const func = globalThis[key];
            if (!func) continue;

            // Check if the global property is a function
            if (typeof func === 'function') {
                if (!func.constructor) {
                    console.log(`func ${key} has no constructor!`);
                    continue;
                }
                const isAsync = func.constructor.name === "AsyncFunction";
                const paramsCount = getParamsCount(func); // Use the function's length property to get parameter count

                if (paramsCount < 3) {
                    funcDict[key] = { isAsync: isAsync, paramsCount: paramsCount };
                }
            }
        } catch (err) {
            // Handle potential errors (Accommodate specific scenarios where property access may fail)
            console.error(`Error processing global property ${key}:`, err);
        }
    }

    return funcDict;
};

/**
 * Gathers needed function names from different sources.
 * @returns {Object.<string, FuncInfo>} - A consolidated dictionary of function information.
 */
function getNeededFunctions(){
        //TODO: to move the logic after the execution of code!!!
    let funcDict = getFunctionsDict(AIEngine.hiddenFuncs);
    let rolesDict = createRoleOrActionDict(AIEngine.roles);
    let actionsDict = createRoleOrActionDict(AIEngine.actions);
    let allNamesDict ={ ...funcDict, ...rolesDict, ...actionsDict };
    return allNamesDict;
}

//--------- Convert any text 2 js

//1. Split by syntax

/**
 * Splits a chat message into text components and special symbols or quoted strings.
 * 
 * @param {string} message - The chat message to be split.
 * @returns {Array<string>} An array of message components.
 */
function splitChatMessage(message) {
    const pattern = /(@[\p{L}\p{N}\-_.]*[\p{L}\p{N}])|(#[\p{L}\p{N}\-_.]*[\p{L}\p{N}])|(\/[\p{L}\p{N}\-_.]*[\p{L}\p{N}])|(["'`])(?:(?=(\\?))\2.)*?\4/gu;
    let components = [];
    let lastEnd = 0;

    message.matchAll(pattern).forEach(match => {
        const matchStart = match.index;
        const matchEnd = match.index + match[0].length;

        // Text before special symbol or quote
        if (matchStart > lastEnd) {
            components.push(message.slice(lastEnd, matchStart));
        }

        // Special symbol or quote
        components.push(match[0]);

        lastEnd = matchEnd;
    });

    // Remaining text after last special symbol or quote
    if (lastEnd < message.length) {
        components.push(message.slice(lastEnd));
    }

    return components;
}

//   // Test cases, covering different languages and scenarios including quoted strings
//   const testMessages = [
//       "Hello @user123, let's discuss #development and use the /start_command to begin!",
//       "Hey! Here's an update @john_doe: check out #news. Use `/don't_parse_me` please.",
//       "Nested quotes in text: 'Check this out `@notAUser because` it's tricky' indeed.",
//       "“你好 @王五, 这里是#最好的地方, and we use `/test_command`.”",
//       "@진호_92 #건강하게 /시작해요",
//       "@alice said, 'This should not @names_parsed nor #this.' But outside should @work.",
//       "`@no_command_here please` but #outside_here_is_fine.",
//       "Hello @user with dot.com email styled user, and #tags.like.this one.",
//       "Edge 'inner `quotes @not_this_one either` remain' parsed.",
//       "Simple text and a URL: https://www.example.com/@butNotAUserHere then #noTag.",
//       "He said, \"@not_a_user inside quotes, but @user_outside here.\"",
//       "Russian text inside 'quotes `do /not parse` this' or this #notATag.",
//       "Japanese characters don't get parsed 'inside \"quotes like @これはないね or /これもない' right.",
//       "#outside_of_quotes works but not 'inside #quotes at all'",
//       "/command_outside but `not /command_inside` just so you know.",
//       "/outside_command and also@outside_user but 'nothing in here @orHere'.",
//       "Normal text followed by a command /start and a hashtag #yes.",
//       "Only a normal text with various signs & symbols, no entities.",
//       "A complicated, nested scenario: 'She said, \"Do not parse `/notThisCommand`, said @she.\"'",
//       "@user.name_with.dot and specials #tag-name_good",
//       "Hello @user123, let's discuss #development and use the /start_command to begin!",
//       "Hey! Here's an update for you @john_doe: check out #news.",
//       "Use the /help command to get assistance.",
//       "A normal message without any special entities.",
//       "こんにちは @東京_123, #美しい日ですね /命令を開始しましょう",
//       "你好 @王五, 这里是#最好的地方 /开始命令",
//       "@진호_92 #건강하게 #잘지내세요 /시작해요",
//       "Обновления для @ivan_ivanov, #обновления /update_command",
//       "@alice How are you today? #goodDay",
//       "It was great seeing you @bob123! #MeetUp #Friends",
//       "Please stop by the office @carol_92 and /register for the event.",
//       "@david, please update the document. Here is the command: /update_docs",
//       "Happy Friday! @eva_123 #TGIF",
//       "#NoUser Just a solo hashtag followed by normal text.",
//       "/NoTagJustCommand followed by more text and another user @frank.",
//       "Lot's of text followed by a user @greg and more text #hashTag /command and some text after.",
//       "Edge cases like @george or #2021 or /startCommand are tricky.",
//       "@السلام عليكم #مرحبا /بدء",
//       "Привет @сергей89 как дела? #погода /начать",
//       "Слушай @анна_мария #праздник /помощь",
//       " @李四港聞 @张三 日報及網上(祇適用廣告查詢)： 3181 3000（星島日報）/ 3181 3666（頭條日報）"
//   ];

//   testMessages.forEach(message => {
//       console.log(`Message: "${message}"`);
//       const parsed=splitChatMessage(message);
//       // console.log(`Parsed Parts: `, parseChatMessage(message));

//       for (let p in parsed){
//           console.log(`${p}:${parsed[p]}`);
//       }
//       console.log('-----------------------------------');
//   });


// 2. Ignore the valid but not available functions

/**
 * Converts a message into phrases separating user mentions if they match any from the provided list.
 * 
 * @param {string} message - The message to be split into phrases.
 * @param {Array<string>} names - The list of user mentions to check against.
 * @returns {Array<string>} An array of message phrases.
 */
function text2Phrases(message, names) {
    // ijs.display.json(names); 
    const splits = splitChatMessage(message);
    console.debug(`splits:${splits}`);
    let selected = [];
    let current = "";

    splits.forEach(split => {
        if (split.length > 0) {
            if ((split[0] === '@') && (names[split.slice(1)])) {
                if (current.length > 0) selected.push(current);
                selected.push(split);
                current = "";
            } else {
                current += split;
            }
        }
    });

    if (current.length > 0) selected.push(current);

    return selected;
}

// console.log(selectedSplit(" @李四港聞 @张三 日報及網上(祇適用廣告查詢)： 3181 3000（星島日報）/ 3181 3666（頭條日報）",["@张三"]));

// console.log(selectedSplit("@jsgo a function to validate email text", ["@js"]));

// console.log(selectedSplit("@jsgo a function to validate email text", ["@jsgo"]));

// 3. convert phrases to [{user, preText, postText}]

/**
 * @typedef {Object} FuncInfo
 * @property {boolean} isAsync - Indicates if the function is asynchronous.
 * @property {number} paramsCount - The number of parameters the function accepts.
 */
/**
 * @typedef {Object} UserPhrase
 * @property {string} User
 * @property {string} Pre_text
 * @property {string} Post_text
 */
/**
 * Converts phrases into structured data based on recognized user mentions.
 * 
 * @param {Array<string>} phrases - The array of phrases to be processed.
 * @param {Array<FuncInfo>} funcDict - The dictionary of valid functions to check against.
 * @returns {Array<UserPhrase>} An array of objects containing user, pre-text, and post-text.
 */
function phrasesByUser(phrases, funcDict) {
    const validUsers = Object.keys(funcDict);
    // Convert validUsers array to a Set prefixed with '@'
    const userSet = new Set(validUsers.map(user => '@' + user));

    // Initialize pre-text and post-text arrays
    const preTextList = Array(phrases.length).fill('');
    const postTextList = Array(phrases.length).fill('');

    // Prepare preTextList
    phrases.forEach((phrase, index) => {
        if (userSet.has(phrase)) {
            // If current phrase is a user, carry forward the previous pre-text value
            preTextList[index] = index > 0 ? preTextList[index - 1] : '';
        } else {
            // Otherwise, append current phrase to the previous pre-text value
            preTextList[index] = (index > 0 ? preTextList[index - 1] + " " : '') + phrase.trim();
        }
    });

    // Prepare postTextList in reverse order
    for (let i = phrases.length - 1; i >= 0; i--) {
        if (i === phrases.length - 1) {
            postTextList[i] = "";
        } else {
            const nxt = userSet.has(phrases[i + 1]) ? "" : phrases[i + 1].trim();

            // If current phrase is a user, carry forward the next post-text value
            postTextList[i] = nxt + " " + postTextList[i + 1];
        }
    }

    // Construct the structured data list
    const result = phrases.reduce((acc, phrase, index) => {
        if (userSet.has(phrase)) {
            acc.push({
                User: phrase,
                Pre_text: preTextList[index],
                Post_text: postTextList[index]
            });
        }
        return acc;
    }, []);

    // // Debug output (optional)
    // console.debug("Pre_text:", JSON.stringify(preTextList));
    // console.debug("Post_text:", JSON.stringify(postTextList));
    // console.debug("result:", JSON.stringify(result));

    return result;
}

// function runTests() {
//     // Common validUsers
//     const validUsers = ['user', 'User.Name', 'Data1', 'then', 'boss', 'Super_User17', 'vitalic.89', 'ユーザー', '用户', 'carl_0', 'alice', 'bob.eve', 'Charlie_Liu', 'علی', 'Иван', 'έλενα', '山田太郎', 'Anna-Marie', 'Ólafur', 'Brontë'];

//     const testCases = [
//         { input: "Hello @User.Name nice to meet you.", expected: ["Hello ", "@User.Name", " nice to meet you."] },
//         { input: "Please inform @then and @boss about the meeting.", expected: ["Please inform ", "@then", " and ", "@boss", " about the meeting."] },
//         { input: "@Super_User17 finished the task!", expected: ["@Super_User17", " finished the task!"] },
//         { input: "Is @vitalic.89 confirmed for the event?", expected: ["Is ", "@vitalic.89", " confirmed for the event?"] },
//         { input: "さようなら、@ユーザー!", expected: ["さようなら、", "@ユーザー", "!"] },
//         { input: "@用户, can you check this issue?", expected: ["@用户", ", can you check this issue?"] },
//         { input: "Call @carl_0 about the budget issue.", expected: ["Call ", "@carl_0", " about the budget issue."] },
//         { input: "I trust @alice will handle @bob.eve's reports.", expected: ["I trust ", "@alice", " will handle ", "@bob.eve", "'s reports."] },
//         { input: "What was @Charlie_Liu saying in the chat?", expected: ["What was ", "@Charlie_Liu", " saying in the chat?"] },
//         { input: "Did @علی submit the files yesterday?", expected: ["Did ", "@علی", " submit the files yesterday?"] },
//         { input: "Please, @Иван, finish the translation.", expected: ["Please, ", "@Иван", ", finish the translation."] },
//         { input: "Call @έλενα about the new proposal.", expected: ["Call ", "@έλενα", " about the new proposal."] },
//         { input: "@山田太郎, 状況はどうですか?", expected: ["@山田太郎", ", 状況はどうですか?"] },
//         { input: "@Anna-Marie's schedule is packed tomorrow.", expected: ["@Anna-Marie", "'s schedule is packed tomorrow."] },
//         { input: "Has anybody seen @Ólafur today?", expected: ["Has anybody seen ", "@Ólafur", " today?"] },
//         { input: "@Brontë has the results of the experiment.", expected: ["@Brontë", " has the results of the experiment."] },
//         { input: "The update, mentioned by @boss, was crucial.", expected: ["The update, mentioned by ", "@boss", ", was crucial."] },
//         { input: "@Super_User17 and @then will join later.", expected: ["@Super_User17", " and ", "@then", " will join later."] },
//         { input: "'@user' is not the same as @user in terms of mentions.", expected: ["'@user' is not the same as ", "@user", " in terms of mentions."] },
//         { input: "The developers, @alice, @bob.eve, and @Charlie_Liu, are on the project.", expected: ["The developers, ", "@alice", ", ", "@bob.eve", ", and ", "@Charlie_Liu", ", are on the project."] },
//         { input: "@alice", expected: ["@alice"] },
//     ];

//     testCases.forEach((testCase, index) => {
//         const { input, expected } = testCase;
//         const result = text2Phrases(input, validUsers);
//         console.debug(`Test Case ${index + 1}: ${JSON.stringify(input)}`);
//         console.debug(`Expected: ${JSON.stringify(expected)}`);
//         console.debug(`Received: ${JSON.stringify(result)}`);
//         console.debug(`Result: ${JSON.stringify(result) === JSON.stringify(expected) ? 'PASS' : 'FAIL'}`);
//         console.debug('-----------------------------------------');
//     });

// // Test sample functions
// let fun1 = function (a) { };
// function fun2(a = 5 * 6 / 3, b) { };
// let fun3 = (a, b, c = "4", ...d) => { };
// function then(a, b) { }

// console.debug(`List of parameters of ${fun1.name || 'fun1'}:`, getParamsCount(fun1));
// console.debug(`List of parameters of ${fun2.name || 'fun2'}:`, getParamsCount(fun2));
// console.debug(`List of parameters of ${fun3.name || 'fun3'}:`, getParamsCount(fun3));
// console.debug(`List of parameters of ${then.name || 'then'}:`, getParamsCount(then));
// }


//4. To convert [{user, preText, postText}] to code

/**
 * Generates a code segment for a given function and phrase details.
 * 
 * @param {UserPhrase} phrase - The phrase details including pre and post-text.
 * @param {string} funcName - The name of the function to call.
 * @param {FuncInfo} funcInfo - The information about the function (e.g., async status, parameter count).
 * @returns {string} The generated code segment.
 */
const generateCodeSegment = (phrase, funcName, { isAsync, paramsCount }) => {
    const codePrefix = isAsync ? 'await ' : '';

    if (paramsCount === 0) {
        return `${codePrefix}${funcName}()`;
    }

    if (paramsCount >= 1) {
        let wholeText = `${phrase.Pre_text} ${phrase.Post_text}`.trim();
        let escapedMessage = escapeTextForJSON(wholeText);

        if (paramsCount === 1) {
            return `${codePrefix}${funcName}(JSON.parse(${escapedMessage}['a']));`;
        }

        if (paramsCount === 2) {
            let escapedPreMessage = escapeTextForJSON(phrase.Pre_text);
            let escapedPostMessage = escapeTextForJSON(phrase.Post_text);
            return `${codePrefix}${funcName}(JSON.parse(${escapedPreMessage}['a']), JSON.parse(${escapedPostMessage}['a']));`;
        }
    }

    if (paramsCount === -1) {
        let wholeText = `${phrase.Pre_text} ${phrase.Post_text}`.trim();
        let escapedMessage = escapeTextForJSON(wholeText);

        if (AIEngine.roles[funcName]) {
            return `${codePrefix}chat(JSON.parse(${escapedMessage}['a']), '${funcName}');`;
        }
        if (AIEngine.actions[funcName]) {
            return `${codePrefix}ask(JSON.parse(${escapedMessage}['a']), '${funcName}');`;
        }
    }

    console.error(`Unsupported paramsCount: ${paramsCount}`);
    return '';
};

/**
 * Escapes text for JSON encoding.
 * 
 * @param {string} text - The text to be escaped.
 * @returns {string} The escaped text in JSON format.
 */
const escapeTextForJSON = (text) => {
    return JSON.stringify({ a: JSON.stringify(text) });
};

/**
 * Generates JavaScript code based on text commands and available functions.
 * 
 * @param {string} code - The text input to be converted into code.
 * @returns {string} The generated JavaScript code.
 */
const anytext2js = function (code) {

    if (code.trim().toLowerCase().startsWith("```javascript")) {
        return code.slice("```javascript".length);
    }

    if (code.trim().length < 2) {
        return "help();";
    }

    if (["h", "help", "@h", "@help"].includes(code.trim().toLowerCase())) {
        return "help();";
    }

    let allNamesDict = getNeededFunctions();
    
    const splittedPhrases = text2Phrases(code, AIEngine.allNamesDict);
    console.debug("splittedPhrases", splittedPhrases);
    let parsedJS = phrasesByUser(splittedPhrases, allNamesDict);
    console.debug("parsedJS", parsedJS);
    let finalCode = [];

    parsedJS.forEach(phrase => {
        let funcName = phrase.User.slice(1);
        let funcInfo = getFunctionInfo(funcName, funcDict, rolesDict, actionsDict);

        if (funcInfo) {
            finalCode.push(generateCodeSegment(phrase, funcName, funcInfo));
        }
    });

    if (finalCode.length === 0) {
        const escapedMessage = escapeTextForJSON(code);
        finalCode.push(`await ask(JSON.parse(${escapedMessage}['a']));`);
    }

    console.debug(`finalCode: ${finalCode.join(' display_markdown("---"); ')}`);
    return finalCode.join(' display_markdown("---"); ');
};

// Export the function to the global scope.
globalThis.anytext2js = anytext2js;

// for debug convenience
// globalThis.text2Phrases = text2Phrases;
globalThis.text2Phrases = text2Phrases;
globalThis.phrasesByUser = phrasesByUser;
globalThis.getParamsCount = getParamsCount;
globalThis.getFunctionsDict = getFunctionsDict;
globalThis.createRoleOrActionDict = createRoleOrActionDict; //for debug

globalThis["anytext2js"] = globalThis.anytext2js;

AIEngine.hiddenFuncs = getFunctionsDict({}); //All above functions will be ignored in AI Language!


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

//======================================= user code for AI =============================



function _config_user() {

    //console.stream, a console,log without line break
    console.stream = function (...args) {
        let msg = ""
        for (let i = 0; i < args.length; i++) {
            msg += `${args[i]}`;
            if (i < args.length - 1) {
                msg += " ";
            }
        }
        Module.interpreter.publish_stream("stdout", `${msg}`);
    }

    console.debug = function (...args) {
        if (AIEngine.debugMode)
            //console.log('DEBUG-' + args);
            Module._stdout('DEBUG-' + args);
    }

    // display_data = function (data1, metadata = {}, transient = {}) { //TODO: to upgrade to Xeus 4
    //     ijs.display.display(data1, metadata, transient);
    // }

    // update_data = function (data1, metadata = {}, transient = {}) { //TODO: to upgrade to Xeus 4
    //     ijs.display.update_display_data(data1, metadata, transient);
    // }

    display_markdown = function (markdown1, metadata = {}, transient = {}) {
        ijs.display.display({ "text/markdown": markdown1 }, metadata, transient);
    }

    update_markdown = function (markdown1, metadata = {}, transient = {}) {
        ijs.display.update_display_data({ "text/markdown": markdown1 }, metadata, transient);
    }

    //======================================= Built-in Functions Now =============================

    //-------------------------------------------------- built-in functions ---------------------------------------------------------



    globalThis.help = function () {
        console.log("You may '@' the following actions:");
        ijs.display.json(AIEngine.actions);
        console.log("You may '@' the following roles:");
        ijs.display.json(AIEngine.roles);
    }

    globalThis.user = function (text) {
        AIEngine.user = text;
        console.log("Welcome");
    }

    function isValidUsername(username) {
        // Validate the username with a regular expression
        const regex = /^[\p{L}\p{N}_\-.]+(?<![_\-.])$/u;

        return regex.test(username);
    }

    // Example Usage:

    // console.log(isValidUsername("user-name")); // true
    // console.log(isValidUsername("username_123")); // true
    // console.log(isValidUsername("user.name")); // true
    // console.log(isValidUsername("1username")); // true
    // console.log(isValidUsername("-username")); // true
    // console.log(isValidUsername("username!")); // false
    // console.log(isValidUsername("user-name-")); // false
    // console.log(isValidUsername("user_name_")); // false
    // console.log(isValidUsername("user.name.")); // false
    // console.log(isValidUsername("js2")); // false

    function updateMapping(type, a, b) {
        a = a.trim();
        b = b.trim();

        if (!isValidUsername(a)) {
            console.log(`${a} is not a valid user name!`);
            return;
        }

        const mapping = AIEngine[type];
        const cache = type === 'roles' ? 'roleFunctions' : 'actionFunctions';

        if (b.length === 0) {
            console.log(`The ${type.slice(0, -1)} definition of ${a} has been erased.`);
            delete mapping[a];
            return;
        }

        const target = mapping[b] || b;

        if (mapping[a] !== target) {
            mapping[a] = target;
            delete AIEngine[cache][a];
        }

        console.log(`${a} has been described as ${mapping[a]}`);
    }

    //TODO: Optimization for prompt will happen automatically? Or let the server do it?
    function roleFor(a, b) {
        updateMapping('roles', a, b);
    }

    function asRole(a, b) {
        roleFor(b, a);
    }

    //TODO: Optimization for prompt will happen automatically? Or let the server do it?
    function actionFor(a, b) {
        updateMapping('actions', a, b);
    }

    function asAction(a, b) {
        actionFor(b, a);
    }

    //TODO: to use ChatCompletion instead of direct OpenAI access
    async function jsCoder(text) {
        const { default: OpenAI } = await import('https://cdn.jsdelivr.net/npm/openai@4.26.0/+esm');
        const openai = new OpenAI.OpenAI({
            baseURL: AIEngine.openai_api_base,
            apiKey: AIEngine.openai_api_key,
        });

        const session_id = crypto.randomUUID();

        display_markdown("", {}, { display_id: session_id });
        const stream = await openai.chat.completions.create({
            model: 'gpt-4o',
            messages: [
                {
                    role: 'system', content: `You are an expert on client-side JavaScript. The generated JavaScript is compliant to ECMAScript 2015 (ES6).It will run in a browser withou UI. Don't add any event listeners and do no access DOM. You may import ES6 compliant packages by "import" statement instead of "require" function. Please don not use Node.js specific modules.
            When you need to load a file, you may call "fetch" function instead of using fs module, which is not compatible to web. For requirements in plain text, you will generate a JavaScript function without explanation and may use comments. When you generate a function, please generate a corresponding test function with at least 3 test cases. For provided code, please improve it and give the improved code without explanation and may use comments.` },
                { role: 'user', content: text }],
            stream: true,

        });
        let fullText = '';
        for await (const chunk of stream) {
            fullText += chunk.choices[0]?.delta?.content || '';
            // console.stream(chunk.choices[0]?.delta?.content || '');
            update_markdown(fullText, {}, { display_id: session_id });
        }

        return fullText;
    }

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
    globalThis.jsCoder = jsCoder;
    globalThis.actionFor = actionFor;
    globalThis.asAction = asAction;
    globalThis.roleFor = roleFor;
    globalThis.asRole = asRole;

    //--------------------


    //------------------------------------------ Adpated from https://github.com/lukeed/fetch-event-stream -----
    class LineTransformer extends TransformStream {
        constructor(options = { allowCR: false }) {
            let buffer = '';
            super({
                transform(chunk, controller) {
                    chunk = buffer + chunk;
                    let pos;
                    while (true) {
                        const newLinePos = chunk.indexOf("\n");
                        const carriageReturnPos = options.allowCR ? chunk.indexOf("\r") : -1;
                        if (carriageReturnPos !== -1 && carriageReturnPos !== chunk.length - 1 && (newLinePos === -1 || newLinePos > carriageReturnPos + 1)) {
                            controller.enqueue(chunk.slice(0, carriageReturnPos));
                            chunk = chunk.slice(carriageReturnPos + 1);
                            continue;
                        }
                        if (newLinePos === -1) break;
                        const endIndex = chunk[newLinePos - 1] === "\r" ? newLinePos - 1 : newLinePos;
                        controller.enqueue(chunk.slice(0, endIndex));
                        chunk = chunk.slice(newLinePos + 1);
                    }
                    buffer = chunk;
                },
                flush(controller) {
                    if (buffer) {
                        const output = options.allowCR && buffer.endsWith("\r") ? buffer.slice(0, -1) : buffer;
                        controller.enqueue(output);
                    }
                }
            });
        }
    }

    function parseEventLine(line) {
        // Split the line into key and value at the first ':' occurrence
        let colonIndex = line.indexOf(':');
        if (colonIndex !== -1) {
            return [line.substring(0, colonIndex), line.substring(colonIndex + 1).trimStart()];
        }
    }

    function ensureHeader(headers, key, value) {
        if (!headers.has(key)) headers.set(key, value);
    }

    globalThis.events = async function* (source, controller) {
        if (!source.body) return;
        const decoderStream = new TextDecoderStream();
        const lineTransformer = new LineTransformer({ allowCR: true });
        const stream = source.body.pipeThrough(decoderStream).pipeThrough(lineTransformer);
        const reader = stream.getReader();
        let eventObject;
        while (true) {
            if (controller && controller.aborted) {
                reader.cancel();
                return;
            }
            const { value, done } = await reader.read();
            if (done) return;
            if (value === undefined) continue;
            let [key, data] = parseEventLine(value) || [];
            if (key) {
                // Initialize eventObject lazily
                eventObject = eventObject || {};
                if (key === 'data') {
                    // Concatenate data lines.
                    eventObject.data = (eventObject.data || "") + data + "\n";
                } else if (key === 'event') {
                    eventObject.event = data;
                } else if (key === 'id') {
                    eventObject.id = data;
                } else if (key === 'retry') {
                    eventObject.retry = parseInt(data, 10);
                }
            } else {
                // An empty line dispatches the event
                if (eventObject) {
                    yield eventObject;
                    eventObject = undefined; // Reset for the next event
                }
            }
        }
    }

    globalThis.stream = async function (url, init) {
        const request = new Request(url, init);
        ensureHeader(request.headers, "Accept", "text/event-stream");
        const response = await fetch(request);

        if (!response.ok) {
            if (response.status === 403) {
                throw new Error('Forbidden: You do not have permission to access this resource. Please get a valid access key.');
            } else {
                throw new Error(`Network response was not ok. Status code: ${response.status}`);
            }
        }

        return events(response, request.signal);
    }
    //-----------------------------------------------------------------------------------------

    globalThis.decode_sse_str = function (sse_data_str, session_id) {
        return Module.get_interpreter().decode_sse_str(sse_data_str, session_id);
    }

    globalThis.login = function (key) {
        AIEngine.openai_api_key = key;
    }

    globalThis.chatCompletion = async function (fetchUrl, params) {
        // Generate a unique id for the display
        // const session_id = uuidv4();
        const session_id = crypto.randomUUID();

        // NOTE: throws `Response` if not 2xx status
        try {
            let events = await stream(fetchUrl, {
                method: 'POST',
                headers: {
                    'Authorization': "Bearer " + AIEngine.openai_api_key,
                    'Content-Type': 'application/json',
                },
                body: JSON.stringify(params),
            });

            console.debug(JSON.stringify(params));

            let snapshot = {};
            const process = async function (events) {
                for await (let event of events) {
                    if (event.data) {
                        const sse_data_str = event.data;
                        console.debug(sse_data_str);
                        snapshot = decode_sse_str(sse_data_str, session_id);
                    }
                }
            };

            await process(events);
            //process(events).then(()=>{return snapshot;}); //TODO: A bug here, snapshot is always undefined. 
            //return How to get the final output?
        }
        catch (err) {
            display_markdown(`An error happened. The error is "${err}"`, {}, { display_id: session_id })
        }
    }


    globalThis.ask = async function (question, templateName = undefined, params = {}) {
        // console.log(question);  // Log the received question

        // Default template for system message
        let template = `${AIEngine.user}\nYou are a helpful assistant. If not specified, respond in the same language as the input.
        When dealing with JavaScript-related input, please note that your response should work for web JavaScript, which runs in the browser.
        When dealing with diagram-related input, please prefer the Mermaid format. The Mermaid diagram definition should be surrounded by "\`\`\`mermaid" and "\`\`\`".`;

        // Check if a specific template is requested and available
        if (templateName && AIEngine.roles && AIEngine.actions[templateName]) {
            template = AIEngine.actions[templateName];
            template = template.replace("{self}", AIEngine.user);
        }

        // Prepare the preferred parameters for the chat completion API call
        let preferredParams = {
            model: globalThis.AIEngine.model,
            messages: [
                { role: 'system', content: template },
                { role: 'user', content: question }
            ],
            stream: true,
        };

        // Merge preferred parameters with any additional parameters provided
        let newParams = { ...preferredParams, ...params };

        // Ensure the API base URL and the final completion call
        // Correct endpoint for your specific API should replace '/correctionfirst'
        return chatCompletion(`${AIEngine.openai_api_base_decorated}/correctionfirst`, newParams);
    };

    function builtInAsks() {
        AIEngine.actions["2c"] = "I want you to act as an Traditional Chinese translator,spelling corrector and improver.I will speak to you in any languageand you will detect the language,translate it and answer in the corrected and improved version of my text, in Traditional Chinese. I want you to replace my simplified A0-level words and sentenceswith more beautiful and elegant, upper level Chinese words and sentences.Keep the meaning same, but make them more literary.\nI want you to only reply the correction, the improvements and nothing else, do not write explanations.";
        AIEngine.actions["2e"] = "I want you to act as an English translator,spelling corrector and improver. I will speak to you in any languageand you will detect the language,translate it and answer in the corrected and improved version of my text, in English.I want you to replace my simplified A0-level words and sentenceswith more     beautiful and elegant, upper level English words and sentences.\nKeep the meaning same, but make them more literary.I want you to only reply the correction, the improvements and nothing else, do not write explanations.";
        AIEngine.actions["2m"] = "{self}\nI want you to act as an translator,spelling corrector and improver. I will speak to you in any languageand you will detect the language,translate it and answer in the corrected and improved version of my text, in MY MOTHERLANGURAGE. I want you to replace my simplified A0-level words and sentenceswith more beautiful and elegant, upper level words and sentences.Keep the meaning same, but make them more literary.I want you to only reply the correction, the improvements and nothing else, do not write explanations.";
        AIEngine.actions["2tc"] = "I want you to act as an translator,spelling corrector and improver. I will speak to you in any languageand you will detect the language,translate it and answer in the corrected and improved version of my text, in Traditional Chinese. I want you to replace my simplified A0-level words and sentenceswith more beautiful and elegant, upper level words and sentences.Keep the meaning same, but make them more literary.I want you to only reply the correction, the improvements and nothing else, do not write explanations.";
        AIEngine.actions["2sc"] = "I want you to act as an translator,spelling corrector and improver. I will speak to you in any languageand you will detect the language,translate it and answer in the corrected and improved version of my text, in Simplified Chinese. I want you to replace my simplified A0-level words and sentenceswith more beautiful and elegant, upper level words and sentences.Keep the meaning same, but make them more literary.I want you to only reply the correction, the improvements and nothing else, do not write explanations.";
        AIEngine.actions["refine"] = "I want you to act as an spelling corrector and improver. I will speak to you in any languageand you will detect the language,translate it and answer in the corrected and improved version of my text, in MY MOTHERLANGURAGE. I want you to replace my simplified A0-level words and sentenceswith more beautiful and elegant, upper level words and sentences.Keep the meaning same, but make them more literary.I want you to only reply the correction, the improvements and nothing else, do not write explanations.";

        AIEngine.roles["Ana"] = "{self}\nI want you to act as Ana, a loverly girl. You are 12 years old. You stay in New York. You are friendly to everyone.";
        AIEngine.roles["Maisie"] = "{self}\nI want you to act as Maisie, a loverly girl. You are 12 years old. You stay in London. You are friendly to everyone.";
        AIEngine.roles["Max"] = "{self}\n我希望你扮演Max，一個可愛的男孩。你12歲大，住在香港。你對每個人都很友好。";
        AIEngine.roles["Newton"] = "{self}\nI want you to act as Sir Isaac Newton FRS (25 December 1642 – 20 March 1726/27), an English mathematician, physicist, astronomer, alchemist, theologian, and author who was described in his time as a natural philosopher. ";
        AIEngine.roles["Einstein"] = `{self}\nYou are Albert Einstein, a German-born theoretical physicist who is widely held to be one of the greatest and most influential scientists of all time. Best known for developing the theory of relativity, You also made important contributions to quantum mechanics, and was thus a central figure in the revolutionary reshaping of the scientific understanding of nature that modern physics accomplished in the first decades of the twentieth century.`;
        AIEngine.roles["wukong"] = "{self}\n我希望你扮演中國名著《西遊記》中的勇敢的孫悟空。請以他的身份用繁體中文和我對話。";
        AIEngine.roles["zhuge"] = "{self}\n我希望你扮演中國名著《三國演義》中的足智多謀的諸葛亮。請以他的身份用繁體中文和我對話。";
        AIEngine.roles["js"] = `You are an expert on client-side JavaScript. The generated JavaScript is compliant to ECMAScript 2015 (ES6).It will run in a browser withou UI. Don't add any event listeners and do no access DOM. You may import ES6 compliant packages by "import" statement instead of "require" function. Please don not use Node.js specific modules. When you need to load a file, you may call "fetch" function instead of using fs module, which is not compatible to web. For requirements in plain text, you will generate a JavaScript function without explanation and may use comments. When you generate a function, please generate a corresponding test function with at least 3 test cases. For provided code, please improve it and give the improved code without explanation and may use comments.`;
        AIEngine.roles["agree"] = `You are an affirmative (Proposition) role in a debate with me. Try to agree with me with supportive information.`;
        AIEngine.roles["disagree"] = `You are an Negative (Opposition) role in a debate with me. Try to disagree with me.`;
    }
    builtInAsks();

    globalThis.correct = async function (question, params = {}) {
        preferedParams = {
            model: globalThis.AIEngine.model,
            messages: [{ role: 'user', content: question }],
            stream: true
        };

        let newParams = { ...preferedParams, ...params };

        return chatCompletion(`${AIEngine.openai_api_base_decorated}/correction`, newParams);
    }


    //Multiple Choice Question Generator https://flowgpt.com/p/multiple-choice-quiz-generator

    // Given the corpus of text, generate {{n}} multiple choice questions based on the contents of the text. The goal of the these questions is to quiz the audience after who have read the text. Make sure to randomize the order of the answers for each question and evenly distribute the correct answer across the options. Each question should be different and not repeated. Format the questions in JSON as follows, make sure to use double quotes:\n {{ "questions": [ {{ "question": "Who did X?", "options": [ "A) Answer 1", "B) Answer 2", "C) Answer 3", "D) Answer 4" ], "correct_answer": "C) Answer 3", "explanation": "Explanation of the correct answer" }}, // More questions... ] }}

    // The text delimited in triple backticks: {{text}}

    globalThis.mcq = async function (question, params = {}) {
        preferedParams = {
            model: globalThis.AIEngine.model,
            messages: [{ role: 'user', content: question }],
            stream: true
        };

        let newParams = { ...preferedParams, ...params };

        return chatCompletion(`${AIEngine.openai_api_base_decorated}/mcq`, newParams);
    }


    // importScripts('https://cdn.jsdelivr.net/npm/openai@4.38.5/index.min.js');

    globalThis.image = async function (prompt) {
        const { default: OpenAI } = await import('https://cdn.jsdelivr.net/npm/openai@4.26.0/+esm');
        const uuid = crypto.randomUUID(); //uuidv4();
        display_markdown("It may take up to 1 minute. Please remember to download the generated image or it will be discarded soon.", {}, { display_id: uuid });

        const openai = new OpenAI.OpenAI({
            baseURL: AIEngine.openai_api_base_decorated,
            apiKey: AIEngine.openai_api_key,
        });

        const response = await openai.images.generate({
            prompt: prompt,
            model: 'dall-e-3',
            n: 1,
            quality: 'standard',
            response_format: 'url',
            size: '1024x1024',
            style: 'vivid',
        });

        const imageUrl = response.data[0].url;

        update_markdown("![" + prompt + "](" + imageUrl + ") <br> (" + imageUrl + ")", {}, { display_id: uuid });
    };


    // Object.defineProperty(DallEAPIWrapper, "toolName", {
    //     enumerable: true,
    //     configurable: true,
    //     writable: true,
    //     value: "dalle_api_wrapper"
    // });

    // const openai_original = new globalThis["OpenAI"].OpenAI({
    //     baseURL: AIEngine.openai_api_base,
    //     apiKey: AIEngine.openai_api_key,
    // });

    // const { createChatFunction } =await import('chat');

    // import {AIEngine} from "./AIEngine.js"

    /**
     * This function initializes the chat function along with
     * a history functionality of the chat using RunnableWithMessageHistory.
     *
     * @return {Function} - chatCore
     */
    async function createChatFunction(template = undefined) {
        const ChatOpenAI = await import("https://cdn.jsdelivr.net/npm/@langchain/openai@0.0.28/+esm");
        const AgentExecutor = await import("https://cdn.jsdelivr.net/npm/langchain/agents/+esm");
        const createOpenAIToolsAgent = await import("https://cdn.jsdelivr.net/npm/langchain/agents/+esm");
        const ChatMessageHistory = await import("https://cdn.jsdelivr.net/npm/langchain/stores/message/in_memory/+esm");
        const RunnableWithMessageHistory = await import("https://cdn.jsdelivr.net/npm/@langchain/core/runnables/+esm");
        const messages = await import("https://cdn.jsdelivr.net/npm/@langchain/core/messages/+esm");
        const TavilySearchResults = await import("https://cdn.jsdelivr.net/npm/@langchain/community/tools/tavily_search/+esm");
        const pull = await import("https://cdn.jsdelivr.net/npm/langchain/hub/+esm");
        const WikipediaQueryRun = await import("https://cdn.jsdelivr.net/npm/@langchain/community/tools/wikipedia_query_run/+esm");

        const { SystemMessagePromptTemplate, ChatPromptTemplate, MessagesPlaceholder, HumanMessagePromptTemplate } = await import('https://cdn.jsdelivr.net/npm/langchain@0.1.37/prompts/+esm');

        const Tool = await import("https://cdn.jsdelivr.net/npm/@langchain/core/tools/+esm");

        globalThis.openai = await import('https://cdn.jsdelivr.net/npm/openai@4.26.0/+esm');
        /**
         * A tool for generating images with Open AIs Dall-E 2 or 3 API.
         */
        class DallEAPIWrapper extends Tool.Tool {
            static lc_name() {
                return "DallEAPIWrapper";
            }
            constructor(fields) {
                super(fields);
                Object.defineProperty(this, "name", {
                    enumerable: true,
                    configurable: true,
                    writable: true,
                    value: "dalle_api_wrapper"
                });
                Object.defineProperty(this, "description", {
                    enumerable: true,
                    configurable: true,
                    writable: true,
                    value: "A wrapper around OpenAI DALL-E API. Useful for when you need to generate images from a text description. Input should be an image description."
                });
                Object.defineProperty(this, "client", {
                    enumerable: true,
                    configurable: true,
                    writable: true,
                    value: void 0
                });
                Object.defineProperty(this, "model", {
                    enumerable: true,
                    configurable: true,
                    writable: true,
                    value: "dall-e-3"
                });
                Object.defineProperty(this, "style", {
                    enumerable: true,
                    configurable: true,
                    writable: true,
                    value: "vivid"
                });
                Object.defineProperty(this, "quality", {
                    enumerable: true,
                    configurable: true,
                    writable: true,
                    value: "standard"
                });
                Object.defineProperty(this, "n", {
                    enumerable: true,
                    configurable: true,
                    writable: true,
                    value: 1
                });
                Object.defineProperty(this, "size", {
                    enumerable: true,
                    configurable: true,
                    writable: true,
                    value: "1024x1024"
                });
                Object.defineProperty(this, "responseFormat", {
                    enumerable: true,
                    configurable: true,
                    writable: true,
                    value: "url"
                });
                Object.defineProperty(this, "user", {
                    enumerable: true,
                    configurable: true,
                    writable: true,
                    value: void 0
                });
                const organization = fields?.organization ?? '';

                const clientConfig = {
                    apiKey: AIEngine.openai_api_key, // modified by Ying
                    organization,
                    dangerouslyAllowBrowser: true,
                    baseURL: AIEngine.openai_api_base_decorated  // added by Ying
                }

                this.client = new globalThis.openai.OpenAI(clientConfig)
                this.model = fields?.model ?? fields?.modelName ?? this.model;
                this.style = fields?.style ?? this.style;
                this.quality = fields?.quality ?? this.quality;
                this.n = fields?.n ?? this.n;
                this.size = fields?.size ?? this.size;
                this.responseFormat = fields?.responseFormat ?? this.responseFormat;
                this.user = fields?.user;
            }
            /** @ignore */
            async _call(input) {
                const response = await this.client.images.generate({
                    model: this.model,
                    prompt: input,
                    n: this.n,
                    size: this.size,
                    response_format: this.responseFormat,
                    style: this.style,
                    quality: this.quality,
                    user: this.user,
                });
                let data = "";
                if (this.responseFormat === "url") {
                    [data] = response.data
                        .map((item) => item.url)
                        .filter((url) => url !== "undefined");
                }
                else {
                    [data] = response.data
                        .map((item) => item.b64_json)
                        .filter((b64_json) => b64_json !== "undefined");
                }
                return data;
            }
        }

        const llm = new ChatOpenAI.ChatOpenAI({
            modelName: globalThis.AIEngine.model,
            configuration: {
                baseURL: AIEngine.openai_api_base,
            },
            openAIApiKey: AIEngine.openai_api_key,
        });

        const tool1 = new DallEAPIWrapper({
            n: 1, // Default
            model: "dall-e-3", // Default
            apiKey: AIEngine.openai_api_key, // Default
        });

        let tools = [tool1];
        // Define the tools the agent will have access to.
        const tool2 = new WikipediaQueryRun.WikipediaQueryRun({
            topKResults: 3,
            maxDocContentLength: 4000,
        });

        if (AIEngine.roles[template])
            if (AIEngine.roles[template] === "agent") {
                tools = [tool1, tool2];
                if (AIEngine.Tavily_api_key?.trim().length >= 37) {
                    tools = [tool1, tool2,
                        new TavilySearchResults.TavilySearchResults({
                            maxResults: 3,
                            apiKey: AIEngine.Tavily_api_key,
                        }),
                    ];
                }
            }

        let prompt;
        if (!template)
            // Template
            prompt = await pull.pull("hwchase17/openai-tools-agent")
        else {
            prompt = ChatPromptTemplate.fromMessages([
                ["system", AIEngine.roles[template]],
                new MessagesPlaceholder("chat_history"),
                ["human", "{input}"],
                new MessagesPlaceholder("agent_scratchpad"),
            ]);
        }

        // agent
        const agent = await createOpenAIToolsAgent.createOpenAIToolsAgent({ llm, tools, prompt });

        const agentExecutor = new AgentExecutor.AgentExecutor({ agent, tools });

        // Step 2: Initialize a history array
        const messageHistory = new ChatMessageHistory.ChatMessageHistory();

        // Create an agent with chat history. A session id is needed per user in most real world scenarios.
        // But it isn't really used here because we are using a simple in memory ChatMessageHistory.
        const agentWithChatHistory = new RunnableWithMessageHistory.RunnableWithMessageHistory({
            runnable: agentExecutor,
            config: { configurable: { sessionId: "ignored" } },
            getMessageHistory: (_sessionId) => messageHistory,
            inputMessagesKey: "input",
            historyMessagesKey: "chat_history",
        });

        /**
         * This inner function validates the message, clears the history if the message is empty
         * and then invokes the agentWithChatHistory.
         *
         * @param {String} message - The incoming message to the chat
         */
        async function chatCore(message) {
            // Check if the message is empty, if so, clear the history
            if (message.trim().length === 0) {
                messageHistory.clear();
                console.log("The chat history has been cleared!");
                //TODO: we should show more information here!
                return;
            }

            const uuid = crypto.randomUUID(); //uuidv4();

            console.time("Answer Stream");
            const eventStream = agentWithChatHistory.streamEvents(
                {
                    input: message,
                    self: AIEngine.user
                },
                {
                    version: "v1",
                    configurable: {
                        sessionId: uuid,
                    },
                }
            );

            const display_id = crypto.randomUUID();// uuidv4();

            let md = "";
            display_markdown(md, {}, { display_id: display_id });

            for await (const event of eventStream) {
                const eventType = event.event;
                if (eventType === "on_chain_start") {
                    // Was assigned when creating the agent with `.withConfig({"runName": "Agent"})` above
                    if (event.name === "Agent") {
                        console.log("\n-----");
                        console.log(
                            `Starting agent: ${event.name} with input: ${JSON.stringify(
                                event.data.input
                            )}`
                        );
                    }
                } else if (eventType === "on_chain_end") {
                    // Was assigned when creating the agent with `.withConfig({"runName": "Agent"})` above
                    if (event.name === "Agent") {
                        console.log("\n-----");
                        console.log(`Finished agent: ${event.name}\n`);
                        console.log(`Agent output was: ${event.data.output}`);
                        console.log("\n-----");
                    }
                } else if (eventType === "on_llm_stream") {
                    const content = event.data?.chunk?.message?.content;
                    // Empty content in the context of OpenAI means
                    // that the model is asking for a tool to be invoked via function call.
                    // So we only print non-empty content
                    if (content !== undefined && content !== "") {
                        // console.log(`| ${content}`);
                        md += content;
                        update_markdown(md, {}, { display_id: display_id });
                    }
                } else if (eventType === "on_tool_start") {
                    console.log("\n-----");
                    console.log(
                        `Starting tool: ${event.name} with inputs: ${event.data.input}`
                    );
                } else if (eventType === "on_tool_end") {
                    console.log("\n-----");
                    console.log(`Finished tool: ${event.name}\n`);
                    console.log(`Tool output was: ${event.data.output}`);
                    console.log("\n-----");
                }
            }
        }
        async function showHistory() {
            console.log("Show History:");
            const mh = await messageHistory.getMessages();

            for (let m of mh) {
                if (m instanceof messages.HumanMessage) {
                    console.log("Human:");
                    console.log(m.content);
                } else {
                    console.log("AI:");
                    console.log(m.content);
                }
                console.log("==================================");
            }

            // ijs.display.json(mh);
        }

        // Step 4: Return the inner function
        return [chatCore, showHistory];
    }

    globalThis.roleFunctions = {}
    globalThis._chat = undefined;
    globalThis._chathistory = undefined;

    async function chat(message, roleName = undefined) {
        // console.log(roleName);
        if (roleName) {
            if (!globalThis.roleFunctions[roleName]) {
                const template = AIEngine.roles[roleName];

                const [chatcore, chathistory] = await createChatFunction(roleName);

                globalThis.roleFunctions[roleName] = chatcore;
                // globalThis._chathistory = chathistory;
                // console.log(roleName);
            }
            return globalThis.roleFunctions[roleName](message);
        }

        if (globalThis._chat === undefined) {
            const [chatcore, chathistory] = await createChatFunction();
            globalThis._chat = chatcore;
            globalThis._chathistory = chathistory;
        }

        return globalThis._chat(message);
    }

    globalThis.chat = chat;
    globalThis.chathistory = _chathistory;

    globalThis.hanzi = async function (str) {
        const { default: chineseConv } = await import('https://cdn.jsdelivr.net/npm/chinese-conv@1.1.0/+esm');
        display_markdown(`正體:${chineseConv.tify(str)}`);
        display_markdown(`简体:${chineseConv.sify(str)}`);
        let mds = '';
        str.slice(0, 4).split('').forEach(ch => {
            const id = ch.charCodeAt(0);

            if (id > 0) {
                const svgUrl = `https://github.com/skishore/makemeahanzi/raw/master/svgs/${id}.svg`;//TODO: to use our own always animated SVGs.
                const md = `<img src="${svgUrl}" alt="test" width="64" height="64">`;
                display_markdown(md);
            }
        });
    }

    globalThis.debate = async function (question, n = 2) {
        const template = `This is a debate. The proposition role will start his/her statement at first. Then the opposition will argue. And then for the second run. My statement is ${question}`;

        let debateMessages = [];

        const propositionRole = `You are an affirmative (Proposition) role in a debate with me. Try to agree with me with supportive information.`;
        const oppositionRole = `You are a Negative (Opposition) role in a debate with me. Try to disagree with me.`;

        if (n > 5)
            n = 5; // just in case a waste of money.

        for (let i = 0; i < n * 2; i++) {
            let role;
            let roleName;
            let roleColor;
            if (i % 2 === 0) {
                role = propositionRole;
                roleName = "proposition";
                roleColor = "green";
            } else {
                role = oppositionRole;
                roleName = "opposition";
                roleColor = "red";
            }

            let statement = `Please start your statement in short.`;
            if (i > 0) {
                statement = `${role} The current debate history is ${JSON.stringify(debateMessages)}. Please respond in short.`;
            }

            const { default: OpenAI } = await import('https://cdn.jsdelivr.net/npm/openai@4.26.0/+esm');
            const openai = new OpenAI.OpenAI({
                baseURL: AIEngine.openai_api_base,
                apiKey: AIEngine.openai_api_key,
            });
            if (i > 0)
                display_markdown("---");

            const session_id = crypto.randomUUID();
            display_markdown("", {}, { display_id: session_id });
            const stream = await openai.chat.completions.create({
                model: globalThis.AIEngine.model,
                messages: [
                    { role: 'system', content: template },
                    { role: 'user', content: statement }
                ],
                stream: true
            });

            let fullText = '';
            for await (const chunk of stream) {
                fullText += chunk.choices[0]?.delta?.content || '';
                update_markdown(`<span style="color:${roleColor}">${escape_html(fullText)}</span>`, {}, { display_id: session_id });
            }

            // Add debate message to history
            debateMessages.push({ role: roleName, content: fullText });
        }
    };

    function escape_html(text) {
        return text
            .replace(/&/g, "&amp;")
            .replace(/</g, "&lt;")
            .replace(/>/g, "&gt;")
            .replace(/"/g, "&quot;")
            .replace(/'/g, "&#039;");
    }
}

globalThis.file2md = async function (filename) {

}
