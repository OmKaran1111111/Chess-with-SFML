#include "Piece.h"

using namespace std;

Piece::Piece() {}

Piece::Piece(const PlayerColour colour, Square *startingSquare, const PieceType type)
{
    this->colour = colour;
    this->currentSquare = startingSquare;
    this->type = type;
}

void Piece::Capture()
{
    this->isCaptured = true;
}

bool Piece::CoordinateIsOnSameDiagonal(const Coordinate &newCoordinate) const
{
    for (int i = 0; i < 8; i++)
    {
        if (newCoordinate.file + i == this->currentSquare->coordinate.file &&
            newCoordinate.rank + i == this->currentSquare->coordinate.rank)
        {
            return true;
        }
        else if (newCoordinate.file - i == this->currentSquare->coordinate.file &&
                 newCoordinate.rank - i == this->currentSquare->coordinate.rank)
        {
            return true;
        }
        else if (newCoordinate.file + i == this->currentSquare->coordinate.file &&
                 newCoordinate.rank - i == this->currentSquare->coordinate.rank)
        {
            return true;
        }
        else if (newCoordinate.file - i == this->currentSquare->coordinate.file &&
                 newCoordinate.rank + i == this->currentSquare->coordinate.rank)
        {
            return true;
        }
    }

    return false;
}

bool Piece::CoordinateIsOnSameFile(const Coordinate &newCoordinate) const
{
    return newCoordinate.file == this->currentSquare->coordinate.file;
}

bool Piece::CoordinateIsOnSameRank(const Coordinate &newCoordinate) const
{
    return newCoordinate.rank == this->currentSquare->coordinate.rank;
}

Piece Piece::Copy()
{
    Piece piece;
    piece.capturableEnPassant = this->capturableEnPassant;
    piece.colour = this->colour;
    piece.currentSquare = this->currentSquare;
    piece.hasMoved = this->hasMoved;
    piece.isCaptured = this->isCaptured;
    piece.isSelected = this->isSelected;
    piece.type = this->type;

    return piece;
}

char Piece::GetPieceCharRepresentation() const
{
    switch (this->type)
    {
    case Pawn:
        return -1;
    case Knight:
        return 'N';
    case Bishop:
        return 'B';
    case Rook:
        return 'R';
    case Queen:
        return 'Q';
    case King:
        return 'K';
    }
}

void Piece::Promote()
{
    if (this->type != Pawn)
    {
        throw 11;
    }

    this->type = Queen;
}

vector<Coordinate> Piece::ValidMoveCoordinates() const
{
    vector<Coordinate> possibleMoveCoords;

    int currentRank = this->currentSquare->coordinate.rank;
    int currentFile = this->currentSquare->coordinate.file;

    int moveDirection = this->colour == White ? 1 : -1;

    switch (this->type)
    {
    case Pawn:
        possibleMoveCoords.push_back(Coordinate(currentFile - 1, currentRank + moveDirection));
        possibleMoveCoords.push_back(Coordinate(currentFile, currentRank + moveDirection));
        possibleMoveCoords.push_back(Coordinate(currentFile + 1, currentRank + moveDirection));

        if (!this->hasMoved)
        {
            possibleMoveCoords.push_back(Coordinate(currentFile, currentRank + (moveDirection * 2)));
        }
        break;
    case Knight:
        possibleMoveCoords.push_back(Coordinate(currentFile + 2, currentRank + 1));
        possibleMoveCoords.push_back(Coordinate(currentFile - 2, currentRank + 1));
        possibleMoveCoords.push_back(Coordinate(currentFile + 2, currentRank - 1));
        possibleMoveCoords.push_back(Coordinate(currentFile - 2, currentRank - 1));

        possibleMoveCoords.push_back(Coordinate(currentFile + 1, currentRank + 2));
        possibleMoveCoords.push_back(Coordinate(currentFile - 1, currentRank + 2));
        possibleMoveCoords.push_back(Coordinate(currentFile + 1, currentRank - 2));
        possibleMoveCoords.push_back(Coordinate(currentFile - 1, currentRank - 2));
        break;
    case Bishop:
        for (int file = 1; file <= 8; file++)
        {
            for (int rank = 1; rank <= 8; rank++)
            {
                Coordinate coordinate = Coordinate(file, rank);

                if (this->CoordinateIsOnSameDiagonal(coordinate))
                {
                    possibleMoveCoords.push_back(coordinate);
                }
            }
        }
        break;
    case Rook:
        for (int i = 1; i <= 8; i++)
        {
            possibleMoveCoords.push_back(Coordinate(this->currentSquare->coordinate.file, i));
            possibleMoveCoords.push_back(Coordinate(i, this->currentSquare->coordinate.rank));
        }
        break;
    case Queen:
        for (int file = 1; file <= 8; file++)
        {
            for (int rank = 1; rank <= 8; rank++)
            {
                Coordinate coordinate = Coordinate(file, rank);

                if (this->CoordinateIsOnSameDiagonal(coordinate) ||
                    this->CoordinateIsOnSameRank(coordinate) ||
                    this->CoordinateIsOnSameFile(coordinate))
                {
                    possibleMoveCoords.push_back(coordinate);
                }
            }
        }
        break;
    case King:
        if (!this->hasMoved)
        {
            possibleMoveCoords.push_back(Coordinate(currentFile - 2, currentRank));
            possibleMoveCoords.push_back(Coordinate(currentFile + 2, currentRank));
        }

        possibleMoveCoords.push_back(Coordinate(currentFile - 1, currentRank + 1));
        possibleMoveCoords.push_back(Coordinate(currentFile, currentRank + 1));
        possibleMoveCoords.push_back(Coordinate(currentFile + 1, currentRank + 1));

        possibleMoveCoords.push_back(Coordinate(currentFile - 1, currentRank));
        possibleMoveCoords.push_back(Coordinate(currentFile + 1, currentRank));

        possibleMoveCoords.push_back(Coordinate(currentFile - 1, currentRank - 1));
        possibleMoveCoords.push_back(Coordinate(currentFile, currentRank - 1));
        possibleMoveCoords.push_back(Coordinate(currentFile + 1, currentRank - 1));
    }

    return possibleMoveCoords;
}
