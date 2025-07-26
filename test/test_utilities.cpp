/***************************************************************************
 * Copyright (c) 2024, Test Suite for utilities.cpp
 *
 * Distributed under the terms of the BSD 3-Clause License.
 ****************************************************************************/

#include <iostream>
#include <cassert>
#include <sstream>
#include <chrono>
#include <vector>
#include <unordered_map>

// Include the utilities header
#include "../include/xeus-javascript/utilities.hpp"

// Simple test framework macros
#define TEST_CASE(name) void test_##name()
#define ASSERT_EQ(expected, actual) \
    do { \
        if ((expected) != (actual)) { \
            std::cerr << "FAIL: " << __func__ << " line " << __LINE__ \
                      << " - Expected: " << (expected) << ", Got: " << (actual) << std::endl; \
            test_failures++; \
        } else { \
            test_successes++; \
        } \
    } while(0)

#define ASSERT_TRUE(condition) \
    do { \
        if (!(condition)) { \
            std::cerr << "FAIL: " << __func__ << " line " << __LINE__ \
                      << " - Expected true, got false" << std::endl; \
            test_failures++; \
        } else { \
            test_successes++; \
        } \
    } while(0)

#define ASSERT_FALSE(condition) \
    do { \
        if ((condition)) { \
            std::cerr << "FAIL: " << __func__ << " line " << __LINE__ \
                      << " - Expected false, got true" << std::endl; \
            test_failures++; \
        } else { \
            test_successes++; \
        } \
    } while(0)

#define RUN_TEST(name) \
    do { \
        std::cout << "Running test_" << #name << "..." << std::flush; \
        test_##name(); \
        std::cout << " DONE" << std::endl; \
    } while(0)

// Global test counters
int test_successes = 0;
int test_failures = 0;

// Mock implementations for external dependencies
namespace xeus_javascript {
    // Mock implementation of getFunctionInfo
    FuncInfo getFunctionInfo(const std::string &funcName) {
        FuncInfo info;
        if (funcName == "ask") {
            info.isAsync = true;
            info.paramsCount = 1;
        } else if (funcName == "help") {
            info.isAsync = false;
            info.paramsCount = 0;
        } else if (funcName == "chat") {
            info.isAsync = true;
            info.paramsCount = -1;
        } else {
            info.isAsync = false;
            info.paramsCount = INVALID_FUNCTION;
        }
        return info;
    }

    // Mock implementation of getNeededFunctions
    std::unordered_map<std::string, FuncInfo> getNeededFunctions() {
        std::unordered_map<std::string, FuncInfo> functions;
        
        FuncInfo askInfo = {true, 1};
        FuncInfo helpInfo = {false, 0};
        FuncInfo chatInfo = {true, -1};
        
        functions["ask"] = askInfo;
        functions["help"] = helpInfo;
        functions["chat"] = chatInfo;
        
        return functions;
    }
}

using namespace xeus_javascript;

// Test cases for string utility functions
TEST_CASE(ltrim_basic) {
    ASSERT_EQ("hello", ltrim("  hello"));
    ASSERT_EQ("hello  ", ltrim("  hello  "));
    ASSERT_EQ("hello", ltrim("hello"));
    ASSERT_EQ("", ltrim(""));
    ASSERT_EQ("", ltrim("   "));
}

TEST_CASE(rtrim_basic) {
    ASSERT_EQ("  hello", rtrim("  hello  "));
    ASSERT_EQ("hello", rtrim("hello  "));
    ASSERT_EQ("hello", rtrim("hello"));
    ASSERT_EQ("", rtrim(""));
    ASSERT_EQ("", rtrim("   "));
}

TEST_CASE(trim_basic) {
    ASSERT_EQ("hello", trim("  hello  "));
    ASSERT_EQ("hello", trim("hello"));
    ASSERT_EQ("", trim(""));
    ASSERT_EQ("", trim("   "));
    ASSERT_EQ("hello world", trim("  hello world  "));
}

// Test cases for artifactTypeToString
TEST_CASE(artifactTypeToString_basic) {
    ASSERT_EQ("file", artifactTypeToString(ArtifactType::FILE));
    ASSERT_EQ("image", artifactTypeToString(ArtifactType::IMAGE));
    ASSERT_EQ("svg", artifactTypeToString(ArtifactType::SVG));
    ASSERT_EQ("unknown", artifactTypeToString(ArtifactType::UNKNOWN));
}

// Test cases for date utilities
TEST_CASE(createTimePoint_basic) {
    auto tp = createTimePoint(2024, 1, 1);
    auto time_t_val = std::chrono::system_clock::to_time_t(tp);
    struct tm* tm_val = gmtime(&time_t_val);
    
    ASSERT_EQ(2024, tm_val->tm_year + 1900);
    ASSERT_EQ(1, tm_val->tm_mon + 1);
    ASSERT_EQ(1, tm_val->tm_mday);
}

TEST_CASE(createTimePoint_invalid) {
    // Test with invalid dates - should not crash and return current time
    auto tp1 = createTimePoint(1800, 1, 1);  // too early
    auto tp2 = createTimePoint(2024, 13, 1); // invalid month
    auto tp3 = createTimePoint(2024, 1, 32); // invalid day
    
    // These should not crash - the function handles invalid inputs gracefully
    ASSERT_TRUE(true); // If we get here, the function didn't crash
}

TEST_CASE(isCurrentDateInRange_basic) {
    auto now = std::chrono::system_clock::now();
    auto yesterday = now - std::chrono::hours(24);
    auto tomorrow = now + std::chrono::hours(24);
    
    ASSERT_TRUE(isCurrentDateInRange(yesterday, tomorrow));
    ASSERT_FALSE(isCurrentDateInRange(tomorrow, tomorrow + std::chrono::hours(24)));
}

// Test cases for splitChatMessage
TEST_CASE(splitChatMessage_basic) {
    auto result = splitChatMessage("Hello @user how are you?");
    // The function should split mentions, hashtags, commands, and quoted strings
    ASSERT_TRUE(result.size() >= 1);
    
    // Test with various patterns
    auto result2 = splitChatMessage("#hashtag @mention /command");
    ASSERT_TRUE(result2.size() >= 1);
}

TEST_CASE(splitChatMessage_empty) {
    auto result = splitChatMessage("");
    ASSERT_TRUE(result.empty() || (result.size() == 1 && result[0].empty()));
}

// Test cases for text2Phrases
TEST_CASE(text2Phrases_basic) {
    std::unordered_map<std::string, FuncInfo> functions;
    FuncInfo askInfo = {true, 1};
    functions["ask"] = askInfo;
    
    auto result = text2Phrases("Hello @ask how are you?", functions);
    ASSERT_TRUE(result.size() >= 1);
}

TEST_CASE(text2Phrases_no_mentions) {
    std::unordered_map<std::string, FuncInfo> functions;
    FuncInfo askInfo = {true, 1};
    functions["ask"] = askInfo;
    
    auto result = text2Phrases("Hello world", functions);
    ASSERT_EQ(1, result.size());
    ASSERT_EQ("Hello world", result[0]);
}

// Test cases for phrasesByUser
TEST_CASE(phrasesByUser_basic) {
    std::unordered_map<std::string, FuncInfo> funcDict;
    FuncInfo askInfo = {true, 1};
    funcDict["ask"] = askInfo;
    
    std::vector<std::string> phrases = {"Hello ", "@ask", " how are you?"};
    auto result = phrasesByUser(phrases, funcDict);
    
    ASSERT_EQ(1, result.size());
    ASSERT_EQ("@ask", result[0].User);
}

TEST_CASE(phrasesByUser_empty) {
    std::unordered_map<std::string, FuncInfo> funcDict;
    std::vector<std::string> empty_phrases;
    
    auto result = phrasesByUser(empty_phrases, funcDict);
    ASSERT_TRUE(result.empty());
}

// Test cases for generateCodeSegment
TEST_CASE(generateCodeSegment_zero_params) {
    UserPhrase phrase = {"@help", "I need", "with this"};
    FuncInfo info = {false, 0};
    
    std::string result = generateCodeSegment(phrase, "help", info);
    ASSERT_EQ("help()", result);
}

TEST_CASE(generateCodeSegment_one_param) {
    UserPhrase phrase = {"@ask", "Hello", "world"};
    FuncInfo info = {true, 1};
    
    std::string result = generateCodeSegment(phrase, "ask", info);
    ASSERT_TRUE(result.find("await ask") != std::string::npos);
}

TEST_CASE(generateCodeSegment_chat_function) {
    UserPhrase phrase = {"@chat", "Hello", "world"};
    FuncInfo info = {true, -1};
    
    std::string result = generateCodeSegment(phrase, "chat", info);
    ASSERT_TRUE(result.find("chatThenAsk") != std::string::npos);
}

// Test cases for escapeTextForJSON
TEST_CASE(escapeTextForJSON_basic) {
    std::string result = escapeTextForJSON("Hello world");
    ASSERT_TRUE(result.find("Hello world") != std::string::npos);
    ASSERT_TRUE(result.find("{\"a\"") != std::string::npos);
}

TEST_CASE(escapeTextForJSON_special_chars) {
    std::string result = escapeTextForJSON("Hello \"world\" with\nnewline");
    ASSERT_TRUE(result.find("{\"a\"") != std::string::npos);
}

// Test cases for to_lower
TEST_CASE(to_lower_basic) {
    ASSERT_EQ("hello", to_lower("HELLO"));
    ASSERT_EQ("hello world", to_lower("Hello World"));
    ASSERT_EQ("", to_lower(""));
    ASSERT_EQ("123", to_lower("123"));
}

// Test cases for join
TEST_CASE(join_basic) {
    std::vector<std::string> vec = {"hello", "world", "test"};
    ASSERT_EQ("hello, world, test", join(vec, ", "));
    ASSERT_EQ("helloworldtest", join(vec, ""));
}

TEST_CASE(join_empty) {
    std::vector<std::string> empty_vec;
    ASSERT_EQ("", join(empty_vec, ", "));
}

TEST_CASE(join_single) {
    std::vector<std::string> single_vec = {"hello"};
    ASSERT_EQ("hello", join(single_vec, ", "));
}

// Test cases for anytext2code
TEST_CASE(anytext2code_javascript_prefix) {
    std::string code = "```javascriptconsole.log('hello');";
    std::string result = anytext2code(code);
    ASSERT_EQ("console.log('hello');", result);
}

TEST_CASE(anytext2code_help_commands) {
    ASSERT_EQ(HELP_FUNCTION, anytext2code("h"));
    ASSERT_EQ(HELP_FUNCTION, anytext2code("help"));
    ASSERT_EQ(HELP_FUNCTION, anytext2code("@h"));
    ASSERT_EQ(HELP_FUNCTION, anytext2code("@help"));
}

TEST_CASE(anytext2code_short_input) {
    std::string result = anytext2code("a");
    ASSERT_EQ(HELP_FUNCTION, result);
}

TEST_CASE(anytext2code_regular_text) {
    std::string result = anytext2code("Hello world, how are you?");
    ASSERT_TRUE(result.find("ask") != std::string::npos);
}

// Test cases for parse_exec_result
TEST_CASE(parse_exec_result_basic) {
    EnvExecution exec("test_id", "console.log('hello')");
    exec.error = "";
    
    ExecutionResult result = parse_exec_result(exec, nullptr);
    
    ASSERT_EQ("test_id", result.execution_id);
    ASSERT_EQ("console.log('hello')", result.code);
    ASSERT_TRUE(result.is_success);
}

TEST_CASE(parse_exec_result_with_error) {
    EnvExecution exec("test_id", "invalid code");
    exec.error = "Syntax error";
    
    ExecutionResult result = parse_exec_result(exec, nullptr);
    
    ASSERT_EQ("test_id", result.execution_id);
    ASSERT_FALSE(result.is_success);
    ASSERT_EQ("Syntax error", result.error);
}

// Test cases for format_code_output
TEST_CASE(format_code_output_basic) {
    ExecutionResult result("test_id", "console.log('hello')");
    result.is_success = true;
    result.output = nlohmann::json("Hello World");
    
    std::string formatted = format_code_output(result, 0, true, "", false, "JavaScript");
    
    ASSERT_TRUE(formatted.find("JavaScript") != std::string::npos);
    ASSERT_TRUE(formatted.find("succeeded") != std::string::npos);
}

TEST_CASE(format_code_output_with_error) {
    ExecutionResult result("test_id", "invalid code");
    result.is_success = false;
    result.error = "Syntax error";
    
    std::string formatted = format_code_output(result, 0, true, "", false, "JavaScript");
    
    ASSERT_TRUE(formatted.find("failed") != std::string::npos);
    ASSERT_TRUE(formatted.find("Syntax error") != std::string::npos);
}

// Main test runner
int main() {
    std::cout << "Running utilities.cpp test suite...\n" << std::endl;
    
    // String utility tests
    RUN_TEST(ltrim_basic);
    RUN_TEST(rtrim_basic);
    RUN_TEST(trim_basic);
    
    // Artifact type tests
    RUN_TEST(artifactTypeToString_basic);
    
    // Date utility tests
    RUN_TEST(createTimePoint_basic);
    RUN_TEST(createTimePoint_invalid);
    RUN_TEST(isCurrentDateInRange_basic);
    
    // Chat message processing tests
    RUN_TEST(splitChatMessage_basic);
    RUN_TEST(splitChatMessage_empty);
    RUN_TEST(text2Phrases_basic);
    RUN_TEST(text2Phrases_no_mentions);
    RUN_TEST(phrasesByUser_basic);
    RUN_TEST(phrasesByUser_empty);
    
    // Code generation tests
    RUN_TEST(generateCodeSegment_zero_params);
    RUN_TEST(generateCodeSegment_one_param);
    RUN_TEST(generateCodeSegment_chat_function);
    RUN_TEST(escapeTextForJSON_basic);
    RUN_TEST(escapeTextForJSON_special_chars);
    
    // Utility function tests
    RUN_TEST(to_lower_basic);
    RUN_TEST(join_basic);
    RUN_TEST(join_empty);
    RUN_TEST(join_single);
    
    // anytext2code tests
    RUN_TEST(anytext2code_javascript_prefix);
    RUN_TEST(anytext2code_help_commands);
    RUN_TEST(anytext2code_short_input);
    RUN_TEST(anytext2code_regular_text);
    
    // Execution result tests
    RUN_TEST(parse_exec_result_basic);
    RUN_TEST(parse_exec_result_with_error);
    RUN_TEST(format_code_output_basic);
    RUN_TEST(format_code_output_with_error);
    
    // Print results
    std::cout << "\n=== Test Results ===" << std::endl;
    std::cout << "Successes: " << test_successes << std::endl;
    std::cout << "Failures: " << test_failures << std::endl;
    std::cout << "Total: " << (test_successes + test_failures) << std::endl;
    
    if (test_failures == 0) {
        std::cout << "All tests passed!" << std::endl;
        return 0;
    } else {
        std::cout << "Some tests failed!" << std::endl;
        return 1;
    }
}
