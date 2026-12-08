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

    std::vector<std::vector<char>> board; // 2D arena grid

    struct LoadedRobot
    {
        RobotBase* robot;
        void* handle;
        std::string name;
        char symbol;
    };

    std::vector<LoadedRobot> robots;

    const LoadedRobot* robot_at(int row, int col) const; // Checks if a robot occupies a specified cell

    bool in_bounds(int row, int col) const; // Checks if coordinates are within the arena

    char cell_at(int row, int col) const; // Returns the contents of a cell

    std::vector<RadarObj> scan_radar(RobotBase* robot, int direction) const; // Scans the arena for objects

    void handle_movement(const LoadedRobot& loaded, int direction, int distance); // Handles robot movement and collisions

    int apply_damage(RobotBase* robot, int min_damage, int max_damage); // Calculates and applies damage to a robot
    
public:
    Arena(int height, int width); // Constructor

    ~Arena(); // Destructor

    Arena(const Arena&) = delete;

    Arena& operator=(const Arena&) = delete;

    void print_board() const;

    void place_obstacles(int flamethrowers, int pits, int mounds);

    void load_robots();

    void place_robots();

    void test_radar(); // Temporarily tests the radar functionality
};

#endif