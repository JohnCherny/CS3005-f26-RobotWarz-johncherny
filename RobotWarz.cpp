#include "Arena.h"
#include "GameConfig.h"
#include <iostream>
#include <exception>


int main(int argc, char* argv[])
{
    // Check for the correct number of command-line arguments
    if (argc != 2)
    {
        std::cerr << "Usage: ./RobotWarz config.txt\n";
        return 1;
    }

    // Load the game configuration from the specified file
    try
    {
        GameConfig config = load_config(argv[1]);

        std::cout << "Welcome to RobotWarz!\n\n";

        std::cout << "Game Configuration:\n";

        std::cout << "Arena Size: " << config.rows << " x "<< config.cols << "\n";

        std::cout << "Max Rounds: " << config.max_rounds << "\n";

        std::cout << "Sleep Interval: " << config.sleep_interval << "\n";

        std::cout << "Live Mode: " << std::boolalpha << config.game_state_live << "\n";

        std::cout << "Flamethrowers: " << config.flamethrowers << "\n";

        std::cout << "Pits: " << config.pits << "\n";

        std::cout << "Mounds: " << config.mounds << "\n\n";

        Arena arena(config.rows, config.cols);

        arena.place_obstacles(config.flamethrowers, config.pits, config.mounds);

        arena.load_robots();

        arena.place_robots();

        arena.run_game(config.max_rounds, config.sleep_interval, config.game_state_live);
    }
    catch (const std::exception& error)
    {
        std::cerr << "Error: " << error.what() << "\n";

        return 1;
    }

    return 0;
}