#include <bits/stdc++.h>
#include <unistd.h>
#include <sys/wait.h>
using namespace std;

// Function to split input into tokens
vector<string> split_tokens(const string &s) {
    vector<string> t;
    string cur;
    bool in1 = false, in2 = false;

    for (char c : s) {
        if (c == '\'' && !in2) { in1 = !in1; continue; }
        if (c == '"' && !in1) { in2 = !in2; continue; }
        if (!in1 && !in2 && isspace((unsigned char)c)) {
            if (!cur.empty()) { t.push_back(cur); cur.clear(); }
        } else {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) t.push_back(cur);
    return t;
}

// Function for built-in commands
bool run_builtin(vector<string> &args) {
    if (args.empty()) return true;

    string cmd = args[0];

    if (cmd == "cd") {
        const char* path = args.size() > 1 ? args[1].c_str() : getenv("HOME");
        if (chdir(path) != 0) perror("cd failed");
        return true;
    }

    if (cmd == "pwd") {
        char buf[4096];
        if (getcwd(buf, sizeof(buf))) cout << buf << "\n";
        else perror("pwd failed");
        return true;
    }

    if (cmd == "exit" || cmd == "quit") {
        cout << "Goodbye, Arpita! 👋\n";
        exit(0);
    }

    return false;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    while (true) {
        char cwd[4096];
        string path = getcwd(cwd, sizeof(cwd)) ? string(cwd) : string("?");
        cout << "ArpitaShell> " << path << " $ ";
        cout.flush();

        string line;
        if (!getline(cin, line)) break;
        if (line.empty()) continue;

        vector<string> tokens = split_tokens(line);
        if (tokens.empty()) continue;

        // Handle built-in commands
        if (run_builtin(tokens)) continue;

        // Convert vector<string> to char* array for execvp
        vector<char*> argv;
        for (auto &a : tokens) argv.push_back(const_cast<char*>(a.c_str()));
        argv.push_back(nullptr);

        pid_t pid = fork();
        if (pid < 0) {
            perror("fork failed");
            continue;
        }

        if (pid == 0) {
            // Child process runs command
            execvp(argv[0], argv.data());
            perror("exec failed");  // If exec fails
            exit(1);
        } else {
            // Parent process waits
            int status;
            waitpid(pid, &status, 0);
        }
    }

    return 0;
}
