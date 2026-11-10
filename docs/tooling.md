# Project Tooling Guide

This document explains the configuration files in our repository. You do not need to memorize how they work internally. This guide helps you understand why each file exists and how it helps us write clean, consistent code together.

## 1. .clang-format
**What it is:** The code style formatter for C and C++ files (.cpp, .hpp, .h).

**Why we use it:** Everyone writes code differently—some put curly brackets on a new line, some prefer spaces over tabs. This file sets one common rule for the whole repository.

**How it helps you:** You never have to waste time organizing code manually. When you save or run the format command, it instantly cleans up spacing, indentations, and line breaks automatically.

## 2. .clang-tidy
**What it is:** The static analysis tool (linter) for C++.

**Why we use it:** The compiler checks if your code can run, but .clang-tidy checks if your code is written safely and efficiently. It warns you about memory leaks, unnecessary data copies, and outdated C++ syntax.

**How it helps you:** It acts like an automated code reviewer. It catches dangerous bugs (like uninitialized pointers or missing return values) before you even compile or test the project.

## 3. .clangd
**What it is:** The configuration file for the C++ language server (clangd).

**Why we use it:** It connects your code editor (like VS Code) directly to our build system. It tells the editor where to find header files and build commands.

**How it helps you:** It powers features like Go to Definition (F12), fast symbol search, accurate auto-completion, and real-time warnings right inside your editor without lag.

## 4. .cmake-format.yaml
**What it is:** The automatic formatter for CMake scripts (CMakeLists.txt and *.cmake).

**Why we use it:** CMake files can easily become messy and hard to read when adding new libraries and sources.

**How it helps you:** It automatically keeps all CMake commands lowercase (e.g., add_executable), keywords uppercase (e.g., PRIVATE, PUBLIC), and indents long argument lists cleanly.

## 5. .editorconfig
**What it is:** The foundation layout file for all code editors.

**Why we use it:** Different operating systems (Windows, Linux, macOS) handle line endings differently (CRLF vs. LF). Different editors also use different tab sizes by default.

**How it helps you:** Any editor supporting EditorConfig will automatically apply our basic rules: Unix line endings (LF), removal of trailing spaces, and the right indentation size for every file type.

## 6. .shellcheckrc
**What it is:** The rules file for the Shell script analyzer (ShellCheck).

**Why we use it:** Bash scripts can fail silently if a variable is empty or unquoted (for example, accidentally running rm -rf on the wrong folder).

**How it helps you:** It scans our helper scripts inside scripts/ and warns you immediately if a command is unsafe, missing quotes, or using invalid Bash syntax.

## 7. CMakePresets.json
**What it is:** A collection of pre-made build profiles for CMake.

**Why we use it:** Normally, setting up CMake requires typing very long commands with multiple flags in the terminal (like -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON).

**How it helps you:** It groups these flags into clean presets like debug and release. You only need to run simple commands like cmake --preset debug, and the editor will handle the rest.

## 8. Makefile
**What it is:** The central control panel and task runner for the project.

**Why we use it:** Remembering and typing multi-step commands for building, running tests, and formatting files is slow and easy to forget.

**How it helps you:** It bundles complex terminal workflows into simple one-word shortcuts. Instead of remembering script paths, you just run commands like make build, make format, or make clean.