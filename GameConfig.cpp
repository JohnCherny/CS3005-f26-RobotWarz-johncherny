#include "GameConfig.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <set>

GameConfig load_config(const std::string& filename)
{
    GameConfig config;

    // Open the configuration text file
    std::ifstream file(filename);

    if (!file.is_open())
    {
        throw std::runtime_error(
            "Unable to open configuration file: " + filename
        );
    }

    std::string line;
    std::set<std::string> seen;

    // Read the configuration file line by line
    while (std::getline(file, line))
    {
        if (line.find_first_not_of(" \t\r") == std::string::npos)
        {
            continue;
        }
    
        std::size_t separator = line.find(':');

        if (separator == std::string::npos)
        {
            throw std::runtime_error("Invalid config line: " + line);
        }
        // Extract the key and value from the line
        std::string key = line.substr(0, separator);

        std::istringstream value(line.substr(separator + 1));

        if (!seen.insert(key).second)
        {
            throw std::runtime_error("Duplicate setting: " + key);
        }
        
        // Parse the value based on the key
        if (key == "Arena_Size")
        {
            value >> config.rows >> config.cols;
        }
        else if (key == "Max_Rounds")
        {
            value >> config.max_rounds;
        }
        else if (key == "Sleep_interval")
        {
            value >> config.sleep_interval;
        }
        else if (key == "Game_State_Live")
        {
            value >> std::boolalpha >> config.game_state_live;
        }
        else if (key == "Flamethrowers")
        {
            value >> config.flamethrowers;
        }
        else if (key == "Pits")
        {
            value >> config.pits;
        }
        else if (key == "Mounds")
        {
            value >> config.mounds;
        }
        else
        {
            throw std::runtime_error("Unknown setting: " + key);
        }

        std::string extra;
        
        if (value.fail() || (value >> extra))
        {
            throw std::runtime_error("Invalid value for: " + key);
        }
    }

    if (seen.size() != 7)
    {
        throw std::runtime_error("Missing configuration settings.");
    }

    if (config.rows <= 0 || config.cols <= 0 ||
        config.max_rounds <= 0 || config.sleep_interval < 0 ||
        config.flamethrowers < 0 || config.pits < 0 ||
        config.mounds < 0)
    {
        throw std::runtime_error("Invalid configuration settings.");
    }

    return config;
}