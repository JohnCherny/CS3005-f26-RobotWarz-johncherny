#include "Arena.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <random>
#include <utility>
#include <stdexcept>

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

// Function to place obstacles in the arena. It creates a list of empty cells, 
// shuffles them, and places the specified number of flamethrowers, 
// pits, and mounds in random empty locations.
void Arena::place_obstacles(int flamethrowers, int pits, int mounds)
{
    std::vector<std::pair<int, int>> empty_cells;

    for (int row = 0; row < rows; row++)
    {
        for (int col = 0; col < cols; col++)
        {
            if (board[row][col] == '.')
            {
                empty_cells.push_back({row, col});
            }
        }
    }

    if (flamethrowers < 0 || pits < 0 || mounds < 0)
    {
        throw std::runtime_error("Invalid obstacle count.");
    }

    long long total_obstacles =
        static_cast<long long>(flamethrowers) + pits + mounds;

    if (total_obstacles >= static_cast<long long>(empty_cells.size()))
    {
        throw std::runtime_error(
            "Too many obstacles for the arena size."
        );
    }

    std::random_device rd;
    std::mt19937 generator(rd());

    std::shuffle(empty_cells.begin(), empty_cells.end(), generator);

    int index = 0;

    for (int i = 0; i < flamethrowers; i++)
    {
        auto [row, col] = empty_cells[index++];
        board[row][col] = 'F';
    }

    for (int i = 0; i < pits; i++)
    {
        auto [row, col] = empty_cells[index++];
        board[row][col] = 'P';
    }

    for (int i = 0; i < mounds; i++)
    {
        auto [row, col] = empty_cells[index++];
        board[row][col] = 'M';
    }
}