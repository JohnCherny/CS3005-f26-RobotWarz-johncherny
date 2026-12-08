#ifndef ARENA_H
#define ARENA_H

#include <vector>

class Arena
{
private:
    int rows; // Arena Height
    int cols; // Arena Width

    std::vector<std::vector<char>> board; // 2D vector to represent the arena grid

public:
    Arena(int height, int width); // Constructor to initialize the arena with given dimensions

    void print_board() const; // Function to print the current state of the arena. Does not modify Arena.

    void place_obstacles(int flamethrowers, int pits, int mounds); // Function to place obstacles in the arena
};

#endif