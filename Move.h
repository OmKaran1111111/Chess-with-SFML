#pragma once

#include "Piece.h"
#include "Square.h"

struct Move {
    Piece* capturedPiece;
    bool isCapture = false;
    bool isCheck = false;
    bool isCheckmate = false;
    bool isKingsideCastle = false;
    bool isQueensideCastle = false;
    bool isEnPassant = false;
    bool isFirstMove = false;
    bool isPromotion = false;
    bool isValid = false;
    Square* newSquare;
    Square* oldSquare;
    Piece piece;
    Piece* piecePointer;
};