shell: shell.cpp mode.cpp parser.cpp mode.h parser.h
	g++ -std=c++20 shell.cpp parser.cpp mode.cpp -o shell
