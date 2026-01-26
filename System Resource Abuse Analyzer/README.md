# System Resource Abuse Analyzer

## Overview
This C++ tool monitors and analyzes system resource usage logs (CPU and Memory) to detect unusual spikes. It uses statistical analysis (Mean and Standard Deviation) to identify anomalies that deviate significantly from normal behavior.

## Features
- **Log Parsing**: Reads CSV-formated log files containing Timestamp, CPU usage (%), and Memory usage (MB).
- **Statistical Analysis**: Calculates Mean and Standard Deviation for resource metrics.
- **Anomaly Detection**: Flags usage spikes that exceed 2 standard deviations from the mean (Z-Score > 2.0).

## Input Format
 The tool expects a file named `resource_logs.txt` with the following CSV format:
```csv
Timestamp,CPU_%,Memory_MB
10:00:00,15.2,450
10:00:05,16.1,455
...
```

