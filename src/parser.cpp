#include "parser.h"
#include <stdexcept>
#include <vector>
using namespace std;

vector<Token> splitWords(const std::string &line) {
  vector<Token> words;
  string current;
  char inQuotes = '\0';
  bool hasWord = false;

  for (size_t i = 0; i < line.size(); i++) {
    char c = line[i];
    bool isOp = (c == '|' || c == '<' || c == '>' ||
                 (c == '&' && i + 1 < line.size() && line[i + 1] == '&'));

    if (c == '\'' || c == '\"') {
      if (inQuotes == '\0') {
        inQuotes = c;
        hasWord = true;
      } else if (inQuotes == c) {
        inQuotes = '\0';
      } else {
        current += c;
      }
    } else if ((c == ' ' || c == '\t') && inQuotes == '\0') {
      if (hasWord) {
        words.push_back({current, false});
        current = "";
        hasWord = false;
      }
    } else if (isOp && inQuotes == '\0') {
      if (hasWord) { // end the word before the operator
        words.push_back({current, false});
        current = "";
        hasWord = false;
      }
      string op(1, c); // a string holding just c
      if (c != '<' && i + 1 < line.size() && line[i + 1] == c) {
        op += c; // >> || &&
        i++;     // skip the second character
      }
      words.push_back({op, true});
    } else {
      current += c;
      hasWord = true;
    }
  }
  if (inQuotes != '\0')
    throw invalid_argument("unclosed quote");

  if (hasWord) {
    words.push_back({current, false});
  }

  return words;
}
