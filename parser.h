#pragma once
#include <string>
#include <vector>

struct Token {
  std::string text;
  bool isOperator;
};

std::vector<Token> splitWords(const std::string &line);
