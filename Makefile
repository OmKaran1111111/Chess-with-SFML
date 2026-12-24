all: compile link

compile: 
	g++ -Isrc/include -c main.cpp Board.cpp Game.cpp Piece.cpp Square.cpp
#	g++ -Isrc/include -c main.cpp
link:
	g++ main.o  Board.o Game.o Piece.o Square.o -o Chess -Lsrc/lib -lsfml-graphics -lsfml-window -lsfml-system
#	g++ main.o -o Chess -Lsrc/lib -lsfml-graphics -lsfml-window -lsfml-system



