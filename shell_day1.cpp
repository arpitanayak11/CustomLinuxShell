#include <bits/stdc++.h>
#include <unistd.h>
using namespace std;

// Function to split user input into tokens
vector<string> split_tokens(const string &s) {
    vector<string> tokens;
    string cur;
    bool inSingle = false, inDouble = false;

    for (char c : s) {
        if (c == '\'' && !inDouble) { // toggle single quote mode
            inSingle = !inSingle;
            continue;
        }
        if (c == '"' && !inSingle) { // toggle double quote mode
            inDouble = !inDouble;
            continue;
        }

        // if space outside quotes, push token
        if (!inSingle && !inDouble && isspace((unsigned char)c)) {
            if (!cur.empty()) {
                tokens.push_back(cur);
                cur.clear();
            }
        } else {
            cur.push_back(c);
        }
    }

    // push last token if present
    if (!cur.empty()) tokens.push_back(cur);
    return tokens;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    while (true) {
        // show current working directory in prompt
        char cwd[4096];
        string path = getcwd(cwd, sizeof(cwd)) ? string(cwd) : string("?");

        cout << "ArpitaShell> " << path << " $ ";
        cout.flush();

        // read user input
        string line;
        if (!getline(cin, line)) break; // exit on Ctrl+D
        if (line.empty()) continue;     // skip empty lines

        // tokenize input
        vector<string> tokens = split_tokens(line);

        // display tokens for debugging (for Day 1)
        cout << "Tokens:" << endl;
        for (size_t i = 0; i < tokens.size(); ++i)
            cout << "[" << i << "] " << tokens[i] << endl;
    }

    return 0;
}
