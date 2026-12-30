#include "builtins.h"
#include <filesystem>
#include <sstream>
#include <unistd.h>
#include <vector>

using namespace std;
namespace fs = std::filesystem;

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
