#ifndef GAMECONFIG_H
#define GAMECONFIG_H

#include <string>

struct GameConfig //like a class but all members are public by default.
{
    // Game configuration parameters
    int rows = 0;
    int cols = 0;
    int max_rounds = 0;
    double sleep_interval = 0.0;
    bool game_state_live = false;
    int flamethrowers = 0;
    int pits = 0;
    int mounds = 0;
};

GameConfig load_config(const std::string& filename);

#endif