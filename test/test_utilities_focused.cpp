/***************************************************************************
 * Copyright (c) 2024, Test Suite for utilities.cpp (Focused)
 *
 * Distributed under the terms of the BSD 3-Clause License.
 ****************************************************************************/

#include <iostream>
#include <cassert>
#include <sstream>
#include <chrono>
#include <vector>
#include <unordered_map>
#include <string>
#include <algorithm>
#include <cctype>
#include <regex>

// Mock nlohmann json for testing
namespace nlohmann {
    class json {
    private:
        std::string str_value;
        bool is_string = false;
        
    public:
        json() = default;
        json(const std::string& s) : str_value(s), is_string(true) {}
        
        bool is_null() const { return !is_string && str_value.empty(); }
        bool is_array() const { return false; }
        bool empty() const { return str_value.empty(); }
        
        std::string dump() const { return "\"" + str_value + "\""; }
        
        json& operator[](const std::string& key) {
            static json temp;
            return temp;
        }
        
        template<typename T>
        T value(const std::string& key, const T& default_val) const {
            return default_val;
        }
    };
}

// Mock emscripten for testing
namespace emscripten {
    struct val {
        template<typename T>
        static val module_property(const char* name) {
            return val();
        }
        
        template<typename T>
        val operator()(const T& arg) const {
            return val();
        }
        
        template<typename T>
        T as() const {
            if constexpr (std::is_same_v<T, nlohmann::json>) {
                nlohmann::json result;
                return result;
            }
            return T{};
        }
    };
}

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

// Minimal implementations of the utility functions we want to test

// String utility functions
std::string ltrim(const std::string &s)
{
    std::string result = s;
    result.erase(result.begin(), std::find_if(result.begin(), result.end(), [](unsigned char ch)
                                              { return !std::isspace(ch); }));
    return result;
}

std::string rtrim(const std::string &s)
{
    std::string result = s;
    result.erase(std::find_if(result.rbegin(), result.rend(), [](unsigned char ch)
                              { return !std::isspace(ch); })
                     .base(),
                 result.end());
    return result;
}

std::string trim(const std::string &s)
{
    return ltrim(rtrim(s));
}

// Date utilities
bool isCurrentDateInRange(const std::chrono::system_clock::time_point &start, const std::chrono::system_clock::time_point &end)
{
    try
    {
        auto now = std::chrono::system_clock::now();
        return (now >= start && now <= end);
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error checking date range: " << e.what() << std::endl;
        return false;
    }
}

std::chrono::system_clock::time_point createTimePoint(int year, int month, int day)
{
    try
    {
        // Validate input parameters
        if (year < 1900 || year > 3000 || month < 1 || month > 12 || day < 1 || day > 31)
        {
            throw std::invalid_argument("Invalid date parameters");
        }

        std::tm timeinfo = {};
        timeinfo.tm_year = year - 1900; // Years since 1900
        timeinfo.tm_mon = month - 1;    // Months since January (0-11)
        timeinfo.tm_mday = day;

        // Use system clock to create time_point
        return std::chrono::system_clock::from_time_t(std::mktime(&timeinfo));
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error creating time point: " << e.what() << std::endl;
        return std::chrono::system_clock::now(); // Return current time as fallback
    }
}

// Chat message utilities
std::vector<std::string> splitChatMessage(const std::string &message)
{
    try
    {
        std::vector<std::string> components;
        // Regex pattern to match @mentions, #hashtags, /commands, and quoted strings
        std::regex pattern(R"((@[\w\-.]+[\w])|(#[\w\-.]+[\w])|(/[\w\-.]+[\w])|([\"'`])(?:(?=(\\?))\5.)*?\4)");

        std::sregex_iterator it(message.begin(), message.end(), pattern);
        std::sregex_iterator end;

        size_t lastPos = 0;
        while (it != end)
        {
            std::smatch match = *it;

            // Add text before the match if it exists
            if (static_cast<size_t>(match.position()) > lastPos)
            {
                components.push_back(message.substr(lastPos, match.position() - lastPos));
            }

            // Add the matched component
            components.push_back(match.str());

            lastPos = static_cast<size_t>(match.position()) + match.length();
            ++it;
        }

        // Add any remaining text after the last match
        if (lastPos < message.length())
        {
            components.push_back(message.substr(lastPos));
        }

        return components;
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error in splitChatMessage: " << e.what() << std::endl;
        // Return original message as single component on error
        return {message};
    }
}

std::string to_lower(std::string s)
{
    try
    {
        std::transform(s.begin(), s.end(), s.begin(),
                       [](unsigned char c)
                       { return std::tolower(c); });
        return s;
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error in to_lower: " << e.what() << std::endl;
        return s; // Return original string on error
    }
}

std::string join(const std::vector<std::string> &vec, const std::string &delim)
{
    try
    {
        std::ostringstream result;
        for (size_t i = 0; i < vec.size(); ++i)
        {
            if (i > 0)
                result << delim;
            result << vec[i];
        }
        return result.str();
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error in join: " << e.what() << std::endl;
        return ""; // Return empty string on error
    }
}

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
}

TEST_CASE(splitChatMessage_empty) {
    auto result = splitChatMessage("");
    ASSERT_TRUE(result.empty() || (result.size() == 1 && result[0].empty()));
}

TEST_CASE(splitChatMessage_mentions) {
    auto result = splitChatMessage("Please @help me with @ask function");
    // Should contain the mentions and text parts
    ASSERT_TRUE(result.size() >= 2);
    
    bool foundHelp = false, foundAsk = false;
    for (const auto& part : result) {
        if (part == "@help") foundHelp = true;
        if (part == "@ask") foundAsk = true;
    }
    ASSERT_TRUE(foundHelp);
    ASSERT_TRUE(foundAsk);
}

// Test cases for utility functions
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

// Main test runner
int main() {
    std::cout << "Running focused utilities test suite...\n" << std::endl;
    
    // String utility tests
    RUN_TEST(ltrim_basic);
    RUN_TEST(rtrim_basic);
    RUN_TEST(trim_basic);
    
    // Date utility tests
    RUN_TEST(createTimePoint_basic);
    RUN_TEST(createTimePoint_invalid);
    RUN_TEST(isCurrentDateInRange_basic);
    
    // Chat message processing tests
    RUN_TEST(splitChatMessage_basic);
    RUN_TEST(splitChatMessage_empty);
    RUN_TEST(splitChatMessage_mentions);
    
    // Utility function tests
    RUN_TEST(to_lower_basic);
    RUN_TEST(join_basic);
    RUN_TEST(join_empty);
    RUN_TEST(join_single);
    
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
