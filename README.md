# 🐚 Custom Linux Shell in C++

## 📘 Overview
A console-based Linux shell built using C++ as part of the Capstone Project for ITER SOA University.  
It supports background jobs, I/O redirection, and command piping.

## ⚙️ Features
- Executes Linux commands
- Built-in commands: `cd`, `pwd`, `exit`, `jobs`, `fg`
- Supports redirection (`>`, `>>`, `<`, `2>`)
- Supports piping (`|`)
- Runs background processes (`&`)

## 🧪 Run Instructions
```bash
g++ -std=c++17 annu_shell.cpp -o shell
./shell
