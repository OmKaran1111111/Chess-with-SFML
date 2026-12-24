CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra
# Bundled SFML on Windows. On Linux/macOS with SFML 3 installed: make SFML_FLAGS=
SFML_FLAGS = -Isrc/include -Lsrc/lib
LIBS = -lsfml-graphics -lsfml-window -lsfml-system

Chess: main.cpp Game.cpp Game.h Enums.hpp
	$(CXX) $(CXXFLAGS) main.cpp Game.cpp -o Chess $(SFML_FLAGS) $(LIBS)

test: tests/rules_test.cpp Game.cpp Game.h
	$(CXX) $(CXXFLAGS) tests/rules_test.cpp Game.cpp -o rules_test
	./rules_test
