#pragma once

#include <string>

using namespace std;

class Coordinate
{
public:
    int file;
    int rank;

    bool operator==(const Coordinate &rhs) const
    {
        return (file == rhs.file) && (rank == rhs.rank);
    }

    Coordinate() {}
    Coordinate(const int file, const int rank)
    {
        this->file = file;
        this->rank = rank;
    }

    Coordinate(const string coordinateString)
    {
        this->file = (int)coordinateString[0] - 96;
        this->rank = (int)coordinateString[1] - 48;
    }
};
