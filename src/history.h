#pragma once
#include <fstream>
#include <iostream>
#include <vector>

extern std::vector<std::string> history;
std::string historyPath();
void cmdHistory(const std::vector<std::string> &args);
void saveHistory(const std::string &command);
void loadHistory();
