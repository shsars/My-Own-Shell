#pragma once
#include <cerrno>
#include <condition_variable>
#include <cstdio>
#include <ctime>
#include <errno.h>
#include <iostream>
#include <poll.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>
#include <vector>

enum ArrowKeys {
  BACKSPACE = 127,
  ARROW_UP = 256,
  ARROW_DOWN = 257,
  ARROW_RIGHT = 258,
  ARROW_LEFT = 259,
  CTRL_C = 260
};

extern bool gotEOF;
extern std::vector<std::string> history;

void die(const char *s);
void disableRawMode();
void enableRawMode();
int readkey();
std::string readline(const std::string prompt);
