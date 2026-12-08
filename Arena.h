#ifndef ARENA_H
#define ARENA_H

#include <vector>
#include <string>
#include "RobotBase.h"

class Arena
{
private:
    int rows; // Arena Height
    int cols; // Arena Width

    std::vector<std::vector<char>> board; // 2D vector to represent the arena grid

    struct LoadedRobot
    {
        RobotBase* robot;
        void* handle;
        std::string name;
        char symbol;
    };

    std::vector<LoadedRobot> robots;

    const LoadedRobot* robot_at(int row, int col) const; // Checks if a robot occupies a specified cell

public:
    Arena(int height, int width); // Constructor to initialize the arena with given dimensions

    ~Arena(); // Destructor to delete robots and unload shared libraries

    Arena(const Arena&) = delete; // Prevent copying the arena

    Arena& operator=(const Arena&) = delete; // Prevent copy assignment

    void print_board() const; // Function to print the current state of the arena. Does not modify Arena.

    void place_obstacles(int flamethrowers, int pits, int mounds); // Function to place obstacles in the arena

    void load_robots(); // Function to compile and load robots from shared libraries

    void place_robots(); // Function to randomly place robots in the arena
};

#endif