#include "Arena.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <random>
#include <utility>
#include <stdexcept>
#include <filesystem>
#include <dlfcn.h>
#include <cstdlib>
#include <string>

// This ensures filenames containing spaces or shell-special characters are passed correctly to the terminal compilation command.
static std::string shell_quote(const std::string& value)
{
    std::string result = "'";

    for (char c : value)
    {
        if (c == '\'')
        {
            result += "'\\''";
        }
        else
        {
            result += c;
        }
    }

    return result + "'";
}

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

    // Print column numbers
    for (int col = 0; col < cols; col++)
    {
        std::cout << std::setw(3) << col;
    }

    std::cout << "\n";

    // Print each row
    for (int row = 0; row < rows; row++)
    {
        std::cout << std::setw(3) << row << " ";

        for (int col = 0; col < cols; col++)
        {
            const LoadedRobot* loaded = robot_at(row, col);

            // Check if a robot occupies the current cell
            if (loaded != nullptr)
            {
                std::string cell;

                if (loaded->robot->get_health() > 0)
                {
                    cell = "R";
                }
                else
                {
                    cell = "X";
                }

                cell += loaded->symbol;

                std::cout << std::setw(3) << cell;
            }
            else
            {
                std::cout << std::setw(3) << board[row][col];
            }
        }

        std::cout << "\n";
    }

    // Print robot statistics
    std::cout << "\nRobot Statistics:\n";

    for (const auto& loaded : robots)
    {
        int row;
        int col;

        loaded.robot->get_current_location(row, col);

        std::cout << loaded.name << " (" << loaded.symbol << "): " << " H: " << loaded.robot->get_health() << " W: " << loaded.robot->get_weapon() << " A: " << loaded.robot->get_armor() << " M: " << loaded.robot->get_move_speed() << " at: (" << row << "," << col << ")\n";
    }

    std::cout << "\n";
}

// Function to place obstacles in the arena. It creates a list of empty cells, shuffles them, and places the specified number of flamethrowers, pits, and mounds in random empty locations.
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

    long long total_obstacles = static_cast<long long>(flamethrowers) + pits + mounds;

    if (total_obstacles >= static_cast<long long>(empty_cells.size()))
    {
        throw std::runtime_error("Too many obstacles for the arena size.");
    }

    std::random_device rd;
    std::mt19937 generator(rd());

    std::shuffle(empty_cells.begin(), empty_cells.end(), generator);

    std::size_t index = 0;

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

// Function to compile robot source files into shared libraries, load them, and store the robot objects in a vector.
void Arena::load_robots()
{
    // Use the filesystem library to iterate through the "robots" directory
    namespace fs = std::filesystem;

    std::cout << "\nLoading Robots...\n";

    if (!fs::is_directory("robots"))
    {
        throw std::runtime_error("Robots directory not found.");
    }

    std::vector<fs::path> robot_files;

    for (const auto& entry : fs::directory_iterator("robots"))
    {
        std::string filename = entry.path().filename().string();

        if (entry.is_regular_file() && filename.starts_with("Robot_") && entry.path().extension() == ".cpp")
        {
            robot_files.push_back(entry.path());
        }
    }

    std::sort(robot_files.begin(), robot_files.end());

    robots.reserve(robots.size() + robot_files.size());

    for (const auto& source : robot_files)
    {
        std::string robot_name = source.stem().string().substr(6);

        std::string shared_lib = "./robots/lib" + robot_name + ".so";

        std::string compile_cmd = "g++ -shared -fPIC -o " + shell_quote(shared_lib) + " " + shell_quote(source.string()) + " RobotBase.o -I. -std=c++20";

        std::cout << "Compiling " << source.string() << " to " << shared_lib << "...\n";

        if (std::system(compile_cmd.c_str()) != 0)
        {
            std::cerr << "Failed to compile " << source.string() << "\n";

            continue;
        }

        void* handle = dlopen(shared_lib.c_str(), RTLD_NOW);

        if (!handle)
        {
            std::cerr << "Failed to load " << shared_lib << ": " << dlerror() << "\n";

            continue;
        }

        RobotFactory create_robot = reinterpret_cast<RobotFactory>(dlsym(handle, "create_robot"));

        if (!create_robot)
        {
            std::cerr << "Failed to find create_robot: " << dlerror() << "\n";

            dlclose(handle);

            continue;
        }

        RobotBase* robot = create_robot();

        if (!robot)
        {
            std::cerr << "Failed to create robot.\n";

            dlclose(handle);

            continue;
        }

        robot->set_boundaries(rows, cols);

        robots.push_back({robot, handle, robot_name, '?'});

        std::cout << "Loaded robot: " << robot_name << "\n";
    }

    if (robots.empty())
    {
        throw std::runtime_error("No robots were successfully loaded.");
    }

    std::cout << "\nTotal robots loaded: " << robots.size() << "\n\n";
}

// Function to randomly place robots in empty cells and assign each robot a unique symbol.
void Arena::place_robots()
{
    std::vector<std::pair<int, int>> empty_cells;

    // Find all empty cells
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

    // Make sure there is enough space for all robots
    if (robots.size() > empty_cells.size())
    {
        throw std::runtime_error("Not enough empty cells for all robots.");
    }

    // Randomize available locations
    std::random_device rd;
    std::mt19937 generator(rd());

    std::shuffle(empty_cells.begin(), empty_cells.end(), generator);

    // Available symbols used to identify individual robots
    const std::string symbols = "!@#$%&*ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";

    if (robots.size() > symbols.size())
    {
        throw std::runtime_error("Too many robots for available identifiers.");
    }

    std::cout << "Placing Robots...\n\n";

    // Assign each robot a unique symbol and starting location
    for (std::size_t i = 0; i < robots.size(); i++)
    {
        auto [row, col] = empty_cells[i];

        robots[i].symbol = symbols[i];

        robots[i].robot->move_to(row, col);

        std::cout << robots[i].name << " (" << robots[i].symbol << ")" << " placed at (" << row << ", " << col << ")\n";
    }

    std::cout << "\n";
}

// Function to check if a living or dead robot occupies a specified cell.
const Arena::LoadedRobot* Arena::robot_at(int row, int col) const
{
    for (const auto& loaded : robots)
    {
        int robot_row;
        int robot_col;

        loaded.robot->get_current_location(robot_row, robot_col);

        if (robot_row == row && robot_col == col)
        {
            return &loaded;
        }
    }

    return nullptr;
}

// Arena destructor to delete robot objects and unload their shared libraries.
Arena::~Arena()
{
    for (auto& loaded : robots)
    {
        delete loaded.robot;

        dlclose(loaded.handle);
    }
}