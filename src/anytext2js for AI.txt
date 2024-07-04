Please convert the following Javascript to C++17 (a .cpp file and a .hpp file).
1. Please pay attention on the JSDoc but ignore other comments.
2. For the used functions but no source code, please declare them as external functions.
3. For JSON processing, please use JSON library like nlohmann/json.
4. Do not rename function names.
5. Do not use feature beyond C++17.
6. Please pay attention that there are no async functions used.
---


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
const anytext2code = function (code) {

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
    
    const splittedPhrases = text2Phrases(code, allNamesDict);
    console.debug("splittedPhrases", splittedPhrases);
    let parsedJS = phrasesByUser(splittedPhrases, allNamesDict);
    console.debug("parsedJS", parsedJS);
    let finalCode = [];

    parsedJS.forEach(phrase => {
        let funcName = phrase.User.slice(1);
        let funcInfo = getFunctionInfo(funcName);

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
