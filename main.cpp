
#include <iostream>
#include <string>
#include <vector>
#include <limits>
#include <optional>
#include <cstdlib>
#include <cctype>
#include "Game.h"

using namespace std;
using namespace sf;

const int BoardSize = 700;

int main()
{
    int userChoice = 0;
    bool inputValid = false;
    string player1Name, player2Name, WindowName;
    Game game;
    Vector2f boardOffset = Vector2f(0.0f, 0.0f);

    cout << "Welcome to Chess++" << endl;
    cout << "==================" << endl
         << endl;

    do
    {
        cout << "Please select an option: " << endl;
        cout << "[1] Start new game" << endl;
        cout << "[2] to be worked on later" << endl
             << endl;
        cout << "Enter an option: ";

        if (!(cin >> userChoice))
        {
            cout << "Invalid input type. Please enter a number." << endl;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            userChoice = 0;
            continue;
        }

        if (userChoice == 1)
        {
            inputValid = true;
        }
        else
        {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid option. Please enter a 1 or 2." << endl;
        }
    } while (!inputValid);

    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    try
    {

        cout << "Please enter name of player with White pieces: ";
        getline(cin, player1Name);

        cout << "Please enter name of player with Black pieces: ";
        getline(cin, player2Name);

        game = Game(player1Name, player2Name, BoardSize, boardOffset);
    }
    catch (const exception &ex)
    {
        cerr << "Error initializing game: " << ex.what() << endl;
        return EXIT_FAILURE;
    }
    catch (...)
    {
        cerr << "An unknown error occurred during game initialization." << endl;
        return EXIT_FAILURE;
    }
    WindowName="Chess Game: "+player1Name+" vs "+player2Name;
    RenderWindow window(VideoMode({(unsigned int)BoardSize, (unsigned int)BoardSize}), WindowName);
    window.setFramerateLimit(60);

    while (window.isOpen())
    {
        while (auto optionalEvent = window.pollEvent())
        {
            if (auto *closedEvent = optionalEvent->getIf<sf::Event::Closed>())
            {
                window.close();
            }
            else if (auto *mbPressedEvent = optionalEvent->getIf<sf::Event::MouseButtonPressed>())
            {
                if (mbPressedEvent->button == sf::Mouse::Button::Left)
                {
                    Vector2i mousePosition = mbPressedEvent->position;
                    game.HandleClick(mousePosition.x, mousePosition.y);
                }
            }
            else if (auto *keyPressedEvent = optionalEvent->getIf<sf::Event::KeyPressed>())
            {
                if (keyPressedEvent->code == sf::Keyboard::Key::Escape)
                {
                    window.close();
                }
            }
        }

        if (game.IsComplete)
        {
            window.close();
            break;
        }

        window.clear(sf::Color::Black);

        vector<Sprite> sprites = game.GetGameSprites();

        for (const auto &sprite : sprites)
        {
            window.draw(sprite);
        }

        window.display();
    }

    return 0;
}
