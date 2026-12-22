#include "parser.h"
#include <cassert>
#include <iostream>
using namespace std;

int main() {
  // basics
  assert((splitWords("echo hi") == vector<string>{"echo", "hi"}));
  assert((splitWords("  echo   hi  ") == vector<string>{"echo", "hi"}));
  assert((splitWords("") == vector<string>{}));

  // quotes
  assert(
      (splitWords("echo \"a  b\" c") == vector<string>{"echo", "a  b", "c"}));
  assert((splitWords("echo \"\" hi") == vector<string>{"echo", "", "hi"}));
  assert((splitWords("echo he\"llo wor\"ld") ==
          vector<string>{"echo", "hello world"}));

  // operators without spaces
  assert((splitWords("echo hello|tr a-z A-Z") ==
          vector<string>{"echo", "hello", "|", "tr", "a-z", "A-Z"}));
  assert((splitWords("ls>out.txt") == vector<string>{"ls", ">", "out.txt"}));
  assert((splitWords("ls>>out.txt") == vector<string>{"ls", ">>", "out.txt"}));
  assert((splitWords("true&&echo ok") ==
          vector<string>{"true", "&&", "echo", "ok"}));
  assert((splitWords("echo \"a|b\"") == vector<string>{"echo", "a|b"}));
  assert((splitWords("echo\thi") == vector<string>{"echo", "hi"}));

  // unclosed quote throws
  bool threw = false;
  try {
    splitWords("echo \"hello");
  } catch (const invalid_argument &) {
    threw = true;
  }
  assert(threw);

  cout << "All tests passed\n";
}
