#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <sstream>

using namespace std;

// Each command is its own small function.
// It receives the words the user typed (args[0] is the command name).
void cmdHelp(const vector<string>& args) {
    cout << "Commands: help, echo, add, exit\n";
}

void cmdEcho(const vector<string>& args) {
    for (size_t i = 1; i < args.size(); i++)
        cout << args[i] << " ";
    cout << "\n";
}

void cmdAdd(const vector<string>& args) {
    if (args.size() != 3) {
        cout << "usage: add <a> <b>\n";
        return;
    }
    cout << stoi(args[1]) + stoi(args[2]) << "\n";
}

// Split a line like "echo hello world" into {"echo", "hello", "world"}
vector<string> splitWords(const string& line) {
    vector<string> words;
    stringstream ss(line);
    string w;
    while (ss >> w) words.push_back(w);
    return words;
}

int main() {
    // The command table: name -> function
    map<string, function<void(const vector<string>&)>> commands = {
        {"help", cmdHelp},
        {"echo", cmdEcho},
        {"add",  cmdAdd},
    };

    string line;
    while (true) {
        cout << "myshell> ";
        if (!getline(cin, line)) break;      // Ctrl+D / end of input

        vector<string> args = splitWords(line);
        if (args.empty()) continue;          // user just pressed Enter
        if (args[0] == "exit") break;

        auto it = commands.find(args[0]);
        if (it != commands.end()) {
            it->second(args);                // run the command
        } else {
            cout << args[0] << ": command not found\n";
        }
    }
}
