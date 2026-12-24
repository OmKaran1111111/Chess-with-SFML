#pragma once

#include <SFML/Graphics.hpp>
#include <string>

#include "Coordinate.h"
#include "Enums.hpp"

using namespace std;
using namespace sf;

class Square
{
public:
    Coordinate coordinate;
    bool isSelected = false;
    bool hasPiece = false;

    Square();

    Square(const int rank, const int file);

    void Deselect();

    string GetAlgebraicCoordinate() const;

    Sprite GetSprite(const IntRect renderSquare) const;
    void Select();

    bool operator==(const Square &rhs) const
    {
        return coordinate == rhs.coordinate;
    }

    bool operator==(Square *rhs) const
    {
        if (rhs == NULL)
        {
            return false;
        }

        return (coordinate.file == rhs->coordinate.file) && (coordinate.rank == rhs->coordinate.rank);
    }

private:
    Color getColorForSquare() const;
};