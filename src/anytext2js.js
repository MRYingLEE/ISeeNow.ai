
// //import { AIEngine } from './AIEngine';
// globalThis.AIEngine = {
//     debugMode: false,
//     openai_api_base_decorated: 'https://vercel-ai-chat-openai-gamma-sooty.vercel.app/v2',
//     openai_api_base: 'https://delta.helloway.workers.dev/v1',
//     model: 'gpt-4o',
//     openai_api_key: 'You need a valid access key', // fake for testing
//     Tavily_api_key: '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',// fake for testing

//     roles: {},
//     actions: {},
//     // The following are for internal usage.
//     hiddenFuncs: {},
//     roleFunctions: {},
//     actionFunctions: {},
//     allNamesDict:{},
//     user: "I am Max, 12 years old. I stay in Hong Kong. My mother tongue is Cantonese. My mother language is Traditional Chinese. My English level is about B1 on the CEFR scale."
// }

// //1. Split by syntax

// /**
//  * Splits a chat message into text components and special symbols or quoted strings.
//  * 
//  * @param {string} message - The chat message to be split.
//  * @returns {Array<string>} An array of message components.
//  */
// function splitChatMessage(message) {
//     const pattern = /(@[\p{L}\p{N}\-_.]*[\p{L}\p{N}])|(#[\p{L}\p{N}\-_.]*[\p{L}\p{N}])|(\/[\p{L}\p{N}\-_.]*[\p{L}\p{N}])|(["'`])(?:(?=(\\?))\2.)*?\4/gu;
//     let components = [];
//     let lastEnd = 0;

//     message.matchAll(pattern).forEach(match => {
//         const matchStart = match.index;
//         const matchEnd = match.index + match[0].length;

//         // Text before special symbol or quote
//         if (matchStart > lastEnd) {
//             components.push(message.slice(lastEnd, matchStart));
//         }

//         // Special symbol or quote
//         components.push(match[0]);

//         lastEnd = matchEnd;
//     });

//     // Remaining text after last special symbol or quote
//     if (lastEnd < message.length) {
//         components.push(message.slice(lastEnd));
//     }

//     return components;
// }


// // 2. Ignore the valid but not available functions

// /**
//  * Converts a message into phrases separating user mentions if they match any from the provided list.
//  * 
//  * @param {string} message - The message to be split into phrases.
//  * @param {Array<string>} names - The list of user mentions to check against.
//  * @returns {Array<string>} An array of message phrases.
//  */
// function text2Phrases(message, names) {
//     // ijs.display.json(names); 
//     const splits = splitChatMessage(message);
//     console.debug(`splits:${splits}`);
//     let selected = [];
//     let current = "";

//     splits.forEach(split => {
//         if (split.length > 0) {
//             if ((split[0] === '@') && (names[split.slice(1)])) {
//                 if (current.length > 0) selected.push(current);
//                 selected.push(split);
//                 current = "";
//             } else {
//                 current += split;
//             }
//         }
//     });

//     if (current.length > 0) selected.push(current);

//     return selected;
// }


// // 3. convert phrases to [{user, preText, postText}]

// /**
//  * @typedef {Object} FuncInfo
//  * @property {boolean} isAsync - Indicates if the function is asynchronous.
//  * @property {number} paramsCount - The number of parameters the function accepts.
//  */
// /**
//  * @typedef {Object} UserPhrase
//  * @property {string} User
//  * @property {string} Pre_text
//  * @property {string} Post_text
//  */
// /**
//  * Converts phrases into structured data based on recognized user mentions.
//  * 
//  * @param {Array<string>} phrases - The array of phrases to be processed.
//  * @param {Array<FuncInfo>} funcDict - The dictionary of valid functions to check against.
//  * @returns {Array<UserPhrase>} An array of objects containing user, pre-text, and post-text.
//  */
// function phrasesByUser(phrases, funcDict) {
//     const validUsers = Object.keys(funcDict);
//     // Convert validUsers array to a Set prefixed with '@'
//     const userSet = new Set(validUsers.map(user => '@' + user));

//     // Initialize pre-text and post-text arrays
//     const preTextList = Array(phrases.length).fill('');
//     const postTextList = Array(phrases.length).fill('');

//     // Prepare preTextList
//     phrases.forEach((phrase, index) => {
//         if (userSet.has(phrase)) {
//             // If current phrase is a user, carry forward the previous pre-text value
//             preTextList[index] = index > 0 ? preTextList[index - 1] : '';
//         } else {
//             // Otherwise, append current phrase to the previous pre-text value
//             preTextList[index] = (index > 0 ? preTextList[index - 1] + " " : '') + phrase.trim();
//         }
//     });

//     // Prepare postTextList in reverse order
//     for (let i = phrases.length - 1; i >= 0; i--) {
//         if (i === phrases.length - 1) {
//             postTextList[i] = "";
//         } else {
//             const nxt = userSet.has(phrases[i + 1]) ? "" : phrases[i + 1].trim();

//             // If current phrase is a user, carry forward the next post-text value
//             postTextList[i] = nxt + " " + postTextList[i + 1];
//         }
//     }

//     // Construct the structured data list
//     const result = phrases.reduce((acc, phrase, index) => {
//         if (userSet.has(phrase)) {
//             acc.push({
//                 User: phrase,
//                 Pre_text: preTextList[index],
//                 Post_text: postTextList[index]
//             });
//         }
//         return acc;
//     }, []);


//     return result;
// }


// //4. To convert [{user, preText, postText}] to code

// /**
//  * Generates a code segment for a given function and phrase details.
//  * 
//  * @param {UserPhrase} phrase - The phrase details including pre and post-text.
//  * @param {string} funcName - The name of the function to call.
//  * @param {FuncInfo} funcInfo - The information about the function (e.g., async status, parameter count).
//  * @returns {string} The generated code segment.
//  */
// const generateCodeSegment = (phrase, funcName, { isAsync, paramsCount }) => {
//     const codePrefix = isAsync ? 'await ' : '';

//     if (paramsCount === 0) {
//         return `${codePrefix}${funcName}()`;
//     }

//     if (paramsCount >= 1) {
//         let wholeText = `${phrase.Pre_text} ${phrase.Post_text}`.trim();
//         let escapedMessage = escapeTextForJSON(wholeText);

//         if (paramsCount === 1) {
//             return `${codePrefix}${funcName}(JSON.parse(${escapedMessage}['a']));`;
//         }

//         if (paramsCount === 2) {
//             let escapedPreMessage = escapeTextForJSON(phrase.Pre_text);
//             let escapedPostMessage = escapeTextForJSON(phrase.Post_text);
//             return `${codePrefix}${funcName}(JSON.parse(${escapedPreMessage}['a']), JSON.parse(${escapedPostMessage}['a']));`;
//         }
//     }

//     if (paramsCount === -1) {
//         let wholeText = `${phrase.Pre_text} ${phrase.Post_text}`.trim();
//         let escapedMessage = escapeTextForJSON(wholeText);

//         if (AIEngine.roles[funcName]) {
//             return `${codePrefix}chat(JSON.parse(${escapedMessage}['a']), '${funcName}');`;
//         }
//         if (AIEngine.actions[funcName]) {
//             return `${codePrefix}ask(JSON.parse(${escapedMessage}['a']), '${funcName}');`;
//         }
//     }

//     console.error(`Unsupported paramsCount: ${paramsCount}`);
//     return '';
// };

// /**
//  * Escapes text for JSON encoding.
//  * 
//  * @param {string} text - The text to be escaped.
//  * @returns {string} The escaped text in JSON format.
//  */
// const escapeTextForJSON = (text) => {
//     return JSON.stringify({ a: JSON.stringify(text) });
// };

// /**
//  * Generates JavaScript code based on text commands and available functions.
//  * 
//  * @param {string} code - The text input to be converted into code.
//  * @returns {string} The generated JavaScript code.
//  */
// const anytext2js = function (code) {

//     if (code.trim().toLowerCase().startsWith("```javascript")) {
//         return code.slice("```javascript".length);
//     }

//     if (code.trim().length < 2) {
//         return "help();";
//     }

//     if (["h", "help", "@h", "@help"].includes(code.trim().toLowerCase())) {
//         return "help();";
//     }

//     let allNamesDict = getNeededFunctions();
    
//     const splittedPhrases = text2Phrases(code, allNamesDict);
//     console.debug("splittedPhrases", splittedPhrases);
//     let parsedJS = phrasesByUser(splittedPhrases, allNamesDict);
//     console.debug("parsedJS", parsedJS);
//     let finalCode = [];

//     parsedJS.forEach(phrase => {
//         let funcName = phrase.User.slice(1);
//         let funcInfo = _getFunctionInfo(funcName);

//         if (funcInfo) {
//             finalCode.push(generateCodeSegment(phrase, funcName, funcInfo));
//         }
//     });

//     if (finalCode.length === 0) {
//         const escapedMessage = escapeTextForJSON(code);
//         finalCode.push(`await ask(JSON.parse(${escapedMessage}['a']));`);
//     }

//     console.debug(`finalCode: ${finalCode.join(' display_markdown("---"); ')}`);
//     return finalCode.join(' display_markdown("---"); ');
// };
