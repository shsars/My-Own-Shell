#include "history.h"
#include <fstream>
#include <iostream>
#include <vector>

using namespace std;

string historyPath() {
  const char *home = getenv("HOME");
  return home ? string(home) + "/.shellHistory" : ".shellHistory";
}

vector<string> history;
void cmdHistory(const vector<string> &args) {
  int counter = 1;
  for (string command : history) {
    cout << counter << " " << command << endl;
    counter++;
  }
}

void saveHistory(const string &command) {

  if (history.empty() || command != history.back()) {
    ofstream write;
    write.open(historyPath(), ios::app);
    write << command << endl;
    history.push_back(command);
    write.close();
  }
}

void loadHistroy() {
  ifstream read;
  string line;
  read.open(historyPath());
  while (getline(read, line)) {
    if (!line.empty())
      history.push_back(line);
  }
}
