#include "parser.h"
#include <vector>
using namespace std;

vector<string> splitWords(const std::string &line) {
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
