#ifndef ARENA_H
#define ARENA_H

#include <vector>
#include <string>
#include <utility>
#include <iostream>
#include "RobotBase.h"

class Arena
{
private:
    int rows; // Arena height
    int cols; // Arena width

    std::vector<std::vector<char>> board; // 2D arena grid

    struct LoadedRobot
    {
        RobotBase* robot;
        void* handle;
        std::string name;
        char symbol;
    };

    std::vector<LoadedRobot> robots;

    const LoadedRobot* robot_at(int row, int col) const;
    bool in_bounds(int row, int col) const;
    char cell_at(int row, int col) const;
    std::vector<RadarObj> scan_radar(RobotBase* robot, int direction) const;
    int apply_damage(RobotBase* robot, int min_damage, int max_damage);
    void handle_movement(const LoadedRobot& loaded, int direction, int distance, std::ostream& out);
    std::vector<std::pair<int, int>> shot_path(int start_row, int start_col, int target_row, int target_col) const;
    void handle_shot(const LoadedRobot& loaded, int target_row, int target_col, std::ostream& out);
    void fire_railgun(const LoadedRobot& loaded, int target_row, int target_col, std::ostream& out);
    void fire_flamethrower(const LoadedRobot& loaded, int target_row, int target_col, std::ostream& out);
    void fire_hammer(const LoadedRobot& loaded, int target_row, int target_col, std::ostream& out);
    void fire_grenade(const LoadedRobot& loaded, int target_row, int target_col, std::ostream& out);
    int count_living_robots() const;

public:
    Arena(int height, int width);
    ~Arena();
    Arena(const Arena&) = delete;
    Arena& operator=(const Arena&) = delete;
    void print_board(std::ostream& out = std::cout) const;
    void place_obstacles(int flamethrowers, int pits, int mounds);
    void load_robots();
    void place_robots();
    void run_game(int max_rounds, double sleep_interval, bool game_state_live);
};

#endif
