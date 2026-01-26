#include <iostream>
#include <fstream>
#include <string>
#include <map>
#include <vector>
#include <sstream>
#include <ctime>      
#include <iomanip>   
#include <algorithm> 

struct LoginAttempt {
    std::time_t timestamp;
    std::string user;
    std::string ip;
    bool success;
};

std::time_t parseTimestamp(const std::string& tsStr) {
    std::tm tm = {};
    std::istringstream ss(tsStr);
    ss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
    if (ss.fail()) {
        return 0; 
    }
    return std::mktime(&tm);
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <logfile>\n";
        std::cerr << "Expected log format per line:\n";
        std::cerr << "YYYY-MM-DD HH:MM:SS username ip_address success|fail\n\n";
        return 1;
    }

    std::string logFile = argv[1];
    std::ifstream file(logFile);
    if (!file.is_open()) {
        std::cerr << "Error: cannot open file '" << logFile << "'\n";
        return 1;
    }

    std::map<std::string, std::pair<int, int>> userCounts;  // <user, <success, fail>>
    std::map<std::string, std::pair<int, int>> ipCounts;    // <ip,   <success, fail>>
    std::vector<LoginAttempt> attempts;

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;

        std::istringstream iss(line);
        std::string dateStr, timeStr, user, ip, status;

        if (!(iss >> dateStr >> timeStr >> user >> ip >> status)) {
            std::cerr << "Skipping invalid line: " << line << "\n";
            continue;
        }

        std::string timestampStr = dateStr + " " + timeStr;
        bool success = (status == "success" || status == "SUCCESS" || status == "Success");

        std::time_t ts = parseTimestamp(timestampStr);
        if (ts == 0) {
            std::cerr << "Invalid timestamp in line: " << line << "\n";
            continue;
        }

        if (success) {
            userCounts[user].first++;
            ipCounts[ip].first++;
        } else {
            userCounts[user].second++;
            ipCounts[ip].second++;
        }

        attempts.push_back({ts, user, ip, success});
    }
    file.close();


    std::cout << "\n=== Login Attempts Per User ===\n";
    for (const auto& entry : userCounts) {
        const std::string& user = entry.first;
        const std::pair<int, int>& counts = entry.second;
        std::cout << "User: " << user
                  << "  | Success: " << counts.first
                  << "  | Fail: " << counts.second
                  << "  | Total: " << (counts.first + counts.second) << "\n";
    }

    std::cout << "\n=== Login Attempts Per IP ===\n";
    for (const auto& entry : ipCounts) {
        const std::string& ip = entry.first;
        const std::pair<int, int>& counts = entry.second;
        std::cout << "IP: " << ip
                  << "  | Success: " << counts.first
                  << "  | Fail: " << counts.second
                  << "  | Total: " << (counts.first + counts.second) << "\n";
    }

    std::sort(attempts.begin(), attempts.end(),
        [](const LoginAttempt& a, const LoginAttempt& b) {
            return a.timestamp < b.timestamp;
        });

    std::map<std::string, std::vector<std::time_t>> ipFailTimes;

    for (const auto& att : attempts) {
        if (!att.success) {
            ipFailTimes[att.ip].push_back(att.timestamp);
        }
    }

    const int THRESHOLD = 6;
    const std::time_t WINDOW_SECONDS = 60;

    std::cout << "\n=== Potential Brute-Force Activity ("
              << THRESHOLD << "+ failed attempts in " << WINDOW_SECONDS
              << " seconds per IP) ===\n";

    bool foundAny = false;

    for (const auto& entry : ipFailTimes) {
        const std::string& ip = entry.first;
        const std::vector<std::time_t>& times = entry.second;
        
        if (times.size() < THRESHOLD) continue;

        size_t start = 0;
        for (size_t end = THRESHOLD - 1; end < times.size(); ++end) {
            while (times[end] - times[start] > WINDOW_SECONDS && start < end) {
                ++start;
            }

            size_t count = end - start + 1;
            if (count >= THRESHOLD) {
                char buf[100];
                std::string t1 = std::ctime(&times[start]);
                if (!t1.empty() && t1.back() == '\n') t1.pop_back();
                
                std::string t2 = std::ctime(&times[end]);
                if (!t2.empty() && t2.back() == '\n') t2.pop_back();

                std::cout << "ALERT: IP " << ip
                          << " -> " << count << " failed attempts between "
                          << t1
                          << "   and "
                          << t2 << "\n";
                foundAny = true;
                break;  
            }
        }
    }

    if (!foundAny) {
        std::cout << "(No brute-force patterns detected with current thresholds)\n";
    }

    return 0;
}