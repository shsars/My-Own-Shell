#include "mode.h"
#include "history.h"
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <errno.h>
#include <iostream>
#include <poll.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>
#include <vector>

struct termios orig_termios;
bool getEOF = false;

void die(const char *s) {
  perror(s);
  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios) == -1) {
    perror("set");
    exit(1);
  }
  exit(1);
}

void disableRawMode() {
  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios) == -1)
    die("disable raw mode -> tcsetattr");
}

void enableRawMode() {
  // save original configuration
  if (tcgetattr(STDIN_FILENO, &orig_termios) == -1)
    die("enable raw mode -> tcgetattr");
  // modify terminal configuration
  struct termios raw = orig_termios;

  // ICRNL -> Remove  translating input \r into \n
  // INPCK -> Disable pairty checking
  // ISTRIP -> Remove stripping of 8th bit of each input byte
  // IXON -> Do not stop data with Ctrl-S and Ctrl-Q
  raw.c_iflag &= ~(ICRNL | INPCK | ISTRIP | IXON);

  // OPOST -> Turn off output processing (translate \n into \r\n)
  raw.c_oflag &= ~(OPOST);

  // Set character size 8 bits per byte
  raw.c_cflag |= CS8;

  // ECHO -> stop typing back what is written
  // ICANON -> Disable canonical mode, read byte-by-byte instea dof line-by-line
  // IEXTEN -> Do not wait after pressing Ctrl-V
  // ISIG => Turn off signals
  raw.c_lflag &= ~(ICANON | IEXTEN | ECHO);

  // Minimum number of bytes of input needed before read() can return
  raw.c_cc[VMIN] = 1;

  // Maximum amount of time to wait before read() returns. Tenths off
  // a second. 100 milliseconds
  raw.c_cc[VTIME] = 0;

  // set new configuration
  if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1)
    die("enalbe raw mode -> tcsetattr");
}

int readkey() {
  struct pollfd pfd;
  pfd.fd = 0;
  pfd.events = POLLIN;
  char c = '\0';
  char seq[2];

  if (read(STDIN_FILENO, &c, 1) == -1) {
    if (errno != EINTR)
      die("read");
    else
      return CTRL_C;
  }

  if (c != 27) {
    return static_cast<unsigned char>(c);
  }

  if (poll(&pfd, 1, 50) > 0) {
    ssize_t bytes_read = read(STDIN_FILENO, seq, 2);
    if (bytes_read == -1)
      die("reading seq");
    else if (seq[0] == '[' && bytes_read == 2) {
      switch (seq[1]) {
      case 'A':
        return ARROW_UP;
        break;
      case 'B':
        return ARROW_DOWN;
        break;
      case 'C':
        return ARROW_RIGHT;
        break;
      case 'D':
        return ARROW_LEFT;
        break;
      }
    }
  }
  return 27;
}

std::string readline(const std::string prompt) {

  if (!isatty(STDIN_FILENO)) {
    std::string line;
    if (!std::getline(std::cin, line))
      gotEOF = true;
    return line;
  }

  enableRawMode();
  std::string line = "";
  std::string typingLine;
  signed int cursorLoc = 0;
  int typedC = 0;
  signed int historyLoc = history.size();

  std::cout << '\r';
  std::cout << "\033[K";
  std::cout << prompt << line;
  std::cout.flush();
  while (true) {
    typedC = readkey();
    switch (typedC) {
    case '\r':
      std::cout << "\r\n";
      disableRawMode();
      return line;
      break;
    case ARROW_UP:
      if (0 <= historyLoc - 1) {
        historyLoc--;
        line = history[historyLoc];
        cursorLoc = history[historyLoc].size();
      }
      break;
    case ARROW_DOWN:
      if (static_cast<int>(history.size()) > (historyLoc + 1)) {
        historyLoc++;
        line = history[historyLoc];
        cursorLoc = history[historyLoc].size();

      } else if (static_cast<int>(history.size()) == historyLoc + 1) {

        historyLoc++;
        cursorLoc = typingLine.size();
        line = typingLine;
      }
      break;
    case ARROW_LEFT:
      if (cursorLoc != 0) {
        --cursorLoc;
      }
      break;
    case ARROW_RIGHT:
      if (cursorLoc < static_cast<int>(line.size()))
        ++cursorLoc;
      break;
    case CTRL_C:
      disableRawMode();
      return "";
      break;
    case 4:
      disableRawMode();
      gotEOF = true;
      return "";
      break;

    default:

      if (isprint(typedC)) {
        line.insert(line.begin() + cursorLoc, typedC);
        ++cursorLoc;
      } else if (typedC == 8 || typedC == 127) {
        if (cursorLoc != 0) {
          line.erase(line.begin() + (cursorLoc - 1));
          cursorLoc -= 1;
        }
      } else {
        continue;
      }

      break;
    }

    int numOfCharAfterCursor = line.size() - cursorLoc;
    std::cout << '\r';
    std::cout << "\033[K";
    std::cout << prompt << line;
    if (numOfCharAfterCursor > 0) {
      std::cout << "\033[" << numOfCharAfterCursor << "D";
    }
    std::cout.flush();
    if (historyLoc == static_cast<int>(history.size())) {
      typingLine = line;
    }
  }
  disableRawMode();
  return line;
}
