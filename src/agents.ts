/**
 * TypeScript implementation of agent-related functions from post.js
 * This file contains functions for analyzing and managing AI agent functions,
 * roles, and actions in the ISeeNow.ai system.
 */

// Type definitions
export interface FuncInfo {
  /** Indicates if the function is asynchronous */
  isAsync: boolean;
  /** The number of parameters the function accepts */
  paramsCount: number;
}

export interface AIEngineConfig {
  debugMode: boolean;
  openai_api_base_decorated: string;
  openai_api_base: string;
  model: string;
  openai_api_key: string;
  Tavily_api_key: string;
  roles: Record<string, any>;
  actions: Record<string, any>;
  hiddenFuncs: Record<string, boolean>;
  roleFunctions: Record<string, any>;
  actionFunctions: Record<string, any>;
  allNamesDict: Record<string, FuncInfo>;
  user: string;
}

// Global AIEngine type (for compatibility with the existing system)
declare global {
  var AIEngine: AIEngineConfig;
  var globalThis: typeof window & {
    AIEngine: AIEngineConfig;
    [key: string]: any;
  };
}

/**
 * Creates a dictionary where each key is associated with an object containing 
 * isAsync and paramsCount properties for roles or actions.
 * 
 * @param dict - The input dictionary with keys representing function names or identifiers
 * @returns A new dictionary where each key is associated with FuncInfo
 */
export const createRoleOrActionDict = (dict: Record<string, any>): Record<string, FuncInfo> => {
  return Object.keys(dict).reduce((acc: Record<string, FuncInfo>, key: string) => {
    acc[key] = { isAsync: true, paramsCount: -1 };
    return acc;
  }, {});
};

/**
 * Retrieves the number of parameters for a given function by parsing its string representation.
 * 
 * @param func - The function to analyze
 * @returns The count of parameters that the function accepts
 */
export function getParamsCount(func: Function): number {
  // Convert function to string
  let str = func.toString();

  // Remove comments of the form /* ... */ and those of the form //
  str = str.replace(/\/\*[\s\S]*?\*\//g, "").replace(/\/\/(.)*/g, "");
  
  if (typeof console !== 'undefined' && console.debug) {
    console.debug(`str1:${str}`);
  }

  // Trim spaces and remove function body if present
  str = str.replace(/=>\s*{[\s\S]*}/, "").replace(/{[\s\S]*}/, "") + ")";
  
  if (typeof console !== 'undefined' && console.debug) {
    console.debug(`str2:${str}`);
  }

  // Extract the argument string
  const args = str.slice(str.indexOf("(") + 1, str.indexOf(")"));
  
  if (typeof console !== 'undefined' && console.debug) {
    console.debug(`args:${args}`);
  }

  // Use a regex to match arguments, ignoring spaces and handling spread and defaults properly
  const params = args.split(",").map((param) => param.trim());
  
  if (typeof console !== 'undefined' && console.debug) {
    console.debug(`params:${JSON.stringify(params)}`);
  }

  // Count parameters that do not have default values and don't include '...'
  const paramsCount = params.filter((param) => {
    // Remove inline comments inside parameters
    param = param.replace(/\/\*[\s\S]*?\*\//g, "");

    return (
      param.length > 0 && !/=[\s\S]*$/.test(param) && !param.includes("...")
    );
  }).length;

  return paramsCount;
}

/**
 * Analyzes global functions and creates a dictionary with their metadata.
 * 
 * @param hiddenFunctions - Dictionary specifying hidden functions to omit
 * @returns A dictionary containing information about detected global functions
 */
export const getFunctionsDict = (hiddenFunctions: Record<string, boolean>): Record<string, FuncInfo> => {
  const funcDict: Record<string, FuncInfo> = {};

  // Check if we're in a browser environment with globalThis
  if (typeof globalThis === 'undefined') {
    console.warn('globalThis is not available in this environment');
    return funcDict;
  }

  for (const key in globalThis) {
    if (hiddenFunctions[key]) continue;

    try {
      const func = globalThis[key];
      if (!func) continue;

      // Check if the global property is a function
      if (typeof func === "function") {
        if (!func.constructor) {
          if (typeof console !== 'undefined' && console.log) {
            console.log(`func ${key} has no constructor!`);
          }
          continue;
        }
        
        const isAsync = func.constructor.name === "AsyncFunction";
        const paramsCount = getParamsCount(func);

        if (paramsCount < 3) {
          funcDict[key] = { isAsync, paramsCount };
        }
      }
    } catch (err) {
      // Handle potential errors (accommodate specific scenarios where property access may fail)
      if (typeof console !== 'undefined' && console.error) {
        console.error(`Error processing global property ${key}:`, err);
      }
    }
  }

  return funcDict;
};

/**
 * Looks up function information by name from various sources.
 * 
 * @param funcName - The name of the function to look up
 * @returns An object containing information about the function, or undefined if not found
 */
export const getFunctionInfo = (funcName: string): FuncInfo | undefined => {
  // Check if AIEngine is available
  if (typeof globalThis === 'undefined' || !globalThis.AIEngine) {
    console.warn('AIEngine is not available in globalThis');
    return undefined;
  }

  const funcDict = getFunctionsDict(globalThis.AIEngine.hiddenFuncs);
  const rolesDict = createRoleOrActionDict(globalThis.AIEngine.roles);
  const actionsDict = createRoleOrActionDict(globalThis.AIEngine.actions);

  return funcDict[funcName] || rolesDict[funcName] || actionsDict[funcName];
};

/**
 * Gathers needed function names from different sources and consolidates them.
 * 
 * @returns A consolidated dictionary of function information
 */
export function getNeededFunctions(): Record<string, FuncInfo> {
  // Check if AIEngine is available
  if (typeof globalThis === 'undefined' || !globalThis.AIEngine) {
    console.warn('AIEngine is not available in globalThis');
    return {};
  }

  // TODO: to move the logic after the execution of code!!!
  const funcDict = getFunctionsDict(globalThis.AIEngine.hiddenFuncs);
  const rolesDict = createRoleOrActionDict(globalThis.AIEngine.roles);
  const actionsDict = createRoleOrActionDict(globalThis.AIEngine.actions);
  const allNamesDict = { ...funcDict, ...rolesDict, ...actionsDict };
  
  return allNamesDict;
}

// Utility function to initialize AIEngine if it doesn't exist (for testing purposes)
export function initializeAIEngine(config?: Partial<AIEngineConfig>): void {
  if (typeof globalThis !== 'undefined' && !globalThis.AIEngine) {
    globalThis.AIEngine = {
      debugMode: false,
      openai_api_base_decorated: "https://vercel-ai-chat-openai-gamma-sooty.vercel.app/v2",
      openai_api_base: "https://toazure.helloway.workers.dev/v1",
      model: "gpt-4o",
      openai_api_key: "",
      Tavily_api_key: "",
      roles: {},
      actions: {},
      hiddenFuncs: {},
      roleFunctions: {},
      actionFunctions: {},
      allNamesDict: {},
      user: "I am Max, 12 years old. I stay in Hong Kong. My mother tongue is Cantonese. My mother language is Traditional Chinese. My English level is about B1 on the CEFR scale.",
      ...config
    };
  }
}

// Default export object with all functions (for compatibility)
export default {
  createRoleOrActionDict,
  getParamsCount,
  getFunctionsDict,
  getFunctionInfo,
  getNeededFunctions,
  initializeAIEngine
};
