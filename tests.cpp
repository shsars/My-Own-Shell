#include "parser.h"
#include <cassert>
#include <iostream>
using namespace std;

int main() {
  assert((splitWords("echo hi") == vector<string>{"echo", "hi"}));
  assert((splitWords("  echo   hi  ") == vector<string>{"echo", "hi"}));
  assert(
      (splitWords("echo \"a  b\" c") == vector<string>{"echo", "a  b", "c"}));
  assert((splitWords("") == vector<string>{}));
  assert((splitWords("echo he\"llo wor\"ld") ==
          vector<string>{"echo", "hello world"}));
  cout << "All tests passed\n";
}
