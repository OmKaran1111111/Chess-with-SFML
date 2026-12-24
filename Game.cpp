#include "Game.h"

using namespace std;
using namespace sf;

Game::Game() {}

Game::Game(const string player1Name, const string player2Name, const int boardSideLength, const Vector2f boardOffset)
{
    this->initialise(player1Name, player2Name, boardSideLength, boardOffset);
}

void Game::HandleClick(const int x, const int y)
{
    if (x < this->boardOffset.x ||
        y < this->boardOffset.y ||
        x > this->boardOffset.x + this->board.boardSideLength ||
        y > this->boardOffset.y + this->board.boardSideLength)
    {
        return;
    }

    Square *clickedSquare = this->board.GetSquareAtPixel(x - this->boardOffset.x, y - this->boardOffset.y);
    Piece *pieceOnSquare = this->getPieceOnSquare(clickedSquare);
    Piece *selectedPiece = this->getSelectedPiece();

    if (pieceOnSquare != NULL && pieceOnSquare->colour == this->currentPlayerColour)
    {
        this->deselectPiece(selectedPiece);
        this->board.DeselectSquare();
        pieceOnSquare->isSelected = true;
        this->board.HighlightSquare(clickedSquare);
    }
    else if (selectedPiece != NULL)
    {
        if (this->movePieceIfValid(selectedPiece, clickedSquare))
        {
            this->completeTurn();
        }
        else
        {
            this->deselectPiece(selectedPiece);
            this->board.DeselectSquare();
        }
    }
}

vector<Sprite> Game::GetGameSprites() const
{
    return board.GetBoardSprites(this->getPiecesInPlay(), currentPlayerColour, this->boardOffset);
}

bool Game::canCastle(const Square *newSquare) const
{
    Piece *king = this->getCurrentPlayersKing();

    if (king->hasMoved || this->squareIsAttacked(king->currentSquare))
    {
        return false;
    }

    Square *passThroughSquare;
    Piece *castlingRook = NULL;

    if (newSquare->coordinate.file == 7)
    {
        passThroughSquare = this->getCastlingRookFinalSquare(true, false);
        castlingRook = this->getCastlingRook(true, false);
    }
    else if (newSquare->coordinate.file == 3)
    {
        passThroughSquare = this->getCastlingRookFinalSquare(false, true);
        castlingRook = this->getCastlingRook(false, true);
    }
    else
    {
        throw 6;
    }

    if (castlingRook == NULL || castlingRook->type != Rook || castlingRook->hasMoved)
    {
        return false;
    }

    if (this->piecesAreInTheWay(king, castlingRook->currentSquare))
    {
        return false;
    }

    if (this->squareIsAttacked(passThroughSquare))
    {
        return false;
    }

    if (this->squareIsAttacked(newSquare))
    {
        return false;
    }

    return true;
}

void Game::completeTurn()
{
    this->currentPlayerColour = currentPlayerColour == White ? Black : White;

    if (this->squareIsAttacked(this->getCurrentPlayersKingsSquare()))
    {
        this->Moves.back().isCheck = true;
    }

    if (!this->playerHasValidMoves())
    {
        if (this->squareIsAttacked(this->getCurrentPlayersKingsSquare()))
        {
            int winnerIndex = this->currentPlayerColour == White ? 1 : 0;

            this->Players[winnerIndex].hasWon = true;
            this->Moves.back().isCheckmate = true;
            this->IsComplete = true;

            this->Termination = this->Players[winnerIndex].name;
            this->Termination.append(" won by checkmate.");
        }
        else
        {
            this->IsComplete = true;
            this->IsDraw = true;
            this->Termination = "Draw by stalemate";
        }
    }

    if (this->insufficientMaterialExists())
    {
        this->IsComplete = true;
        this->IsDraw = true;
        this->Termination = "Draw by insufficient material";
    }

    this->board.SwitchBoardOrientation();
}

void Game::deselectPiece(Piece *piece)
{
    if (piece != NULL)
    {
        piece->isSelected = false;
    }
}

Piece *Game::getCastlingRook(const bool isKingsideCastle, const bool isQueensideCastle) const
{
    Coordinate castlingRookCordinate;
    castlingRookCordinate.rank = this->currentPlayerColour == White ? 1 : 8;

    if (isKingsideCastle)
    {
        castlingRookCordinate.file = 8;
    }
    else if (isQueensideCastle)
    {
        castlingRookCordinate.file = 1;
    }

    return this->getPieceOnSquare(this->board.GetSquareAtCoordinate(castlingRookCordinate));
}

Square *Game::getCastlingRookFinalSquare(const bool isKingsideCastle, const bool isQueensideCastle) const
{
    Coordinate castlingRookFinalCordinate;
    castlingRookFinalCordinate.rank = this->currentPlayerColour == White ? 1 : 8;

    if (isKingsideCastle)
    {
        castlingRookFinalCordinate.file = 6;
    }
    else if (isQueensideCastle)
    {
        castlingRookFinalCordinate.file = 4;
    }

    return this->board.GetSquareAtCoordinate(castlingRookFinalCordinate);
}

Piece *Game::getCurrentPlayersKing() const
{
    vector<Piece *> currentPlayersPieces = this->getCurrentPlayersPieces();

    for (int i = 0; i < currentPlayersPieces.size(); i++)
    {
        if (currentPlayersPieces.at(i)->type == King)
        {
            return currentPlayersPieces.at(i);
        }
    }

    return NULL;
}

Square *Game::getCurrentPlayersKingsSquare() const
{
    return this->getCurrentPlayersKing()->currentSquare;
}

vector<Piece *> Game::getCurrentPlayersPieces() const
{
    vector<Piece *> nonCapturedPieces = this->getPiecesInPlay();
    vector<Piece *> currentPlayerPieces;

    for (int i = 0; i < nonCapturedPieces.size(); i++)
    {
        if (nonCapturedPieces.at(i)->colour == this->currentPlayerColour)
        {
            currentPlayerPieces.push_back(nonCapturedPieces.at(i));
        }
    }

    return currentPlayerPieces;
}

vector<Piece *> Game::getOpponentPieces() const
{
    vector<Piece *> nonCapturedPieces = this->getPiecesInPlay();
    vector<Piece *> opponentPieces;

    for (int i = 0; i < nonCapturedPieces.size(); i++)
    {
        if (nonCapturedPieces.at(i)->colour != this->currentPlayerColour)
        {
            opponentPieces.push_back(nonCapturedPieces.at(i));
        }
    }

    return opponentPieces;
}

vector<Piece *> Game::getPiecesInPlay() const
{
    vector<Piece *> nonCapturedPieces;

    for (int i = 0; i < this->pieces.size(); i++)
    {
        if (!pieces.at(i)->isCaptured)
        {
            nonCapturedPieces.push_back(pieces.at(i));
        }
    }
    return nonCapturedPieces;
}

Piece *Game::getPieceOnSquare(const Square *square) const
{
    vector<Piece *> nonCapturedPieces = this->getPiecesInPlay();

    for (int i = 0; i < nonCapturedPieces.size(); i++)
    {
        if (nonCapturedPieces.at(i)->currentSquare == square)
        {
            return nonCapturedPieces.at(i);
        }
    }

    return NULL;
}

Piece *Game::getSelectedPiece() const
{
    vector<Piece *> nonCapturedPieces = this->getPiecesInPlay();

    for (int i = 0; i < nonCapturedPieces.size(); i++)
    {
        if (nonCapturedPieces.at(i)->isSelected)
        {
            return nonCapturedPieces.at(i);
        }
    }

    return NULL;
}

void Game::initialise(const string player1Name, const string player2Name, const int boardSideLength, const Vector2f boardOffset)
{
    this->board = Board(boardSideLength);
    this->boardOffset = boardOffset;

    this->Players[0].name = player1Name;
    this->Players[0].colour = White;

    this->Players[1].name = player2Name;
    this->Players[1].colour = Black;

    this->placePieces();
}

bool Game::insufficientMaterialExists() const
{
    vector<Piece *> piecesInPlay = this->getPiecesInPlay();

    if (piecesInPlay.size() > 6)
    {
        return false;
    }

    if (piecesInPlay.size() == 2)
    {
        return true;
    }

    return false;
}

bool Game::moveIsValid(Piece *piece, Square *newSquare, bool &isKingsideCastle, bool &isQueensideCastle)
{
    vector<Coordinate> validMoveCoordinates = piece->ValidMoveCoordinates();
    bool canMoveToNewSquare = false;

    for (int i = 0; i < validMoveCoordinates.size(); i++)
    {
        Coordinate validMoveCoordinate = validMoveCoordinates.at(i);

        if (validMoveCoordinate == newSquare->coordinate)
        {
            canMoveToNewSquare = true;
            break;
        }
    }

    if (!canMoveToNewSquare)
    {
        return false;
    }

    if (this->piecesAreInTheWay(piece, newSquare))
    {
        return false;
    }

    if (piece->type == Pawn)
    {
        if (piece->CoordinateIsOnSameFile(newSquare->coordinate) && newSquare->hasPiece)
        {
            return false;
        }

        if (!piece->CoordinateIsOnSameFile(newSquare->coordinate))
        {
            Piece *pieceToCapture = this->getPieceOnSquare(newSquare);

            if (pieceToCapture == NULL)
            {
                Coordinate enPassantCoordinate(newSquare->coordinate.file, piece->currentSquare->coordinate.rank);
                pieceToCapture = this->getPieceOnSquare(this->board.GetSquareAtCoordinate(enPassantCoordinate));

                if (pieceToCapture != NULL && !pieceToCapture->capturableEnPassant)
                {
                    pieceToCapture = NULL;
                }
            }

            if (pieceToCapture == NULL)
            {
                return false;
            }
        }
    }

    if (piece->type == King && !piece->hasMoved)
    {
        if (newSquare->coordinate.file == 7)
        {
            isKingsideCastle = true;

            if (!this->canCastle(newSquare))
            {
                return false;
            }
        }
        else if (newSquare->coordinate.file == 3)
        {
            isQueensideCastle = true;

            if (!this->canCastle(newSquare))
            {
                return false;
            }
        }
    }

    Move move = this->populateMove(piece, newSquare, isKingsideCastle, isQueensideCastle);
    this->movePiece(piece, newSquare);

    if (this->squareIsAttacked(this->getCurrentPlayersKingsSquare()))
    {
        this->revertMove(move);
        return false;
    }

    this->revertMove(move);

    return true;
}

void Game::movePiece(Piece *piece, Square *newSquare)
{
    piece->currentSquare->hasPiece = false;
    piece->currentSquare = newSquare;
    piece->hasMoved = true;
    newSquare->hasPiece = true;
}

bool Game::movePieceIfValid(Piece *piece, Square *newSquare)
{
    Move move;
    vector<Piece *> piecesInPlay = this->getPiecesInPlay();
    bool isKingsideCastle = false;
    bool isQueensideCastle = false;

    if (!this->moveIsValid(piece, newSquare, isKingsideCastle, isQueensideCastle))
    {
        return false;
    }

    move = this->populateMove(piece, newSquare, isKingsideCastle, isQueensideCastle);

    this->movePiece(piece, newSquare);

    if (isKingsideCastle || isQueensideCastle)
    {
        Piece *rook = this->getCastlingRook(isKingsideCastle, isQueensideCastle);
        Square *square = this->getCastlingRookFinalSquare(isKingsideCastle, isQueensideCastle);

        this->movePiece(rook, square);
    }

    for (int i = 0; i < piecesInPlay.size(); i++)
    {
        if (piecesInPlay.at(i) != piece)
        {
            piecesInPlay.at(i)->capturableEnPassant = false;
        }
    }

    this->deselectPiece(piece);
    this->board.DeselectSquare();

    this->Moves.push_back(move);

    return true;
}

bool Game::piecesAreInTheWay(const Piece *piece, const Square *destination) const
{
    if (piece->type == Knight)
    {
        return false;
    }

    int currentRank = piece->currentSquare->coordinate.rank;
    int currentFile = piece->currentSquare->coordinate.file;
    int destinationRank = destination->coordinate.rank;
    int destinationFile = destination->coordinate.file;
    Coordinate coordinate;

    if (piece->CoordinateIsOnSameDiagonal(destination->coordinate))
    {
        if (currentRank < destinationRank)
        {
            if (currentFile < destinationFile)
            {
                for (int i = 1; i < destinationFile - currentFile; i++)
                {
                    coordinate.file = currentFile + i;
                    coordinate.rank = currentRank + i;

                    if (this->board.GetSquareAtCoordinate(coordinate)->hasPiece)
                    {
                        return true;
                    }
                }
            }
            else
            {
                for (int i = 1; i < currentFile - destinationFile; i++)
                {
                    coordinate.file = destinationFile + i;
                    coordinate.rank = destinationRank - i;

                    if (this->board.GetSquareAtCoordinate(coordinate)->hasPiece)
                    {
                        return true;
                    }
                }
            }
        }
        else
        {
            if (currentFile < destinationFile)
            {
                for (int i = 1; i < destinationFile - currentFile; i++)
                {
                    coordinate.file = currentFile + i;
                    coordinate.rank = currentRank - i;

                    if (this->board.GetSquareAtCoordinate(coordinate)->hasPiece)
                    {
                        return true;
                    }
                }
            }
            else
            {
                for (int i = 1; i < currentFile - destinationFile; i++)
                {
                    coordinate.file = destinationFile + i;
                    coordinate.rank = destinationRank + i;

                    if (this->board.GetSquareAtCoordinate(coordinate)->hasPiece)
                    {
                        return true;
                    }
                }
            }
        }
    }
    else if (piece->CoordinateIsOnSameRank(destination->coordinate))
    {
        coordinate.rank = destinationRank;

        if (currentFile < destinationFile)
        {
            for (int i = 1; i < destinationFile - currentFile; i++)
            {
                coordinate.file = currentFile + i;

                if (this->board.GetSquareAtCoordinate(coordinate)->hasPiece)
                {
                    return true;
                }
            }
        }
        else
        {
            for (int i = 1; i < currentFile - destinationFile; i++)
            {
                coordinate.file = destinationFile + i;

                if (this->board.GetSquareAtCoordinate(coordinate)->hasPiece)
                {
                    return true;
                }
            }
        }
    }
    else if (piece->CoordinateIsOnSameFile(destination->coordinate))
    {
        coordinate.file = destinationFile;

        if (currentRank < destinationRank)
        {
            for (int i = 1; i < destinationRank - currentRank; i++)
            {
                coordinate.rank = currentRank + i;

                if (this->board.GetSquareAtCoordinate(coordinate)->hasPiece)
                {
                    return true;
                }
            }
        }
        else
        {
            for (int i = 1; i < currentRank - destinationRank; i++)
            {
                coordinate.rank = destinationRank + i;

                if (this->board.GetSquareAtCoordinate(coordinate)->hasPiece)
                {
                    return true;
                }
            }
        }
    }

    return false;
}

void Game::placeMinorAndMajorPieces(PlayerColour colour)
{
    for (int i = 0; i < 8; i++)
    {
        Coordinate startingCoordinate;
        startingCoordinate.file = i + 1;

        startingCoordinate.rank = colour == White ? 1 : 8;

        PieceType type;
        switch (startingCoordinate.file)
        {
        case 1:
        case 8:
            type = Rook;
            break;
        case 2:
        case 7:
            type = Knight;
            break;
        case 3:
        case 6:
            type = Bishop;
            break;
        case 4:
            type = Queen;
            break;
        case 5:
            type = King;
            break;
        }

        Square *startingSquare = this->board.GetSquareAtCoordinate(startingCoordinate);
        startingSquare->hasPiece = true;
        pieces.push_back(new Piece(colour, startingSquare, type));
    }
}

void Game::placePawns(PlayerColour colour)
{
    for (int i = 0; i < 8; i++)
    {
        Coordinate startingCoordinate;
        startingCoordinate.file = i + 1;

        startingCoordinate.rank = colour == White ? 2 : 7;

        Square *startingSquare = this->board.GetSquareAtCoordinate(startingCoordinate);
        startingSquare->hasPiece = true;
        pieces.push_back(new Piece(colour, startingSquare, Pawn));
    }
}

void Game::placePieces()
{
    placePawns(White);
    placePawns(Black);

    placeMinorAndMajorPieces(White);
    placeMinorAndMajorPieces(Black);
}

bool Game::playerHasValidMoves()
{
    vector<Piece *> currentPlayersPieces = this->getCurrentPlayersPieces();

    for (int i = 0; i < currentPlayersPieces.size(); i++)
    {
        Piece *piece = currentPlayersPieces.at(i);
        vector<Coordinate> validMoveCoordinates = piece->ValidMoveCoordinates();

        for (int j = 0; j < validMoveCoordinates.size(); j++)
        {
            Square *square = this->board.GetSquareAtCoordinate(validMoveCoordinates.at(j));

            if (square == NULL)
            {
                continue;
            }

            bool isKingsideCastle, isQueensideCastle;

            if (this->moveIsValid(piece, square, isKingsideCastle, isQueensideCastle))
            {
                return true;
            }
        }
    }

    return false;
}

Move Game::populateMove(Piece *piece, Square *newSquare, const bool isKingsideCastle, const bool isQueensideCastle)
{
    Move move;

    move.isFirstMove = !piece->hasMoved;
    move.newSquare = newSquare;
    move.oldSquare = piece->currentSquare;
    move.piecePointer = piece;
    move.piece = piece->Copy();

    if (isKingsideCastle)
    {
        move.isKingsideCastle = true;
        return move;
    }
    else if (isQueensideCastle)
    {
        move.isQueensideCastle = true;
        return move;
    }

    Piece *pieceToCapture = this->getPieceOnSquare(newSquare);

    if (piece->type == Pawn && pieceToCapture == NULL)
    {
        Coordinate enPassantCoordinate(piece->currentSquare->coordinate.rank, newSquare->coordinate.file);
        pieceToCapture = this->getPieceOnSquare(this->board.GetSquareAtCoordinate(enPassantCoordinate));

        if (pieceToCapture != NULL && !pieceToCapture->capturableEnPassant)
        {
            pieceToCapture = NULL;
        }
    }

    if (pieceToCapture != NULL)
    {
        pieceToCapture->Capture();
        move.isCapture = true;
        move.capturedPiece = pieceToCapture;
    }

    if (piece->type == Pawn && !piece->hasMoved)
    {
        if ((this->currentPlayerColour == White && newSquare->coordinate.rank == 4) ||
            (this->currentPlayerColour == Black && newSquare->coordinate.rank == 5))
        {
            piece->capturableEnPassant = true;
        }
    }

    if (piece->type == Pawn)
    {
        if ((piece->colour == White && newSquare->coordinate.rank == 8) ||
            (piece->colour == Black && newSquare->coordinate.rank == 1))
        {
            piece->Promote();
            move.isPromotion = true;
        }
    }

    return move;
}

void Game::revertMove(Move move)
{
    if (move.isPromotion)
    {
        move.piecePointer->type = Pawn;
    }

    if (move.isCapture)
    {
        move.capturedPiece->isCaptured = false;
    }

    if (move.isFirstMove)
    {
        move.piecePointer->hasMoved = false;
    }

    move.piecePointer->capturableEnPassant = false;
    move.piecePointer->currentSquare->hasPiece = false;
    move.piecePointer->currentSquare = move.oldSquare;
    move.oldSquare->hasPiece = true;
}

bool Game::squareIsAttacked(const Square *square) const
{
    vector<Piece *> opponentPieces = this->getOpponentPieces();

    for (int i = 0; i < opponentPieces.size(); i++)
    {
        vector<Coordinate> validMoveCoordinates = opponentPieces.at(i)->ValidMoveCoordinates();

        for (int j = 0; j < validMoveCoordinates.size(); j++)
        {
            if (validMoveCoordinates.at(j) == square->coordinate)
            {
                if (opponentPieces.at(i)->type == Pawn &&
                    opponentPieces.at(i)->currentSquare->coordinate.file == square->coordinate.file)
                {
                    continue;
                }

                if (!this->piecesAreInTheWay(opponentPieces.at(i), square))
                {
                    return true;
                }
            }
        }
    }
    return false;
}