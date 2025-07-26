# Agents TypeScript Module

This module provides TypeScript implementations of agent-related functions originally found in `post.js`. It includes functions for analyzing and managing AI agent functions, roles, and actions in the ISeeNow.ai system.

## Files

- `agents.ts` - Main TypeScript implementation
- `agents.test.ts` - Basic tests for the implementation
- `agents.example.ts` - Comprehensive usage example with AIAgentManager class

## Types

### FuncInfo
```typescript
interface FuncInfo {
  isAsync: boolean;      // Indicates if the function is asynchronous
  paramsCount: number;   // The number of parameters the function accepts
}
```

### AIEngineConfig
```typescript
interface AIEngineConfig {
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
```

## Functions

### createRoleOrActionDict(dict)
Creates a dictionary where each key is associated with a FuncInfo object for roles or actions.

**Parameters:**
- `dict: Record<string, any>` - Input dictionary with function names/identifiers

**Returns:**
- `Record<string, FuncInfo>` - Dictionary with FuncInfo objects

### getParamsCount(func)
Analyzes a function and returns the number of parameters it accepts (excluding default parameters and spread operators).

**Parameters:**
- `func: Function` - The function to analyze

**Returns:**
- `number` - Parameter count

### getFunctionsDict(hiddenFunctions)
Analyzes global functions and creates a dictionary with their metadata.

**Parameters:**
- `hiddenFunctions: Record<string, boolean>` - Functions to exclude from analysis

**Returns:**
- `Record<string, FuncInfo>` - Dictionary of function information

### getFunctionInfo(funcName)
Looks up function information by name from various sources (functions, roles, actions).

**Parameters:**
- `funcName: string` - Name of the function to look up

**Returns:**
- `FuncInfo | undefined` - Function information or undefined if not found

### getNeededFunctions()
Gathers and consolidates function information from all sources.

**Returns:**
- `Record<string, FuncInfo>` - Consolidated function information

### initializeAIEngine(config?)
Utility function to initialize the global AIEngine if it doesn't exist.

**Parameters:**
- `config?: Partial<AIEngineConfig>` - Optional configuration overrides

## Usage

### Basic Usage
```typescript
import { getParamsCount, getFunctionInfo, createRoleOrActionDict } from './agents';

// Analyze a function
function myFunction(a: string, b: number): void {}
const paramCount = getParamsCount(myFunction); // Returns 2

// Create role dictionary
const roles = { assistant: 'Helpful AI', translator: 'Language translator' };
const roleDict = createRoleOrActionDict(roles);

// Look up function info
const info = getFunctionInfo('assistant');
```

### Advanced Usage with AIAgentManager
```typescript
import { AIAgentManager } from './agents.example';

const manager = new AIAgentManager({
  debugMode: true,
  user: "Custom user configuration"
});

manager.addRole('coder', 'Writes and reviews code');
manager.addAction('debug', 'Helps debug code issues');

const stats = manager.getStats();
console.log(`System has ${stats.totalFunctions} functions`);
```

## Environment Compatibility

The module is designed to work in both browser and Node.js environments:

- **Browser**: Uses `globalThis` to access global functions and the AIEngine
- **Node.js**: Includes fallbacks and warning messages when browser-specific features aren't available

## Migration from JavaScript

This TypeScript implementation maintains compatibility with the original JavaScript functions while adding:

- Strong typing with TypeScript interfaces
- Better error handling and environment detection
- Comprehensive documentation and examples
- Modular design for easier testing and maintenance

## Testing

Run the test file to verify functionality:

```bash
# If using ts-node
npx ts-node src/agents.test.ts

# Or compile and run
npx tsc src/agents.test.ts && node src/agents.test.js
```

Run the example to see a comprehensive demonstration:

```bash
npx ts-node src/agents.example.ts
```
