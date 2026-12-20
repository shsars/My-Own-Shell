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
  cout << "All tests passed\n";
}
