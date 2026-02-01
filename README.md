Log Analyzer in C

This project is a high-performance multi-threaded log analyzer written in C. It is designed to efficiently process large log files using memory-mapped I/O and POSIX threads. The tool scans logs for common severity levels and user-defined patterns while maintaining good performance and safe memory handling.

Overview

The analyzer reads log files using mmap for fast file access and distributes work across multiple threads using a producer–consumer queue. It supports keyword matching, optional regular expression searches, and JSON or plain-text output formats. The project demonstrates practical systems programming concepts used in real-world tools.

Features

- Multi-threaded processing using POSIX threads  
- Memory-mapped file I/O (mmap) for performance  
- Producer–consumer queue with synchronization  
- Keyword-based search  
- Optional regex pattern matching  
- JSON or plain-text output  
- CPU-core-aware default thread count  
- Safe memory management and cleanup  
- Performance timing support  

Concepts Demonstrated

- Systems programming in C  
- Thread synchronization (mutexes and condition variables)  
- Work queue design  
- Memory-mapped file handling  
- Concurrent data processing  
- Command-line argument parsing  
- Performance-oriented design  

Build Instructions

Compile using:
```command
gcc log_analyzer.c -o log_analyzer -pthread -Wall -O2

Run Example

./log_analyzer -f test.log -t 4 -k login -r "[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+" -j
```
Command-Line Options
```options
-f <file>      Log file to analyze  
-t <threads>   Number of worker threads  
-k <keyword>   Keyword to search  
-r <regex>     Regular expression pattern  
-j             JSON output format  
```
Example Log
``` example:
INFO Server started  
WARNING Disk usage high  
ERROR Database failure  
User login 192.168.1.10  
```
Example Output (JSON)
``` output
{
  "ERROR": 1,
  "WARNING": 1,
  "INFO": 1,
  "MATCHES": 1
}
```
Author

Vignesh S
