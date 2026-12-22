#include <cstdio> // popen, fgets, pclose
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
using namespace std;
namespace fs = std::filesystem;

const string tmp = "/tmp/my_shell_tests"; // throwaway folder for test files
int fails = 0;

// Types `input` into the shell and returns everything it printed
string runShell(const string &input) {
  ofstream file(tmp + "/input.txt");
  file << input << "\n";
  file.close(); // make sure it's written before the shell reads it

  string cmd = "HOME=" + tmp + " ./shell < " + tmp + "/input.txt 2>&1";
  FILE *pipe = popen(cmd.c_str(), "r"); // start it, and read its output
  if (pipe == nullptr)
    return "popen failed";

  string output;
  char buffer[256];
  while (fgets(buffer, sizeof(buffer), pipe) != nullptr)
    output += buffer;
  pclose(pipe);
  return output;
}

void check(const string &name, const string &input, const string &expected) {
  string out = runShell(input);
  if (out.find(expected) != string::npos) {
    cout << "PASS: " << name << "\n";
  } else {
    cout << "FAIL: " << name << "\n  expected: " << expected
         << "\n  got: " << out << "\n";
    fails++;
  }
}

int main() {
  fs::remove_all(tmp); // start clean
  fs::create_directory(tmp);

  check("runs a program", "/bin/echo hello", "hello");
  check("pipe", "/bin/echo hello | tr a-z A-Z", "HELLO");
  check("unknown command", "notacommand", "command not found");
  check("redirect to file",
        "/bin/echo saved > " + tmp + "/a.txt\ncat " + tmp + "/a.txt", "saved");
  check("pipe, no spaces", "/bin/echo hello|tr a-z A-Z", "HELLO");

  fs::remove_all(tmp);
  cout << fails << " failed\n";
  return fails == 0 ? 0 : 1;
}
