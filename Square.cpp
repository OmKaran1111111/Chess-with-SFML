#include "Square.h"
#include <stdexcept>

namespace
{
    sf::Texture &getSquareTileset()
    {
        static sf::Texture texture;
        static bool loaded = false;
        if (!loaded)
        {
            if (!texture.loadFromFile("assets/tiles.png"))
            {
                throw std::runtime_error("Failed to load square‐tiles texture");
            }
            loaded = true;
        }
        return texture;
    }
}

using namespace std;
using namespace sf;

Square::Square() {}

Square::Square(const int rank, const int file)
{
    this->coordinate = Coordinate(rank, file);
}

void Square::Deselect()
{
    this->isSelected = false;
}

string Square::GetAlgebraicCoordinate() const
{
    return char(96 + this->coordinate.file) + to_string(this->coordinate.rank);
}

Sprite Square::GetSprite(const IntRect renderSquare) const
{
    Texture &atlas = getSquareTileset();
    Sprite squareSprite(atlas, renderSquare);
    squareSprite.setColor(this->getColorForSquare());
    return squareSprite;
}

void Square::Select()
{
    this->isSelected = true;
}

Color Square::getColorForSquare() const
{
    SquareColour squareColour;

    if (this->isSelected)
    {
        squareColour = Selected;
    }
    else if (this->coordinate.file % 2 == 0)
    {
        squareColour = (this->coordinate.rank % 2 == 0 ? Dark : Light);
    }
    else
    {
        squareColour = (this->coordinate.rank % 2 == 0 ? Light : Dark);
    }

    switch (squareColour)
    {
    case Selected:
        return Color(186, 202, 68);
    case Light:
        return Color(238, 238, 210);
    case Dark:
        return Color(118, 150, 86);
    default:
        throw 12;
    }
}
