const { default: ChatOpenAI } = await import("https://cdn.jsdelivr.net/npm/@langchain/openai@0.0.28/+esm");
const { default: AgentExecutor } = await import("langchain/agents");
const { default: createOpenAIToolsAgent } = await import("langchain/agents");
const { default: ChatMessageHistory } = await import("langchain/stores/message/in_memory");
const { default: RunnableWithMessageHistory } = await import("@langchain/core/runnables");
const { default: HumanMessage, AIMessage } = await import("@langchain/core/messages");
const { default: TavilySearchResults } = await import("@langchain/community/tools/tavily_search");
const { default: pull } = await import("langchain/hub");
// import {AIEngine} from "./AIEngine.js"

/**
 * This function initializes the chat function along with
 * a history functionality of the chat using RunnableWithMessageHistory.
 *
 * @return {Function} - chatCore
 */
export async function createChatFunction(template = undefined) {
  // LLM
  const llm = new ChatOpenAI({
    modelName: "gpt-4-turbo",
    configuration: {
      baseURL: AIEngine.openai_api_base,
    },
    openAIApiKey: AIEngine.openai_api_key,
  });

  // Define the tools the agent will have access to.
  let tools = [];
  if (AIEngine.avily_api_key?.trim().length >= 37) {
    tools = [
      new TavilySearchResults({
        maxResults: 3,
        apiKey: AIEngine.avily_api_key,
      }),
    ];
  }

  let prompt = template;

  if (!prompt)
    // Template
    prompt = await pull("hwchase17/openai-tools-agent");

  // agent
  const agent = await createOpenAIToolsAgent({ llm, tools, prompt });

  const agentExecutor = new AgentExecutor({ agent, tools });

  // Step 2: Initialize a history array
  const messageHistory = new ChatMessageHistory();

  // Create an agent with chat history. A session id is needed per user in most real world scenarios.
  // But it isn't really used here because we are using a simple in memory ChatMessageHistory.
  const agentWithChatHistory = new RunnableWithMessageHistory({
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
      return;
    }

    const uuid = crypto.randomUUID();// uuidv4();

    console.time("Answer Stream");
    const eventStream = agentWithChatHistory.streamEvents(
      {
        input: message,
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
      if (m instanceof HumanMessage) {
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
