#include "Board.h"
#include <iostream>
#include <stdexcept>

using namespace std;
using namespace sf;

Board::Board() : boardSideLength(0), squareSideLength(0), boardOrientation(WhiteUp), selectedSquare(nullptr) {}

Board::Board(int boardSideLength)
    : boardSideLength(boardSideLength),
      squareSideLength(boardSideLength / 8),
      boardOrientation(WhiteUp),
      selectedSquare(nullptr)
{
    if (squareSideLength <= 0)
    {
        cerr << "Error: boardSideLength results in zero or negative squareSideLength." << endl;
        throw runtime_error("Invalid board dimensions");
    }

    initialiseTextures();
    initialiseSquares();
}

Square *Board::GetSquareAtCoordinate(const Coordinate &coordinate) const
{
    for (Square *sq : squares)
    {
        if (sq->coordinate == coordinate)
            return sq;
    }
    return nullptr;
}

Square *Board::GetSquareAtPixel(int x, int y) const
{
    if (squareSideLength == 0)
        return nullptr;
    Coordinate coordinate;

    if (boardOrientation == WhiteUp)
    {
        coordinate.file = (x / squareSideLength) + 1;
        coordinate.rank = 8 - (y / squareSideLength);
    }
    else
    {
        coordinate.file = 8 - (x / squareSideLength);
        coordinate.rank = (y / squareSideLength) + 1;
    }

    return GetSquareAtCoordinate(coordinate);
}

void Board::HighlightSquare(Square *square)
{
    selectedSquare = square;
    if (square)
        square->Select();
}

void Board::DeselectSquare()
{
    if (selectedSquare)
        selectedSquare->Deselect();
    selectedSquare = nullptr;
}

vector<Sprite> Board::GetBoardSprites(const vector<Piece *> &piecesInPlay,
                                      PlayerColour currentPlayerColour,
                                      const Vector2f offset) const
{
    vector<Sprite> boardSprites;
    // Define sub-rectangle for a square's sprite
    IntRect renderSquare({0, 0}, {squareSideLength, squareSideLength});

    for (int file = 1; file <= 8; ++file)
    {
        for (int rank = 1; rank <= 8; ++rank)
        {
            Coordinate coord(file, rank);
            Square *square = GetSquareAtCoordinate(coord);
            if (!square)
            {
                cerr << "Warning: Could not find square at " << file << "," << rank << endl;
                continue;
            }

            Vector2f position;
            if (boardOrientation == WhiteUp)
            {
                position.x = squareSideLength * (square->coordinate.file - 1) + offset.x;
                position.y = squareSideLength * (8 - square->coordinate.rank) + offset.y;
            }
            else
            {
                position.x = squareSideLength * (8 - square->coordinate.file) + offset.x;
                position.y = squareSideLength * (square->coordinate.rank - 1) + offset.y;
            }

            // Square sprite
            Sprite squareSprite = square->GetSprite(renderSquare);
            squareSprite.setPosition(position);
            boardSprites.push_back(squareSprite);

            // Piece sprite
            for (Piece *piece : piecesInPlay)
            {
                if (piece && piece->currentSquare == square)
                {
                    boardSprites.push_back(getPieceSprite(position, piece));
                    break;
                }
            }
        }
    }

    return boardSprites;
}

void Board::SwitchBoardOrientation()
{
    boardOrientation = (boardOrientation == WhiteUp) ? BlackUp : WhiteUp;
}

Sprite Board::getPieceSprite(const Vector2f position, const Piece *piece) const
{
    if (!piece)
    {
        throw invalid_argument("getPieceSprite called with null piece.");
    }

    const Texture *pieceTexture = nullptr;
    switch (piece->type)
    {
    case Bishop:
        pieceTexture = (piece->colour == White) ? &whiteBishopTexture : &blackBishopTexture;
        break;
    case King:
        pieceTexture = (piece->colour == White) ? &whiteKingTexture : &blackKingTexture;
        break;
    case Knight:
        pieceTexture = (piece->colour == White) ? &whiteKnightTexture : &blackKnightTexture;
        break;
    case Pawn:
        pieceTexture = (piece->colour == White) ? &whitePawnTexture : &blackPawnTexture;
        break;
    case Queen:
        pieceTexture = (piece->colour == White) ? &whiteQueenTexture : &blackQueenTexture;
        break;
    case Rook:
        pieceTexture = (piece->colour == White) ? &whiteRookTexture : &blackRookTexture;
        break;
    default:
        throw runtime_error("Unknown piece type encountered.");
    }

    Sprite sprite(*pieceTexture);
    sprite.setPosition(position);
    return sprite;
}
void Board::initialiseTextures()
{
    if (squareSideLength <= 0)
    {
        throw runtime_error("Cannot initialize textures with invalid square size");
    }
    if (!whiteBishopTexture.loadFromFile("data/w_bishop.png"))
        throw runtime_error("Couldn't load w_bishop.png");
    if (!whiteKingTexture.loadFromFile("data/w_king.png"))
        throw runtime_error("Couldn't load w_king.png");
    if (!whiteKnightTexture.loadFromFile("data/w_knight.png"))
        throw runtime_error("Couldn't load w_knight.png");
    if (!whitePawnTexture.loadFromFile("data/w_pawn.png"))
        throw runtime_error("Couldn't load w_pawn.png");
    if (!whiteQueenTexture.loadFromFile("data/w_queen.png"))
        throw runtime_error("Couldn't load w_queen.png");
    if (!whiteRookTexture.loadFromFile("data/w_rook.png"))
        throw runtime_error("Couldn't load w_rook.png");
    if (!blackBishopTexture.loadFromFile("data/b_bishop.png"))
        throw runtime_error("Couldn't load b_bishop.png");
    if (!blackKingTexture.loadFromFile("data/b_king.png"))
        throw runtime_error("Couldn't load b_king.png");
    if (!blackKnightTexture.loadFromFile("data/b_knight.png"))
        throw runtime_error("Couldn't load b_knight.png");
    if (!blackPawnTexture.loadFromFile("data/b_pawn.png"))
        throw runtime_error("Couldn't load b_pawn.png");
    if (!blackQueenTexture.loadFromFile("data/b_queen.png"))
        throw runtime_error("Couldn't load b_queen.png");
    if (!blackRookTexture.loadFromFile("data/b_rook.png"))
        throw runtime_error("Couldn't load b_rook.png");
}

void Board::initialiseSquares()
{
    squares.clear();
    squares.reserve(64);
    for (int file = 1; file <= 8; ++file)
    {
        for (int rank = 1; rank <= 8; ++rank)
        {
            squares.push_back(new Square(file, rank));
        }
    }
}
