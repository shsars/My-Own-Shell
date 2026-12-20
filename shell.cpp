#include <cstdio>
#include <cstdlib>    // getenv
#include <filesystem> // is_regular_file
#include <functional> // to write functions as values function<>
#include <iostream>
#include <map> // to store commands as a pair, string for name and function for functionality
#include <sstream> // stringstream
#include <string>
#include <sys/wait.h>
#include <system_error>
#include <unistd.h> // access (Linux/macOS only)
#include <vector>

using namespace std;
namespace fs = std::filesystem;

map<string, function<void(const vector<string> &)>> commands;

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

// Runs executeables
void executeCmds(const vector<string> &args) {
  string path = findInPath(args[0]);
  if (path.empty()) {
    cout << "command not found\n";
    return;
  }

  vector<char *> argv;
  for (const string &a : args)
    argv.push_back(const_cast<char *>(a.c_str()));
  argv.push_back(nullptr);

  cout.flush();
  pid_t pid = fork();

  if (pid == 0) {
    execv(path.c_str(), argv.data());
    perror("execv"); // only runs if execv failed
    _exit(127);
  } else if (pid > 0) {
    waitpid(pid, nullptr, 0);
  } else {
    perror("fork"); // fork failed
  }
  /*string path = findInPath(args[0]);
  if (path != "") {
    string exc;
    for (size_t i = 0; i < args.size(); i++) {
      exc += args[i] + " ";
    }
    system(exc.c_str());
  } else {
    cout << args[0] << ": command not found\n";
  }*/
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

void prompt() {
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
    cout << "prompt: ";
    return;
  }

  string homePath = home;

  if (path == homePath || path.find(homePath + "/") == 0) {
    path = "~" + path.substr(homePath.length());
  }
  cout << "$" << userName << "@" << host << " " << path << "> ";
}

// Split a line like "echo hello world" into {"echo", "hello", "world"}
vector<string> splitWords(const string &line) {
  vector<string> words;
  string current;
  char inQuotes = '\0';

  for (char c : line) {
    if (c == '\'' || c == '\"') {
      if (inQuotes == '\0') {
        inQuotes = c;
      } else if (inQuotes == c) {
        inQuotes = '\0';
      } else {
        current += c;
      }
    } else if (c == ' ' && inQuotes == '\0') {
      if (!current.empty()) {
        words.push_back(current);
        current = "";
      }
    } else {
      current += c;
    }
  }

  if (!current.empty()) {
    words.push_back(current);
  }

  return words;
}

int main() {
  // The command table: name -> function
  commands["help"] = cmdHelp;
  commands["echo"] = cmdEcho;
  commands["add"] = cmdAdd;
  commands["type"] = cmdType;
  commands["pwd"] = cmdPwd;
  commands["cd"] = cmdCd;
  string line;

  while (true) {
    prompt();
    if (!getline(cin, line))
      break; // Ctrl+D / end of input

    vector<string> args = splitWords(line);
    if (args.empty())
      continue; // user just pressed Enter
    if (args[0] == "exit")
      break;

    auto it = commands.find(args[0]);
    if (it != commands.end()) {
      it->second(args); // run the command
    } else {
      executeCmds(args);
    }
  }
}
