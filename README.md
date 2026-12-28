
# Linux System Monitor

A lightweight system monitoring application written in C that retrieves process information directly from the Linux `/proc` filesystem.

This project is designed to explore Linux internals, process management, resource monitoring, and low-level systems programming.

## Current Features

- Dynamic discovery of running Linux processes
- Process ID (PID) identification
- Resident memory usage (VmRSS) monitoring
- Process status file parsing
- Structured storage of process information

## Technologies

- C
- Linux
- Bash
- Git
- Linux `/proc` filesystem

## How It Works

The application traverses the `/proc` directory to identify active processes. For each process, it reads the corresponding status file and extracts the process ID and memory usage.

The collected information is stored in C structures and displayed through the terminal.

## Planned Features

- CPU utilization monitoring
- Process names and additional process information
- System-wide memory statistics
- Sorting processes by resource usage
- Periodic refresh of process information
- Graphical user interface
- Raspberry Pi server resource monitoring

## Project Status

In active development as an independent learning project focused on Linux and systems programming.

## Author

Nathaniel Krajci

Computer Science student at Penn State University, Class of 2028.
