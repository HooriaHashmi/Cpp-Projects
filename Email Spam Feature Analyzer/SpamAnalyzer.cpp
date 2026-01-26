#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <map>

// List of common spam keywords to look for
const std::vector<std::string> SPAM_KEYWORDS = {
    "free", "win", "winner", "congratulations", "urgent", 
    "money", "cash", "prize", "click here", "offer", 
    "act now", "limited time", "$$$", "guarantee", "risk-free"
};

struct EmailFeatures {
    int totalEndingCharacters = 0;
    int upperCaseCount = 0;
    int specialCharCount = 0; // !, $
    int spamKeywordCount = 0;
    std::vector<std::string> foundKeywords;
    
    double getUpperCaseRatio() const {
        return totalEndingCharacters > 0 ? (double)upperCaseCount / totalEndingCharacters : 0.0;
    }
};

// Helper to convert string to lowercase for finding keywords
std::string toLower(const std::string& str) {
    std::string lowerStr = str;
    std::transform(lowerStr.begin(), lowerStr.end(), lowerStr.begin(), ::tolower);
    return lowerStr;
}

int countOccurrences(const std::string& text, const std::string& sub) {
    int count = 0;
    size_t pos = text.find(sub, 0);
    while (pos != std::string::npos) {
        count++;
        pos = text.find(sub, pos + sub.length());
    }
    return count;
}

int main() {
    std::string filename = "sample_email.txt";
    std::ifstream file(filename);

    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        return 1;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string content = buffer.str();
    file.close();

    EmailFeatures features;
    
    // 1. Analyze Characters
    for (char c : content) {
        if (!std::isspace(c)) { // Ignore whitespace for ratio calc
            features.totalEndingCharacters++;
            if (std::isupper(c)) {
                features.upperCaseCount++;
            }
        }
        // Count specific suspect special characters anywhere
        if (c == '!' || c == '$') {
            features.specialCharCount++;
        }
    }

    // 2. Analyze Keywords
    std::string lowerContent = toLower(content);
    for (const auto& keyword : SPAM_KEYWORDS) {
        int count = countOccurrences(lowerContent, keyword);
        if (count > 0) {
            features.spamKeywordCount += count;
            features.foundKeywords.push_back(keyword + " (x" + std::to_string(count) + ")");
        }
    }

    // 3. Simple Heuristic Score
    // - 10 points per spam keyword
    // - 5 points per special char like ! or $
    // - 20 points if uppercase ratio > 30%
    int score = 0;
    score += features.spamKeywordCount * 10;
    score += features.specialCharCount * 5;
    if (features.getUpperCaseRatio() > 0.30) {
        score += 20;
    }

    // Output Results
    std::cout << "--- Email Spam Feature Analyzer ---" << std::endl;
    std::cout << "File Analyzed: " << filename << std::endl;
    std::cout << "Total Content Length: " << content.length() << " chars" << std::endl;
    std::cout << "-----------------------------------" << std::endl;
    
    std::cout << "1. Keyword Analysis:" << std::endl;
    if (features.foundKeywords.empty()) {
        std::cout << "   No common spam keywords found." << std::endl;
    } else {
        for (const auto& k : features.foundKeywords) {
            std::cout << "   - Found: " << k << std::endl;
        }
    }
    std::cout << "   Total Keywords Found: " << features.spamKeywordCount << std::endl;

    std::cout << "\n2. Character Statistics:" << std::endl;
    std::cout << "   - Special Characters (!, $): " << features.specialCharCount << std::endl;
    std::cout << "   - Uppercase Ratio: " << (features.getUpperCaseRatio() * 100.0) << "%";
    if (features.getUpperCaseRatio() > 0.30) std::cout << " [HIGH]";
    std::cout << std::endl;

    std::cout << "-----------------------------------" << std::endl;
    std::cout << "SPAM RISK SCORE: " << score << "/100" << std::endl;
    
    if (score >= 50) {
        std::cout << "VERDICT: High probability of SPAM." << std::endl;
    } else if (score >= 20) {
        std::cout << "VERDICT: Suspicious content." << std::endl;
    } else {
        std::cout << "VERDICT: Likely safe." << std::endl;
    }

    return 0;
}
