#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <iomanip>

struct LogEntry {
    std::string timestamp;
    double cpuUsage;
    int memoryUsage;
};

// Function to calculate mean
double calculateMean(const std::vector<double>& data) {
    if (data.empty()) return 0.0;
    double sum = 0.0;
    for (double val : data) {
        sum += val;
    }
    return sum / data.size();
}

// Function to calculate standard deviation
double calculateStdDev(const std::vector<double>& data, double mean) {
    if (data.size() <= 1) return 0.0;
    double sumSqDiff = 0.0;
    for (double val : data) {
        sumSqDiff += (val - mean) * (val - mean);
    }
    return std::sqrt(sumSqDiff / data.size());
}

int main() {
    std::string filename = "resource_logs.txt";
    std::ifstream file(filename);

    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        return 1;
    }

    std::vector<LogEntry> logs;
    std::string line;
    
    // Skip header line
    std::getline(file, line);

    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string segment;
        LogEntry entry;

        // Parse Timestamp
        if (std::getline(ss, segment, ',')) {
            entry.timestamp = segment;
        }

        // Parse CPU
        if (std::getline(ss, segment, ',')) {
            try {
                entry.cpuUsage = std::stod(segment);
            } catch (...) {
                continue; // Skip malformed lines
            }
        }

        // Parse Memory
        if (std::getline(ss, segment, ',')) {
            try {
                entry.memoryUsage = std::stoi(segment);
            } catch (...) {
                continue; 
            }
        }
        
        logs.push_back(entry);
    }

    file.close();

    if (logs.empty()) {
        std::cout << "No data found to analyze." << std::endl;
        return 0;
    }

    // Prepare data vectors for analysis
    std::vector<double> cpuValues;
    std::vector<double> memValues;
    for (const auto& log : logs) {
        cpuValues.push_back(log.cpuUsage);
        memValues.push_back(static_cast<double>(log.memoryUsage));
    }

    // Calculate Stats
    double cpuMean = calculateMean(cpuValues);
    double cpuStdDev = calculateStdDev(cpuValues, cpuMean);
    double memMean = calculateMean(memValues);
    double memStdDev = calculateStdDev(memValues, memMean);

    // Z-Score Threshold (e.g., 2.0 means 2 standard deviations away)
    const double THRESHOLD = 2.0;

    std::cout << "--- System Resource Abuse Analysis ---" << std::endl;
    std::cout << "Analyzed " << logs.size() << " log entries." << std::endl;
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "CPU Stats: Mean=" << cpuMean << "%, StdDev=" << cpuStdDev << std::endl;
    std::cout << "Mem Stats: Mean=" << memMean << "MB, StdDev=" << memStdDev << std::endl;
    std::cout << "--------------------------------------" << std::endl;
    std::cout << "[Potential Spikes Detected]" << std::endl;

    bool spikeFound = false;
    for (const auto& log : logs) {
        bool cpuSpike = (log.cpuUsage > cpuMean + (THRESHOLD * cpuStdDev));
        bool memSpike = (static_cast<double>(log.memoryUsage) > memMean + (THRESHOLD * memStdDev));

        if (cpuSpike || memSpike) {
            spikeFound = true;
            std::cout << "Time: " << log.timestamp;
            if (cpuSpike) {
                std::cout << " | [CPU SPIKE] " << log.cpuUsage << "% (Normal limit: " 
                          << (cpuMean + THRESHOLD * cpuStdDev) << ")";
            }
            if (memSpike) {
                std::cout << " | [MEM SPIKE] " << log.memoryUsage << "MB (Normal limit: " 
                          << (memMean + THRESHOLD * memStdDev) << ")";
            }
            std::cout << std::endl;
        }
    }

    if (!spikeFound) {
        std::cout << "No significant resource spikes detected." << std::endl;
    }

    return 0;
}
