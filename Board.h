#pragma once

#include <iostream>
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "Enums.hpp"
#include "Piece.h"
#include "Square.h"

using namespace std;
using namespace sf;


class Board
{
public:
    int boardSideLength;
    int squareSideLength;
    vector<Square *> squares;

    Texture whiteBishopTexture;
    Texture whiteKingTexture;
    Texture whiteKnightTexture;
    Texture whitePawnTexture;
    Texture whiteQueenTexture;
    Texture whiteRookTexture;
    Texture blackBishopTexture;
    Texture blackKingTexture;
    Texture blackKnightTexture;
    Texture blackPawnTexture;
    Texture blackQueenTexture;
    Texture blackRookTexture;

    Board();
    Board(const int boardSideLength);

    Square *GetSquareAtCoordinate(const Coordinate &coordinate) const;
    Square *GetSquareAtPixel(const int x, const int y) const;
    void HighlightSquare(Square *square);
    void DeselectSquare();
    vector<Sprite> GetBoardSprites(const vector<Piece *> &piecesInPlay, const PlayerColour currentPlayerColour, const Vector2f offset) const;
    void SwitchBoardOrientation();

private:
    Square *selectedSquare;
    BoardOrientation boardOrientation;

    Sprite getPieceSprite(const Vector2f coordinate, const Piece *piece) const;
    void initialiseTextures();
    void initialiseSquares();
};
