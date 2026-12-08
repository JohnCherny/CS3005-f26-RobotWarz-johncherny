#include "Arena.h"
#include <iostream>
#include <iomanip>

// Constructor to initialize the arena with given dimensions
Arena::Arena(int height, int width)
{
    rows = height;
    cols = width;

    board.resize(rows, std::vector<char>(cols, '.'));
}

// Function to print the current state of the arena. Does not modify Arena.
void Arena::print_board() const
{
    std::cout << "    ";

    for (int col = 0; col < cols; col++)
    {
        std::cout << std::setw(3) << col;
    }

    std::cout << "\n";

    for (int row = 0; row < rows; row++)
    {
        std::cout << std::setw(3) << row << " ";

        for (int col = 0; col < cols; col++)
        {
            std::cout << std::setw(3) << board[row][col];
        }

        std::cout << "\n";
    }
}