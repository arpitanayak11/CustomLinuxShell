#include <bits/stdc++.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
using namespace std;

struct Job {
    int id;
    pid_t pid;
    string cmd;
    bool running;
};

vector<Job> jobs;
int nextJobId = 1;

// Handle terminated background processes
void sigchld_handler(int) {
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        for (auto &j : jobs)
            if (j.pid == pid)
                j.running = false;
    }
}

struct Cmd {
    vector<string> args;
    string inFile, outFile, errFile;
    bool appendOut = false, appendErr = false;
};

// Tokenizer (handles quotes)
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

// Parse for pipes and redirections
vector<Cmd> parse_pipeline(vector<string> &tok, bool &bg) {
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
        } else if (x == "&" && i == tok.size() - 1) {
            bg = true;
        } else {
            cmds.back().args.push_back(x);
        }
    }
    return cmds;
}

// Built-in commands
bool run_builtin(vector<string> &args) {
    if (args.empty()) return true;
    string cmd = args[0];

    if (cmd=="cd") {
        const char* path = args.size()>1 ? args[1].c_str() : getenv("HOME");
        if (chdir(path)!=0) perror("cd");
        return true;
    }
    if (cmd=="pwd") {
        char buf[4096];
        if (getcwd(buf,sizeof(buf))) cout<<buf<<"\n";
        else perror("pwd");
        return true;
    }
    if (cmd=="exit" || cmd=="quit") {
        cout<<"Goodbye, Arpita! 👋\n";
        exit(0);
    }
    if (cmd=="jobs") {
        for (auto &j: jobs)
            cout<<"["<<j.id<<"] "<<j.pid<<"  "
                <<(j.running?"Running":"Done")<<"  "<<j.cmd<<"\n";
        return true;
    }
    if (cmd=="fg") {
        if (args.size()<2) {
            cerr<<"Usage: fg <jobid>\n";
            return true;
        }
        int jid = stoi(args[1]);
        for (auto &j: jobs) {
            if (j.id==jid && j.running) {
                cout<<"Bringing job ["<<jid<<"] to foreground\n";
                int status;
                waitpid(j.pid,&status,0);
                j.running=false;
                return true;
            }
        }
        cerr<<"fg: job not found or already done\n";
        return true;
    }
    return false;
}

// Run pipeline with redirection
void run_pipeline(vector<Cmd> &cmds, bool bg) {
    int n = cmds.size();
    vector<int> pipes(2*(n-1));
    for (int i=0; i<n-1; ++i) pipe(&pipes[2*i]);

    pid_t lastPid = -1;
    for (int i=0; i<n; ++i) {
        pid_t pid = fork();
        if (pid == 0) {
            if (i > 0) dup2(pipes[2*(i-1)], STDIN_FILENO);
            if (i < n-1) dup2(pipes[2*i+1], STDOUT_FILENO);

            for (int j=0; j<2*(n-1); ++j) close(pipes[j]);

            if (!cmds[i].inFile.empty()) {
                int fd = open(cmds[i].inFile.c_str(), O_RDONLY);
                if (fd < 0) perror("open <");
                dup2(fd, STDIN_FILENO);
                close(fd);
            }
            if (!cmds[i].outFile.empty()) {
                int flags = O_WRONLY|O_CREAT|(cmds[i].appendOut?O_APPEND:O_TRUNC);
                int fd = open(cmds[i].outFile.c_str(), flags, 0644);
                if (fd < 0) perror("open >");
                dup2(fd, STDOUT_FILENO);
                close(fd);
            }
            if (!cmds[i].errFile.empty()) {
                int flags = O_WRONLY|O_CREAT|(cmds[i].appendErr?O_APPEND:O_TRUNC);
                int fd = open(cmds[i].errFile.c_str(), flags, 0644);
                if (fd < 0) perror("open 2>");
                dup2(fd, STDERR_FILENO);
                close(fd);
            }

            vector<char*> argv;
            for (auto &a : cmds[i].args) argv.push_back(const_cast<char*>(a.c_str()));
            argv.push_back(nullptr);
            execvp(argv[0], argv.data());
            perror("exec failed");
            exit(1);
        } else lastPid = pid;
    }

    for (int j=0; j<2*(n-1); ++j) close(pipes[j]);

    if (bg) {
        Job j{nextJobId++, lastPid, "", true};
        for (auto &c : cmds)
            for (auto &a : c.args)
                j.cmd += a + " ";
        jobs.push_back(j);
        cout<<"Started ["<<j.id<<"] "<<j.pid<<"  "<<j.cmd<<"\n";
    } else {
        int status;
        waitpid(lastPid, &status, 0);
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    signal(SIGCHLD, sigchld_handler);

    while (true) {
        char cwd[4096];
        string path = getcwd(cwd,sizeof(cwd))?string(cwd):"?";
        cout<<"ArpitaShell> "<<path<<" $ ";
        cout.flush();

        string line;
        if (!getline(cin,line)) break;
        if (line.empty()) continue;

        vector<string> tok = split_tokens(line);
        if (tok.empty()) continue;

        bool bg = false;
        vector<Cmd> cmds = parse_pipeline(tok, bg);

        if (cmds.size()==1 && run_builtin(cmds[0].args)) continue;
        run_pipeline(cmds, bg);
    }
    return 0;
}
