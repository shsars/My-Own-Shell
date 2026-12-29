#include "mode.h"
#include "parser.h"
#include <csignal>
#include <cstddef>
#include <cstdio>
#include <cstdlib> // getenv
#include <fcntl.h>
#include <filesystem> // is_regular_file
#include <fstream>
#include <functional> // to write functions as values function<>
#include <iostream>
#include <map> // to store commands as a pair, string for name and function for functionality
#include <ostream>
#include <sstream> // stringstream
#include <string>
#include <sys/wait.h>
#include <system_error>
#include <unistd.h> // access (Linux/macOS only)
#include <vector>
using namespace std;

volatile sig_atomic_t gotSigint = 0; // the CTRL+C flag
bool gotEOF;

using namespace std;
namespace fs = std::filesystem;

struct Command {
  vector<string> args;
  string inFile;
  string outFile;
  bool append = false; // give it a starting value
};

map<string, function<void(const vector<string> &)>> commands;

// is called by Ctrl+C
void onSigint(int sig) {
  const char newLine[] = {'\n'};
  write(1, newLine, 1);
  gotSigint = 1;
}

// Returns the full path of the program, or "" if it isn't found
string findInPath(const string &name) {
  error_code ec;

  if (name.find('/') == string::npos) {
    const char *pathEnv = getenv("PATH");
    if (pathEnv == nullptr)
      return ""; // PATH isn't set at all

    stringstream ss(pathEnv);
    string dir;
    while (getline(ss, dir, ':')) { // split at ':' instead of spaces
      if (dir.empty())
        continue;
      string full = dir + "/" + name; // e.g. "/usr/bin" + "/" + "ls"

      if (fs::is_regular_file(full, ec) && access(full.c_str(), X_OK) == 0) {
        return full; // found it, and it's runnable
      }
    }
  } else {
    if (fs::is_regular_file(name, ec) && access(name.c_str(), X_OK) == 0) {
      return name;
    }
  }
  return "";
}

void expandTilde(vector<Token> &args) {
  const char *home = getenv("HOME");
  if (home == nullptr) {
    return;
  }

  for (size_t i = 0; i < args.size(); i++) {
    if (args[i].text == "~" || args[i].text.rfind("~/", 0) == 0)
      args[i].text = home + args[i].text.substr(1);
  }
}

vector<string> toStrings(const vector<Token> &tokens) {
  vector<string> result;
  for (const Token &t : tokens)
    result.push_back(t.text);
  return result;
}

// Runs executeables
void executeCmds(const vector<Token> &args) {
  vector<Command> cmds(1);
  for (size_t j = 0; j < args.size(); j++) {
    const string &text = args[j].text;
    bool isOp = args[j].isOperator;

    if (isOp && text == "|") {
      if (cmds.back().args.empty()) {
        cout << "syntax error near |\n";
        return;
      }
      cmds.push_back(Command{}); // start the next command
    } else if (isOp && (text == ">" || text == ">>")) {
      if (j + 1 >= args.size()) {
        cout << "syntax error: expected a file name after " << text << "\n";
        return;
      }
      cmds.back().outFile = args[j + 1].text;
      cmds.back().append = (text == ">>");
      j++;
    } else if (isOp && text == "<") {
      if (j + 1 >= args.size()) {
        cout << "syntax error: expected a file name after " << text << "\n";
        return;
      }
      cmds.back().inFile = args[j + 1].text;
      j++;
    } else {
      cmds.back().args.push_back(text);
    }
  }

  if (cmds.back().args.empty()) {
    cout << "syntax error near |\n";
    return;
  }

  for (const Command &c : cmds) {
    if (findInPath(c.args[0]).empty()) {
      cout << c.args[0] << ": command not found\n";
      return;
    }
  }

  int prevRead = -1;
  vector<pid_t> pids;

  for (size_t i = 0; i < cmds.size(); i++) {
    bool last = (i == cmds.size() - 1);
    int fds[2];

    if (!last && pipe(fds) == -1) {
      perror("pipe");
      return;
    }

    cout.flush();
    pid_t pid = fork();

    if (pid == -1) {
      perror("fork");
      break; // stop starting more, but still wait below
    }

    if (pid == 0) { // child
      if (prevRead != -1) {
        dup2(prevRead, 0); // stdin from the previous pipe
        close(prevRead);
      }
      if (!last) {
        dup2(fds[1], 1); // stdout into the new pipe
        close(fds[0]);
        close(fds[1]);
      }

      if (!cmds[i].outFile.empty()) {
        int flags = O_WRONLY | O_CREAT;
        flags |= (cmds[i].append ? O_APPEND : O_TRUNC);
        int fd = open(cmds[i].outFile.c_str(), flags, 0644);
        if (fd == -1) {
          perror(cmds[i].outFile.c_str());
          _exit(1);
        }
        dup2(fd, 1); // 1 (stdout) now goes to the file
        close(fd);   // no longer needed
      }

      if (!cmds[i].inFile.empty()) {
        int flags = O_RDONLY;
        int fd = open(cmds[i].inFile.c_str(), flags, 0644);
        if (fd == -1) {
          perror(cmds[i].inFile.c_str());
          _exit(1);
        }
        dup2(fd, 0); // 0 (stdin) now goes to the file
        close(fd);   // no longer needed
      }
      vector<char *> argv;
      for (const string &a : cmds[i].args)
        argv.push_back(const_cast<char *>(a.c_str()));
      argv.push_back(nullptr);

      string path = findInPath(cmds[i].args[0]);
      execv(path.c_str(), argv.data());
      perror("execv");
      _exit(127);
    } // end of child

    // parent
    pids.push_back(pid);
    if (prevRead != -1)
      close(prevRead); // the child has its own copy now
    if (!last) {
      close(fds[1]);     // the parent never writes
      prevRead = fds[0]; // the next command reads this
    }
  }
  for (pid_t p : pids) {
    while (waitpid(p, nullptr, 0) == -1 && errno == EINTR) {
    }
  }
}

// Each command is its own small function.
// It receives the words the user typed (args[0] is the command name).
void cmdHelp(const vector<string> &args) {
  cout << "Commands:\n";
  for (const auto &entry : commands) {
    cout << " " << entry.first << "\n";
  }
  cout << " exit\n";
}

void cmdEcho(const vector<string> &args) {
  for (size_t i = 1; i < args.size(); i++)
    cout << args[i] << " ";
  cout << "\n";
}

void cmdAdd(const vector<string> &args) {
  if (args.size() != 3) {
    cout << "usage: add <a> <b>\n";
    return;
  }
  try {
    cout << stoi(args[1]) + stoi(args[2]) << "\n";
  } catch (const exception &e) {
    cout << "add: please enter two valid whole numbers\n";
  }
}

void cmdType(const vector<string> &args) {
  if (args.size() < 2) {
    cout << "usage: type <command>\n";
    return;
  }
  // Lets "type echo add help" check several names at once
  for (size_t i = 1; i < args.size(); i++) {
    const string &name = args[i];
    if (name == "exit" || commands.find(name) != commands.end()) {
      cout << name << " is a shell builtin\n";
    } else {
      string path = findInPath(name);
      if (!path.empty()) {
        cout << name << " is " << path << "\n";
      } else {
        cout << name << ": not found\n";
      }
    }
  }
}

void cmdCd(const vector<string> &args) {
  error_code ec;
  string target;
  const char *pathEnv = getenv("HOME");

  if (args.size() > 1) {
    target = args[1];
    if (args[1][0] == '~') {
      if (pathEnv == nullptr) {
        cout << "cd: HOME not set\n";
        return;
      }
      target = pathEnv + args[1].substr(1);
    }
  } else {
    if (pathEnv == nullptr) {
      cout << "cd: HOME not set\n";
      return;
    }
    target = pathEnv;
  }
  fs::current_path(target, ec);
  if (ec)
    cout << "cd: " << target << ": " << ec.message() << "\n";
}

void cmdPwd(const vector<string> &args) {
  error_code ec;
  cout << fs::current_path(ec).string() << '\n';
}

string historyPath() {
  const char *home = getenv("HOME");
  return home ? string(home) + "/.shellHistory" : ".shellHistory";
}

vector<string> history;
void cmdHistory(const vector<string> &args) {
  int counter = 1;
  for (string command : history) {
    cout << counter << " " << command << endl;
    counter++;
  }
}

void saveHistory(const string &command) {
  ofstream write;
  if (history.empty()) {
    write.open(historyPath(), ios::app);
    write << command << endl;
    history.push_back(command);
  }

  if (command != history.back()) {
    write.open(historyPath(), ios::app);
    write << command << endl;
    history.push_back(command);
  }
}

void loadHistroy() {
  ifstream read;
  string line;
  read.open(historyPath());
  while (getline(read, line)) {
    if (!line.empty())
      history.push_back(line);
  }
}

string prompt() {
  string promptline;
  error_code ec;
  char buffer[256];
  const char *home = getenv("HOME");
  const char *userName = getenv("LOGNAME");
  string path = fs::current_path(ec).string();
  string host;

  if (gethostname(buffer, sizeof(buffer)) == 0) {
    host = buffer;
  }

  if (home == nullptr || userName == nullptr) {
    return "prompt: ";
  }

  string user = userName;
  string homePath = home;

  if (path == homePath || path.find(homePath + "/") == 0) {
    path = "~" + path.substr(homePath.length());
  }
  promptline = "[" + user + "@" + host + " " + path + "]$ " + "\033[0m";
  return promptline;
}

int main() {
  struct sigaction sa = {};
  sa.sa_handler = onSigint;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  sigaction(SIGINT, &sa, nullptr);

  // loads history
  loadHistroy();
  // The command table: name -> function
  commands["help"] = cmdHelp;
  commands["echo"] = cmdEcho;
  commands["add"] = cmdAdd;
  commands["type"] = cmdType;
  commands["pwd"] = cmdPwd;
  commands["cd"] = cmdCd;
  commands["history"] = cmdHistory;
  string line;

  while (true) {
    gotSigint = 0;
    const string promptString = prompt();
    line = readline(promptString);
    if (gotSigint == 1) { // ctrl+c
      std::cin.clear();
      continue;
    }

    if (gotEOF) {
      cout << "\n\nGoodbye!\n";
      break;
    }

    vector<Token> args;
    try {
      args = splitWords(line);
    } catch (const invalid_argument &e) {
      cout << "syntax error: " << e.what() << "\n";
      continue; // back to the prompt
    }

    expandTilde(args);

    if (!line.empty()) {
      saveHistory(line);
    }

    if (args.empty())
      continue; // user just pressed Enter
    if (args[0].text == "exit") {
      cout << "\nGoodbye\n";
      break;
    }

    auto it = commands.find(args[0].text);
    if (it != commands.end()) {
      it->second(toStrings(args)); // run the command
    } else {
      executeCmds(args);
    }
  }
}
