#pragma once

#include <vector>

#include "Enums.hpp"
#include "Square.h"

using namespace std;

class Piece {
public:
    bool capturableEnPassant = false;
    PlayerColour colour;
    Square* currentSquare;
    bool hasMoved = false;
    bool isCaptured = false;
    bool isSelected = false;
    PieceType type;
    Piece();
    Piece(const PlayerColour colour, Square* startingSquare, const PieceType type);
    void Capture();
    bool CoordinateIsOnSameDiagonal(const Coordinate& newSquare) const;
    bool CoordinateIsOnSameFile(const Coordinate& newSquare) const;
    bool CoordinateIsOnSameRank(const Coordinate& newSquare) const;
    Piece Copy();
    char GetPieceCharRepresentation() const;
    void Promote();
    vector<Coordinate> ValidMoveCoordinates() const;
};

