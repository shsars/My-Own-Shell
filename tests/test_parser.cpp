#include "parser.h"
#include <cassert>
#include <iostream>
using namespace std;

vector<string> words(const string &line) {
  vector<string> result;
  for (const Token &t : splitWords(line))
    result.push_back(t.text);
  return result;
}

int main() {
  // basics
  assert((words("echo hi") == vector<string>{"echo", "hi"}));
  assert((words("  echo   hi  ") == vector<string>{"echo", "hi"}));
  assert((words("") == vector<string>{}));

  // quotes
  assert((words("echo \"a  b\" c") == vector<string>{"echo", "a  b", "c"}));
  assert((words("echo \"\" hi") == vector<string>{"echo", "", "hi"}));
  assert(
      (words("echo he\"llo wor\"ld") == vector<string>{"echo", "hello world"}));

  // operators without spaces
  assert((words("echo hello|tr a-z A-Z") ==
          vector<string>{"echo", "hello", "|", "tr", "a-z", "A-Z"}));
  assert((words("ls>out.txt") == vector<string>{"ls", ">", "out.txt"}));
  assert((words("ls>>out.txt") == vector<string>{"ls", ">>", "out.txt"}));
  assert(
      (words("true&&echo ok") == vector<string>{"true", "&&", "echo", "ok"}));
  assert((words("echo \"a|b\"") == vector<string>{"echo", "a|b"}));
  assert((words("echo\thi") == vector<string>{"echo", "hi"}));

  // unclosed quote throws
  bool threw = false;
  try {
    words("echo \"hello");
  } catch (const invalid_argument &) {
    threw = true;
  }
  assert(threw);

  cout << "All tests passed\n";
}
