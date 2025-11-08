#include <bits/stdc++.h>
#include <unistd.h>
#include <sys/wait.h>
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

// --- signal handler to update finished background jobs ---
void sigchld_handler(int) {
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        for (auto &j : jobs)
            if (j.pid == pid)
                j.running = false;
    }
}

// --- token parser (same as Day 1) ---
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

// --- built-in commands ---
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

// --- run external command ---
void run_command(vector<string> &tokens, bool bg) {
    vector<char*> argv;
    for (auto &a : tokens) argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);

    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return; }

    if (pid == 0) {
        // child process
        execvp(argv[0], argv.data());
        perror("exec failed");
        exit(1);
    } else {
        // parent process
        if (bg) {
            Job j{nextJobId++, pid, "", true};
            for (auto &a : tokens) j.cmd += a + " ";
            jobs.push_back(j);
            cout<<"Started ["<<j.id<<"] "<<j.pid<<"  "<<j.cmd<<"\n";
        } else {
            int status;
            waitpid(pid, &status, 0);
        }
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

        vector<string> tokens = split_tokens(line);
        if (tokens.empty()) continue;

        bool bg = false;
        if (tokens.back() == "&") {
            bg = true;
            tokens.pop_back();
        }

        if (run_builtin(tokens)) continue;
        run_command(tokens, bg);
    }
    return 0;
}
