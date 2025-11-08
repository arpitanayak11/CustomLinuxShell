#include <bits/stdc++.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
using namespace std;

struct Cmd {
    vector<string> args;
    string inFile, outFile, errFile;
    bool appendOut = false, appendErr = false;
};

// --- Split tokens as before ---
vector<string> split_tokens(const string &s) {
    vector<string> t;
    string cur; bool in1=false, in2=false;
    for (char c : s) {
        if (c=='\'' && !in2){ in1=!in1; continue; }
        if (c=='"' && !in1){ in2=!in2; continue; }
        if(!in1 && !in2 && isspace((unsigned char)c)){
            if(!cur.empty()){ t.push_back(cur); cur.clear(); }
        } else cur.push_back(c);
    }
    if(!cur.empty()) t.push_back(cur);
    return t;
}

// --- Parse pipeline and redirection ---
vector<Cmd> parse_pipeline(vector<string> &tok) {
    vector<Cmd> cmds(1);
    for (size_t i=0; i<tok.size(); ++i) {
        string x = tok[i];
        if (x == "|") {
            cmds.push_back(Cmd());
        } else if (x == "<" && i+1 < tok.size()) {
            cmds.back().inFile = tok[++i];
        } else if ((x == ">" || x == ">>") && i+1 < tok.size()) {
            cmds.back().outFile = tok[++i];
            cmds.back().appendOut = (x == ">>");
        } else if ((x == "2>" || x == "2>>") && i+1 < tok.size()) {
            cmds.back().errFile = tok[++i];
            cmds.back().appendErr = (x == "2>>");
        } else {
            cmds.back().args.push_back(x);
        }
    }
    return cmds;
}

// --- Run pipeline ---
void run_pipeline(vector<Cmd> &cmds) {
    int n = cmds.size();
    vector<int> pipes(2*(n-1));

    for (int i=0; i<n-1; ++i)
        pipe(&pipes[2*i]);

    for (int i=0; i<n; ++i) {
        pid_t pid = fork();
        if (pid == 0) {
            // input
            if (i > 0)
                dup2(pipes[2*(i-1)], STDIN_FILENO);
            // output
            if (i < n-1)
                dup2(pipes[2*i+1], STDOUT_FILENO);

            // close all pipes
            for (int j=0; j<2*(n-1); ++j) close(pipes[j]);

            // input redirection
            if (!cmds[i].inFile.empty()) {
                int fd = open(cmds[i].inFile.c_str(), O_RDONLY);
                if (fd < 0) perror("open <");
                dup2(fd, STDIN_FILENO);
                close(fd);
            }
            // output redirection
            if (!cmds[i].outFile.empty()) {
                int flags = O_WRONLY | O_CREAT | (cmds[i].appendOut ? O_APPEND : O_TRUNC);
                int fd = open(cmds[i].outFile.c_str(), flags, 0644);
                if (fd < 0) perror("open >");
                dup2(fd, STDOUT_FILENO);
                close(fd);
            }
            // stderr redirection
            if (!cmds[i].errFile.empty()) {
                int flags = O_WRONLY | O_CREAT | (cmds[i].appendErr ? O_APPEND : O_TRUNC);
                int fd = open(cmds[i].errFile.c_str(), flags, 0644);
                if (fd < 0) perror("open 2>");
                dup2(fd, STDERR_FILENO);
                close(fd);
            }

            // execute
            vector<char*> argv;
            for (auto &a : cmds[i].args)
                argv.push_back(const_cast<char*>(a.c_str()));
            argv.push_back(nullptr);
            execvp(argv[0], argv.data());
            perror("exec failed");
            exit(1);
        }
    }

    for (int j=0; j<2*(n-1); ++j) close(pipes[j]);
    for (int i=0; i<n; ++i) wait(nullptr);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    while (true) {
        char cwd[4096];
        string path = getcwd(cwd, sizeof(cwd)) ? string(cwd) : "?";
        cout << "ArpitaShell> " << path << " $ ";
        cout.flush();

        string line;
        if (!getline(cin, line)) break;
        if (line.empty()) continue;

        vector<string> tok = split_tokens(line);
        if (tok.empty()) continue;

        // Built-ins
        if (tok[0] == "exit" || tok[0] == "quit") {
            cout << "Goodbye, Arpita! 👋\n";
            break;
        }

        // Parse pipeline
        vector<Cmd> cmds = parse_pipeline(tok);

        // Run pipeline
        run_pipeline(cmds);
    }
    return 0;
}
