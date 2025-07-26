/***************************************************************************
 * Copyright (c) 2024, Test Suite for phrasesByUser function edge cases
 ****************************************************************************/

#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <cctype>

struct FuncInfo {
    bool isAsync;
    int paramsCount;
};

struct UserPhrase {
    std::string User;
    std::string Pre_text;
    std::string Post_text;
};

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

// Original implementation from utilities.cpp
std::vector<UserPhrase> phrasesByUser_original(const std::vector<std::string> &phrases, const std::unordered_map<std::string, FuncInfo> &funcDict)
{
    try
    {
        // Build set of valid user mentions
        std::unordered_set<std::string> userSet;
        for (const auto &entry : funcDict)
        {
            userSet.insert("@" + entry.first);
        }

        if (phrases.empty())
        {
            return {};
        }

        std::vector<std::string> preTextList(phrases.size());
        std::vector<std::string> postTextList(phrases.size());

        // Build preTextList - accumulate text before each user mention
        for (size_t i = 0; i < phrases.size(); ++i)
        {
            if (userSet.find(phrases[i]) != userSet.end())
            {
                preTextList[i] = i > 0 ? preTextList[i - 1] : "";
            }
            else
            {
                preTextList[i] = (i > 0 ? preTextList[i - 1] + " " : "") + phrases[i];
            }
        }

        // Build postTextList in reverse order - accumulate text after each user mention
        for (int i = static_cast<int>(phrases.size()) - 1; i >= 0; --i)
        {
            if (i == static_cast<int>(phrases.size()) - 1)
            {
                postTextList[i] = "";
            }
            else
            {
                std::string nxt = userSet.find(phrases[i + 1]) != userSet.end() ? "" : phrases[i + 1];
                postTextList[i] = nxt + " " + postTextList[i + 1];  // POTENTIAL BUG: Extra spaces
            }
        }

        // Extract user phrases with their context
        std::vector<UserPhrase> result;
        for (size_t i = 0; i < phrases.size(); ++i)
        {
            if (userSet.find(phrases[i]) != userSet.end())
            {
                result.push_back({trim(phrases[i]), trim(preTextList[i]), trim(postTextList[i])});
            }
        }

        return result;
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error in phrasesByUser: " << e.what() << std::endl;
        return {};
    }
}

// Improved implementation
std::vector<UserPhrase> phrasesByUser_improved(const std::vector<std::string> &phrases, const std::unordered_map<std::string, FuncInfo> &funcDict)
{
    try
    {
        // Build set of valid user mentions
        std::unordered_set<std::string> userSet;
        for (const auto &entry : funcDict)
        {
            userSet.insert("@" + entry.first);
        }

        if (phrases.empty())
        {
            return {};
        }

        std::vector<std::string> preTextList(phrases.size());
        std::vector<std::string> postTextList(phrases.size());

        // Build preTextList - accumulate text before each user mention
        for (size_t i = 0; i < phrases.size(); ++i)
        {
            if (userSet.find(phrases[i]) != userSet.end())
            {
                preTextList[i] = i > 0 ? preTextList[i - 1] : "";
            }
            else
            {
                preTextList[i] = (i > 0 && !preTextList[i - 1].empty() ? preTextList[i - 1] + " " : "") + phrases[i];
            }
        }

        // Build postTextList in reverse order - accumulate text after each user mention
        for (int i = static_cast<int>(phrases.size()) - 1; i >= 0; --i)
        {
            if (i == static_cast<int>(phrases.size()) - 1)
            {
                postTextList[i] = "";
            }
            else
            {
                std::string nxt = userSet.find(phrases[i + 1]) != userSet.end() ? "" : phrases[i + 1];
                if (!nxt.empty() && !postTextList[i + 1].empty()) {
                    postTextList[i] = nxt + " " + postTextList[i + 1];
                } else if (!nxt.empty()) {
                    postTextList[i] = nxt;
                } else {
                    postTextList[i] = postTextList[i + 1];
                }
            }
        }

        // Extract user phrases with their context
        std::vector<UserPhrase> result;
        for (size_t i = 0; i < phrases.size(); ++i)
        {
            if (userSet.find(phrases[i]) != userSet.end())
            {
                result.push_back({trim(phrases[i]), trim(preTextList[i]), trim(postTextList[i])});
            }
        }

        return result;
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error in phrasesByUser: " << e.what() << std::endl;
        return {};
    }
}

void print_user_phrases(const std::vector<UserPhrase>& phrases, const std::string& label) {
    std::cout << "\n" << label << ":" << std::endl;
    for (const auto& phrase : phrases) {
        std::cout << "  User: '" << phrase.User << "'" << std::endl;
        std::cout << "  Pre: '" << phrase.Pre_text << "'" << std::endl;
        std::cout << "  Post: '" << phrase.Post_text << "'" << std::endl;
        std::cout << "  ---" << std::endl;
    }
}

int main() {
    std::cout << "Testing phrasesByUser function for edge cases...\n" << std::endl;
    
    // Set up test data
    std::unordered_map<std::string, FuncInfo> funcDict;
    funcDict["ask"] = {true, 1};
    funcDict["help"] = {false, 0};
    
    // Test case 1: Multiple user mentions with text in between
    std::vector<std::string> test_phrases1 = {"Hello ", "@ask", " about ", "@help", " please"};
    
    std::cout << "Test Case 1: Multiple mentions with text" << std::endl;
    std::cout << "Input phrases: ";
    for (const auto& phrase : test_phrases1) {
        std::cout << "'" << phrase << "' ";
    }
    std::cout << std::endl;
    
    auto result1_orig = phrasesByUser_original(test_phrases1, funcDict);
    auto result1_improved = phrasesByUser_improved(test_phrases1, funcDict);
    
    print_user_phrases(result1_orig, "Original implementation");
    print_user_phrases(result1_improved, "Improved implementation");
    
    // Test case 2: Edge case with empty strings
    std::vector<std::string> test_phrases2 = {"", "@ask", "", "test", ""};
    
    std::cout << "\nTest Case 2: With empty strings" << std::endl;
    std::cout << "Input phrases: ";
    for (const auto& phrase : test_phrases2) {
        std::cout << "'" << phrase << "' ";
    }
    std::cout << std::endl;
    
    auto result2_orig = phrasesByUser_original(test_phrases2, funcDict);
    auto result2_improved = phrasesByUser_improved(test_phrases2, funcDict);
    
    print_user_phrases(result2_orig, "Original implementation");
    print_user_phrases(result2_improved, "Improved implementation");
    
    // Test case 3: Sequential mentions
    std::vector<std::string> test_phrases3 = {"Please ", "@ask", "@help", " me"};
    
    std::cout << "\nTest Case 3: Sequential mentions" << std::endl;
    std::cout << "Input phrases: ";
    for (const auto& phrase : test_phrases3) {
        std::cout << "'" << phrase << "' ";
    }
    std::cout << std::endl;
    
    auto result3_orig = phrasesByUser_original(test_phrases3, funcDict);
    auto result3_improved = phrasesByUser_improved(test_phrases3, funcDict);
    
    print_user_phrases(result3_orig, "Original implementation");
    print_user_phrases(result3_improved, "Improved implementation");
    
    std::cout << "\nANALYSIS:" << std::endl;
    std::cout << "The original implementation may create extra spaces in post-text" << std::endl;
    std::cout << "when concatenating empty strings or when user mentions are sequential." << std::endl;
    std::cout << "The trim() function helps but could be avoided with better logic." << std::endl;
    
    return 0;
}
