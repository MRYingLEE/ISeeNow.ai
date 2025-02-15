let pyodideReady = false;
let pyodide = null;

async function initializePyodide() {
    if (!pyodideReady) {
        pyodide = await loadPyodide({
            indexURL: "https://cdn.jsdelivr.net/pyodide/v0.22.1/full/"
        });
        pyodideReady = true;
    }
    return pyodide;
}

async function _call_user_code(execution_counter, config, reply_callback, content, metadata, user_expressions) {
    const code = content.code;
    
    try {
        if (code.startsWith('%%python') || code.startsWith('```python')) {
            // Python code execution
            const pyodide = await initializePyodide();
            const pythonCode = code.replace(/^%%python\n|```python\n|```$/g, '');
            const result = await pyodide.runPythonAsync(pythonCode);
            reply_callback.reply_success({
                'text/plain': result.toString()
            });
        } else {
            // JavaScript code execution
            return _call_js_code(execution_counter, config, reply_callback, code);
        }
    } catch (error) {
        reply_callback.reply_error(
            'ExecutionError',
            error.message,
            error.stack
        );
    }
}