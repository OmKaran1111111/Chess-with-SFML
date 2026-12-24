#pragma once

#include <fstream>
#include <iostream>
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "Board.h"
#include "Enums.hpp"
#include "Square.h"
#include "Move.h"
//#include "PgnManager.h"
#include "Player.h"

using namespace std;
using namespace sf;

class Game {
public:
    bool IsComplete = false;
    bool IsDraw = false;
    vector<Move> Moves;
    Player Players[2];
    string Termination = "Incomplete";

    Game();
    Game(const string pgnFileName, const int boardSideLength, const Vector2f boardOffset);
    Game(const string player1Name, const string player2Name, const int boardSideLength, const Vector2f boardOffset);

    void HandleClick(const int x, const int y);
    vector<Sprite> GetGameSprites() const;

private:
    Board board;
    Vector2f boardOffset;
    PlayerColour currentPlayerColour = White;
    vector<Piece*> pieces;

    bool canCastle(const Square* newSquare) const;
    void completeTurn();
    void deselectPiece(Piece* piece);
    Piece* getCastlingRook(const bool isKingsideCastle, const bool isQueensideCastle) const;
    Square* getCastlingRookFinalSquare(const bool isKingsideCastle, const bool isQueensideCastle) const;
    Piece* getCurrentPlayersKing() const;
    Square* getCurrentPlayersKingsSquare() const;
    vector<Piece*> getCurrentPlayersPieces() const;
    vector<Piece*> getOpponentPieces() const;
    vector<Piece*> getPiecesInPlay() const;
    Piece* getPieceOnSquare(const Square* square) const;
    Piece* getSelectedPiece() const;
    void initialise(const string player1Name, const string player2Name, const int boardSideLength, const Vector2f boardOffset);
    bool insufficientMaterialExists() const;
    bool moveIsValid(Piece* piece, Square* newSquare, bool& isKingsideCastle, bool& isQueensideCastle);
    void movePiece(Piece* piece, Square* newSquare);
    bool movePieceIfValid(Piece* piece, Square* newSquare);
    bool piecesAreInTheWay(const Piece* piece, const Square* destination) const;
    void placeMinorAndMajorPieces(const PlayerColour colour);
    void placePawns(const PlayerColour colour);
    void placePieces();
    bool playerHasValidMoves();
    Move populateMove(Piece* piece, Square* newSquare, const bool isKingsideCastle, const bool isQueensideCastle);
    void revertMove(Move move);
    bool squareIsAttacked(const Square* square) const;
};
