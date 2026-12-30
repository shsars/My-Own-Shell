#pragma once
#include "parser.h"
#include <functional>
#include <iostream>
#include <map>
#include <vector>

extern std::map<std::string,
                std::function<void(const std::vector<std::string> &)>>
    commands;

extern std::string findInPath(const std::string &name);
void cmdHelp(const std::vector<std::string> &args);
void cmdEcho(const std::vector<std::string> &args);
void cmdAdd(const std::vector<std::string> &args);
void cmdType(const std::vector<std::string> &args);
void cmdCd(const std::vector<std::string> &args);
void cmdPwd(const std::vector<std::string> &args);
