# Windows Shell in C

A command-line shell developed in C using the Windows API. The project provides a custom command-line interface that supports built-in commands, external program execution, and Windows CMD commands.

## Overview

This project implements a basic Windows shell that accepts user commands, processes input, executes programs, and manages child processes using Windows system APIs.

It uses `CreateProcessA()` for process creation and `WaitForSingleObject()` for process synchronization.

## Features

- Custom command-line interface
- Built-in commands: `cd`, `help`, `exit`
- External executable execution
- Windows CMD command support
- Quoted arguments and file paths
- Dynamic input buffer allocation
- Automatic current-directory display
- Process creation and synchronization
- Process exit-code retrieval
- Windows error handling
- Pipes and input/output redirection through CMD

## Technologies Used

- C Programming Language
- Windows API
- GCC (MinGW-w64)
- Visual Studio Code

## Project Structure

```text
Windows-Shell-in-C/
│
├── shell.c
├── README.md
└── .gitignore
```

## Requirements

- Windows 10 or Windows 11
- GCC compiler (MinGW-w64)
- Git (optional)

## Installation and Execution

**1. Clone the repository**

```bash
git clone https://github.com/YOUR_USERNAME/Windows-Shell-in-C.git
```

**2. Navigate to the project directory**

```bash
cd Windows-Shell-in-C
```

**3. Compile the source code**

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic shell.c -o shell.exe
```

**4. Run the shell**

```powershell
.\shell.exe
```

## Available Commands

| Command | Description |
|---|---|
| `cd` | Change the current directory |
| `help` | Display available commands |
| `exit` | Terminate the shell |
| `dir` | List directory contents |
| `cls` | Clear the terminal |
| `echo` | Display text |
| `copy` | Copy files |
| `move` | Move files |
| `del` | Delete files |
| `type` | Display file contents |

External executable programs are also supported.

## Shell Operations

The shell follows this execution process:

1. Display the command prompt.
2. Read user input.
3. Tokenize the input.
4. Identify built-in commands.
5. Pass other commands to the Windows command interpreter.
6. Create and execute the child process.
7. Wait for process termination.
8. Retrieve the exit code.
9. Return to the command prompt.

## Windows API Functions

| Function | Purpose |
|---|---|
| `CreateProcessA()` | Creates a new process |
| `WaitForSingleObject()` | Waits for process completion |
| `GetExitCodeProcess()` | Retrieves process exit status |
| `GetCurrentDirectoryA()` | Retrieves current directory |
| `SetCurrentDirectoryA()` | Changes current directory |
| `GetEnvironmentVariableA()` | Retrieves environment variables |
| `FormatMessageA()` | Formats Windows error messages |
| `CloseHandle()` | Closes process handles |

## Implementation Notes

The shell uses Windows API functions for process management instead of Unix system calls such as `fork()` and `execvp()`.

Windows command interpretation is delegated to `cmd.exe`, which provides support for commands, pipes, and input/output redirection.

## Platform

Windows 10 / Windows 11

## Author

**Parthsarthi Sharma**

GitHub: [@devparthsarthi](https://github.com/devparthsarthi)
