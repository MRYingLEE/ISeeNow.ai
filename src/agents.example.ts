/**
 * Example usage of the agents module
 * This demonstrates how to use the TypeScript implementation of agent functions
 */

import agents, {
  createRoleOrActionDict,
  getParamsCount,
  getFunctionsDict,
  getFunctionInfo,
  getNeededFunctions,
  initializeAIEngine,
  type FuncInfo,
  type AIEngineConfig
} from './agents';

// Example: Setting up an AI agent system
class AIAgentManager {
  private config: AIEngineConfig;

  constructor(customConfig?: Partial<AIEngineConfig>) {
    // Initialize the AIEngine with custom configuration
    initializeAIEngine(customConfig);
    this.config = globalThis.AIEngine;
  }

  /**
   * Add a new role to the system
   */
  addRole(name: string, description: string): void {
    this.config.roles[name] = description;
    console.log(`Added role: ${name}`);
  }

  /**
   * Add a new action to the system
   */
  addAction(name: string, description: string): void {
    this.config.actions[name] = description;
    console.log(`Added action: ${name}`);
  }

  /**
   * Analyze a function and get its metadata
   */
  analyzeFunction(func: Function, name: string): FuncInfo {
    const paramsCount = getParamsCount(func);
    const isAsync = func.constructor.name === 'AsyncFunction';
    
    const info: FuncInfo = { isAsync, paramsCount };
    console.log(`Function ${name}: ${JSON.stringify(info)}`);
    return info;
  }

  /**
   * Get all available functions in the system
   */
  getAllFunctions(): Record<string, FuncInfo> {
    return getNeededFunctions();
  }

  /**
   * Find information about a specific function
   */
  findFunction(name: string): FuncInfo | undefined {
    return getFunctionInfo(name);
  }

  /**
   * Get statistics about the agent system
   */
  getStats(): {
    totalFunctions: number;
    asyncFunctions: number;
    roles: number;
    actions: number;
  } {
    const allFunctions = this.getAllFunctions();
    const asyncCount = Object.values(allFunctions).filter(f => f.isAsync).length;
    
    return {
      totalFunctions: Object.keys(allFunctions).length,
      asyncFunctions: asyncCount,
      roles: Object.keys(this.config.roles).length,
      actions: Object.keys(this.config.actions).length
    };
  }
}

// Example usage
async function demonstrateAgentManager() {
  console.log('=== AI Agent Manager Demo ===\n');

  // Create an agent manager
  const manager = new AIAgentManager({
    debugMode: true,
    user: "Demo user for testing the agent system"
  });

  // Add some roles and actions
  manager.addRole('assistant', 'A helpful AI assistant');
  manager.addRole('translator', 'Translates text between languages');
  manager.addAction('summarize', 'Summarizes long text');
  manager.addAction('explain', 'Explains complex concepts');

  // Analyze some functions
  function simpleFunction(text: string): string {
    return text.toUpperCase();
  }

  async function complexFunction(data: any[], options?: object): Promise<string[]> {
    return data.map(item => String(item));
  }

  const lambdaFunction = (x: number, y: number = 10) => x + y;

  console.log('\n=== Function Analysis ===');
  manager.analyzeFunction(simpleFunction, 'simpleFunction');
  manager.analyzeFunction(complexFunction, 'complexFunction');
  manager.analyzeFunction(lambdaFunction, 'lambdaFunction');

  // Find specific functions
  console.log('\n=== Function Lookup ===');
  const assistantInfo = manager.findFunction('assistant');
  console.log('Assistant role info:', assistantInfo);

  const summarizeInfo = manager.findFunction('summarize');
  console.log('Summarize action info:', summarizeInfo);

  // Show system statistics
  console.log('\n=== System Statistics ===');
  const stats = manager.getStats();
  console.log('System stats:', stats);

  // Demonstrate the role/action dictionary creation
  console.log('\n=== Dictionary Creation ===');
  const customRoles = {
    'coder': 'Writes and reviews code',
    'designer': 'Creates visual designs',
    'analyst': 'Analyzes data and trends'
  };
  const roleDict = createRoleOrActionDict(customRoles);
  console.log('Custom roles dictionary:', roleDict);
}

// Run the demonstration
if (typeof window === 'undefined') {
  // Node.js environment
  demonstrateAgentManager().catch(console.error);
} else {
  // Browser environment
  window.addEventListener('DOMContentLoaded', () => {
    demonstrateAgentManager().catch(console.error);
  });
}

export { AIAgentManager };
