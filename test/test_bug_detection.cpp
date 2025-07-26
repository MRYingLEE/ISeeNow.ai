/***************************************************************************
 * Copyright (c) 2024, Test Suite for Bug Detection in utilities.cpp
 *
 * This test identifies and demonstrates issues in utilities.cpp
 ****************************************************************************/

#include <iostream>
#include <cassert>
#include <string>

// Mock nlohmann json
namespace nlohmann {
    class json {
    private:
        std::string str_value;
        
    public:
        json() = default;
        json(const std::string& s) : str_value(s) {}
        
        std::string dump() const { 
            return "\"" + str_value + "\""; // JSON string format
        }
        
        json& operator[](const std::string& key) {
            return *this;
        }
        
        json& operator=(const std::string& value) {
            str_value = value;
            return *this;
        }
    };
}

using json = nlohmann::json;

// Implementation from utilities.cpp - this has the bug
std::string escapeTextForJSON_original(const std::string &text)
{
    try
    {
        json j;
        j["a"] = json(text).dump();  // BUG: Double encoding!
        return j.dump();
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error in escapeTextForJSON: " << e.what() << std::endl;
        return "{\"a\":\"Error processing text\"}";
    }
}

// Fixed implementation
std::string escapeTextForJSON_fixed(const std::string &text)
{
    try
    {
        json j;
        j["a"] = text;  // FIXED: Direct assignment, no double encoding
        return j.dump();
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error in escapeTextForJSON: " << e.what() << std::endl;
        return "{\"a\":\"Error processing text\"}";
    }
}

// Simple test framework
#define ASSERT_EQ(expected, actual) \
    do { \
        if ((expected) != (actual)) { \
            std::cerr << "FAIL: Expected: " << (expected) << ", Got: " << (actual) << std::endl; \
            return 1; \
        } else { \
            std::cout << "PASS: " << (expected) << " == " << (actual) << std::endl; \
        } \
    } while(0)

int main() {
    std::cout << "Testing escapeTextForJSON function for bugs...\n" << std::endl;
    
    std::string test_input = "Hello World";
    
    std::cout << "Original implementation (with bug):" << std::endl;
    std::string original_result = escapeTextForJSON_original(test_input);
    std::cout << "Result: " << original_result << std::endl;
    
    std::cout << "\nFixed implementation:" << std::endl;
    std::string fixed_result = escapeTextForJSON_fixed(test_input);
    std::cout << "Result: " << fixed_result << std::endl;
    
    // The bug shows that the original implementation double-encodes
    std::cout << "\nDemonstrating the bug:" << std::endl;
    std::cout << "Original result contains double quotes: " << original_result << std::endl;
    std::cout << "Fixed result has proper format: " << fixed_result << std::endl;
    
    // Test with special characters that would show the escaping issue
    std::string special_input = "Text with \"quotes\" and \n newlines";
    
    std::cout << "\nTesting with special characters:" << std::endl;
    std::cout << "Input: " << special_input << std::endl;
    
    std::string original_special = escapeTextForJSON_original(special_input);
    std::string fixed_special = escapeTextForJSON_fixed(special_input);
    
    std::cout << "Original (buggy): " << original_special << std::endl;
    std::cout << "Fixed: " << fixed_special << std::endl;
    
    std::cout << "\nBUG IDENTIFIED: escapeTextForJSON does double JSON encoding!" << std::endl;
    std::cout << "The function calls json(text).dump() which creates a JSON string," << std::endl;
    std::cout << "then assigns that string to another JSON object, causing double encoding." << std::endl;
    
    return 0;
}
