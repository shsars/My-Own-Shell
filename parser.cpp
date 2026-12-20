#include "parser.h"
#include <stdexcept>
#include <vector>
using namespace std;

vector<string> splitWords(const std::string &line) {
  vector<string> words;
  string current;
  char inQuotes = '\0';
  bool hasWord = false;

  for (char c : line) {
    if (c == '\'' || c == '\"') {
      if (inQuotes == '\0') {
        inQuotes = c;
        hasWord = true;
      } else if (inQuotes == c) {
        inQuotes = '\0';
      } else {
        current += c;
      }
    } else if (c == ' ' && inQuotes == '\0') {
      if (hasWord) {
        words.push_back(current);
        current = "";
        hasWord = false;
      }
    } else {
      current += c;
      hasWord = true;
    }
  }
  if (inQuotes != '\0')
    throw invalid_argument("unclosed quote");

  if (hasWord) {
    words.push_back(current);
  }

  return words;
}
