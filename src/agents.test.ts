/**
 * Test file for agents.ts
 * This file contains basic tests to verify the TypeScript implementation
 */

import {
  createRoleOrActionDict,
  getParamsCount,
  getFunctionsDict,
  getFunctionInfo,
  getNeededFunctions,
  initializeAIEngine,
  type FuncInfo,
  type AIEngineConfig
} from './agents';

// Test function examples
function testFunction1(a: string): void {}
function testFunction2(a: string, b: number): boolean { return true; }
async function testAsyncFunction(param: any): Promise<void> {}
const arrowFunction = (x: number, y: string) => x + y.length;
const arrowFunctionWithDefaults = (x: number = 5, y?: string) => x;

// Test createRoleOrActionDict
console.log('Testing createRoleOrActionDict...');
const testDict = { role1: 'description1', role2: 'description2' };
const roleDict = createRoleOrActionDict(testDict);
console.log('Role dict:', roleDict);
console.log('Expected: { role1: { isAsync: true, paramsCount: -1 }, role2: { isAsync: true, paramsCount: -1 } }');

// Test getParamsCount
console.log('\nTesting getParamsCount...');
console.log('testFunction1 params:', getParamsCount(testFunction1)); // Should be 1
console.log('testFunction2 params:', getParamsCount(testFunction2)); // Should be 2
console.log('testAsyncFunction params:', getParamsCount(testAsyncFunction)); // Should be 1
console.log('arrowFunction params:', getParamsCount(arrowFunction)); // Should be 2
console.log('arrowFunctionWithDefaults params:', getParamsCount(arrowFunctionWithDefaults)); // Should be 1 (x without default)

// Initialize AIEngine for testing
console.log('\nInitializing AIEngine...');
initializeAIEngine({
  roles: { testRole: 'A test role' },
  actions: { testAction: 'A test action' },
  hiddenFuncs: { shouldBeHidden: true }
});

// Test getFunctionInfo (this would work better in a browser environment with globalThis)
console.log('\nTesting getFunctionInfo...');
const funcInfo = getFunctionInfo('testRole');
console.log('Function info for testRole:', funcInfo);

// Test getNeededFunctions
console.log('\nTesting getNeededFunctions...');
const neededFunctions = getNeededFunctions();
console.log('Needed functions count:', Object.keys(neededFunctions).length);
console.log('Sample entries:', Object.keys(neededFunctions).slice(0, 5));

console.log('\nAll tests completed!');
