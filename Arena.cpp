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

// Declaration of the weapon output operator defined in RobotBase.cpp
std::ostream& operator<<(std::ostream& os, const WeaponType& weapon);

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

// Function to check whether coordinates are within the arena boundaries.
bool Arena::in_bounds(int row, int col) const
{
    return row >= 0 && row < rows && col >= 0 && col < cols;
}

// Function to return the contents of a specified cell in the arena.
char Arena::cell_at(int row, int col) const
{
    if (!in_bounds(row, col))
    {
        return '.';
    }

    const LoadedRobot* loaded = robot_at(row, col);

    if (loaded != nullptr)
    {
        if (loaded->robot->get_health() > 0)
        {
            return 'R';
        }

        return 'X';
    }

    return board[row][col];
}

// Function to scan the arena in the direction requested by a robot.
std::vector<RadarObj> Arena::scan_radar(RobotBase* robot, int direction) const
{
    std::vector<RadarObj> results;

    int current_row;
    int current_col;

    robot->get_current_location(current_row, current_col);

    // Reject invalid radar directions
    if (direction < 0 || direction > 8)
    {
        return results;
    }

    // Check a cell and add its contents to the radar results if occupied
    auto scan_cell = [&](int row, int col)
    {
        if (!in_bounds(row, col))
        {
            return;
        }

        if (row == current_row && col == current_col)
        {
            return;
        }

        char object = cell_at(row, col);

        if (object != '.')
        {
            results.emplace_back(object, row, col);
        }
    };

    // Direction 0 scans the eight surrounding cells
    if (direction == 0)
    {
        for (int row = -1; row <= 1; row++)
        {
            for (int col = -1; col <= 1; col++)
            {
                scan_cell(current_row + row, current_col + col);
            }
        }

        return results;
    }

    // Get directional increments from RobotBase
    int delta_row = directions[direction].first;
    int delta_col = directions[direction].second;

    // Maximum possible scanning distance
    int max_distance = std::max(rows, cols);

    // Scan toward the edge of the arena
    for (int distance = 1; distance <= max_distance; distance++)
    {
        int scan_row = current_row + delta_row * distance;
        int scan_col = current_col + delta_col * distance;

        // Scan the center of the radar path
        scan_cell(scan_row, scan_col);

        // Horizontal radar scan
        if (delta_row == 0)
        {
            scan_cell(scan_row - 1, scan_col);
            scan_cell(scan_row + 1, scan_col);
        }

        // Vertical radar scan
        else if (delta_col == 0)
        {
            scan_cell(scan_row, scan_col - 1);
            scan_cell(scan_row, scan_col + 1);
        }

        // Diagonal radar scan
        else
        {
            scan_cell(scan_row - delta_row, scan_col);
            scan_cell(scan_row, scan_col - delta_col);
        }
    }

    return results;
}

// Function to temporarily test radar communication and robot movement.
void Arena::test_radar()
{
    std::cout << "\nTesting Radar and Movement...\n\n";

    for (const auto& loaded : robots)
    {
        // Skip dead robots
        if (loaded.robot->get_health() <= 0)
        {
            continue;
        }

        int radar_direction = 0;

        // Ask the robot which direction it wants to scan
        loaded.robot->get_radar_direction(radar_direction);

        std::cout << loaded.name << " (" << loaded.symbol << ") requests radar direction: " << radar_direction << "\n";

        // Perform the radar scan
        std::vector<RadarObj> results = scan_radar(loaded.robot, radar_direction);

        if (results.empty())
        {
            std::cout << "Radar found nothing.\n";
        }
        else
        {
            for (const auto& object : results)
            {
                std::cout << "Radar found '" << cell_at(object.m_row, object.m_col) << "' at (" << object.m_row << "," << object.m_col << ")\n";
            }
        }

        // Send radar results back to the robot
        loaded.robot->process_radar_results(results);

        // Ask the robot if it wants to shoot
        int shot_row = 0;
        int shot_col = 0;

        if (loaded.robot->get_shot_location(shot_row, shot_col))
        {
            std::cout << loaded.name << " wants to shoot at (" << shot_row << "," << shot_col << ").\n";

            std::cout << "Shooting has not been implemented yet.\n";
        }
        else
        {
            // Ask the robot where it wants to move
            int move_direction = 0;
            int move_distance = 0;

            loaded.robot->get_move_direction(move_direction, move_distance);

            std::cout << "Requested movement direction: " << move_direction << "\n";

            std::cout << "Requested movement distance: " << move_distance << "\n";

            // Handle the requested movement
            handle_movement(loaded, move_direction, move_distance);
        }

        std::cout << "\n";
    }
}

// Function to calculate random damage, account for armor, and apply damage to a robot.
int Arena::apply_damage(RobotBase* robot, int min_damage, int max_damage)
{
    // Do not damage robots that are already dead
    if (robot->get_health() <= 0)
    {
        return 0;
    }

    // Generate random damage within the specified range
    static std::mt19937 generator(std::random_device{}());

    std::uniform_int_distribution<int> distribution(min_damage, max_damage);

    int raw_damage = distribution(generator);

    // Get the robot's current armor
    int armor = robot->get_armor();

    // Each armor point reduces incoming damage by 10 percent
    int damage = raw_damage * (100 - armor * 10) / 100;

    // Apply damage and reduce armor by one
    robot->take_damage(damage);

    robot->reduce_armor(1);

    return damage;
}

// Function to handle robot movement, arena boundaries, obstacles, and collisions.
void Arena::handle_movement(const LoadedRobot& loaded, int direction, int distance)
{
    RobotBase* robot = loaded.robot;

    // Dead robots cannot move
    if (robot->get_health() <= 0)
    {
        return;
    }

    // Check if the robot is trapped in a pit
    if (robot->get_move_speed() == 0)
    {
        std::cout << loaded.name << " cannot move because it is trapped in a pit.\n";
        return;
    }

    // Validate the requested direction and distance
    if (direction < 1 || direction > 8 || distance <= 0)
    {
        std::cout << loaded.name << " chooses not to move.\n";
        return;
    }

    // Prevent the robot from exceeding its maximum movement speed
    distance = std::min(distance, robot->get_move_speed());

    // Get the robot's current location
    int row;
    int col;

    robot->get_current_location(row, col);

    // Get the directional increments from RobotBase
    int delta_row = directions[direction].first;
    int delta_col = directions[direction].second;

    std::cout << loaded.name << " attempts to move " << distance << " cells in direction " << direction << ".\n";

    // Move one cell at a time
    for (int step = 0; step < distance; step++)
    {
        int next_row = row + delta_row;
        int next_col = col + delta_col;

        // Check if the robot is attempting to leave the arena
        if (!in_bounds(next_row, next_col))
        {
            std::cout << loaded.name << " reached the arena boundary.\n";
            break;
        }

        // Determine what occupies the next cell
        char object = cell_at(next_row, next_col);

        // Stop before entering a mound
        if (object == 'M')
        {
            std::cout << loaded.name << " encountered a mound at (" << next_row << "," << next_col << ").\n";
            break;
        }

        // Stop before entering a cell occupied by another robot
        if (object == 'R' || object == 'X')
        {
            std::cout << loaded.name << " encountered another robot at (" << next_row << "," << next_col << ").\n";
            break;
        }

        // Update the robot's position
        row = next_row;
        col = next_col;

        robot->move_to(row, col);

        // Check if the robot entered a pit
        if (object == 'P')
        {
            robot->disable_movement();

            std::cout << loaded.name << " fell into a pit at (" << row << "," << col << ") and can no longer move.\n";

            break;
        }

        // Check if the robot entered a flamethrower
        if (object == 'F')
        {
            int damage = apply_damage(robot, 30, 50);

            std::cout << loaded.name << " encountered a flamethrower and took " << damage << " damage. Health: " << robot->get_health() << "\n";

            // Stop moving if the robot dies
            if (robot->get_health() <= 0)
            {
                board[row][col] = '.';

                std::cout << loaded.name << " was destroyed by a flamethrower.\n";

                break;
            }
        }
    }

    std::cout << loaded.name << " ends movement at (" << row << "," << col << ").\n";
}
