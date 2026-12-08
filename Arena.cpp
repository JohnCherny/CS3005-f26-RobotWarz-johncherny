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
#include <cmath>
#include <thread>
#include <chrono>
#include <fstream>
#include <sstream>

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
void Arena::print_board(std::ostream& out) const
{
    out << "    ";

    // Print column numbers
    for (int col = 0; col < cols; col++)
    {
        out << std::setw(3) << col;
    }

    out << "\n";

    // Print each row
    for (int row = 0; row < rows; row++)
    {
        out << std::setw(3) << row << " ";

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

                out << std::setw(3) << cell;
            }
            else
            {
                out << std::setw(3) << board[row][col];
            }
        }

        out << "\n";
    }

    // Print robot statistics
    out << "\nRobot Statistics:\n";

    for (const auto& loaded : robots)
    {
        int row;
        int col;

        loaded.robot->get_current_location(row, col);

        out << loaded.name << " (" << loaded.symbol << "): " << " H: " << loaded.robot->get_health() << " W: " << loaded.robot->get_weapon() << " A: " << loaded.robot->get_armor() << " M: " << loaded.robot->get_move_speed() << " at: (" << row << "," << col << ")\n";
    }

    out << "\n";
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

        // Enforce the assignment's maximum grenade count
        if (robot->get_weapon() == grenade)
        {
            while (robot->get_grenades() > 10)
            {
                robot->decrement_grenades();
            }
        }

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

// Function to count the number of living robots in the arena.
int Arena::count_living_robots() const
{
    int alive = 0;

    for (const auto& loaded : robots)
    {
        if (loaded.robot->get_health() > 0)
        {
            alive++;
        }
    }

    return alive;
}

// Function to run the complete RobotWarz game.
void Arena::run_game(int max_rounds, double sleep_interval, bool game_state_live)
{
    // Create the game log file
    std::ofstream game_log("RobotWarz.log");

    if (!game_log)
    {
        throw std::runtime_error("Unable to create game log.");
    }

    // Write messages to the log and optionally display them in the terminal
    auto publish = [&](const std::string& message)
    {
        game_log << message;
        game_log.flush();

        if (!game_log)
        {
            throw std::runtime_error("Unable to write game log.");
        }

        if (game_state_live)
        {
            std::cout << message << std::flush;
        }
    };

    std::cout << "\nStarting RobotWarz Game...\n";

    int completed_rounds = 0;

    // Continue until the maximum number of rounds is reached
    for (int round = 0; round < max_rounds; round++)
    {
        // End the game if fewer than two robots remain alive
        if (count_living_robots() <= 1)
        {
            break;
        }

        completed_rounds = round + 1;

        // Display and log the arena at the beginning of each round
        std::ostringstream round_output;

        round_output << "\n=========== Starting Round " << completed_rounds << " ===========\n\n";

        print_board(round_output);

        publish(round_output.str());

        // Give each living robot one turn
        for (const auto& loaded : robots)
        {
            // Stop immediately if a winner has been determined
            if (count_living_robots() <= 1)
            {
                break;
            }

            std::ostringstream turn_output;

            // Skip dead robots
            if (loaded.robot->get_health() <= 0)
            {
                turn_output << loaded.name << " (" << loaded.symbol << ") is out.\n\n";
                publish(turn_output.str());
                continue;
            }

            int row;
            int col;

            loaded.robot->get_current_location(row, col);

            turn_output << loaded.name << " (" << loaded.symbol << ") at (" << row << "," << col << ") Health: " << loaded.robot->get_health() << " Armor: " << loaded.robot->get_armor() << "\n";

            // Ask the robot which direction to scan
            int radar_direction = 0;

            loaded.robot->get_radar_direction(radar_direction);

            turn_output << "Radar direction: " << radar_direction << "\n";

            // Perform the requested radar scan
            std::vector<RadarObj> results = scan_radar(loaded.robot, radar_direction);

            if (results.empty())
            {
                turn_output << "Radar found nothing.\n";
            }
            else
            {
                for (const auto& object : results)
                {
                    turn_output << "Radar found '" << cell_at(object.m_row, object.m_col) << "' at (" << object.m_row << "," << object.m_col << ")\n";
                }
            }

            // Send radar results back to the robot
            loaded.robot->process_radar_results(results);

            // Ask the robot if it wants to shoot
            int shot_row = 0;
            int shot_col = 0;

            if (loaded.robot->get_shot_location(shot_row, shot_col))
            {
                handle_shot(loaded, shot_row, shot_col, turn_output);
            }
            else
            {
                // If the robot did not shoot, ask where it wants to move
                int move_direction = 0;
                int move_distance = 0;

                loaded.robot->get_move_direction(move_direction, move_distance);

                handle_movement(loaded, move_direction, move_distance, turn_output);
            }

            turn_output << "\n";

            // Save the results of the robot's turn
            publish(turn_output.str());

            // Apply the configured delay when watching live
            if (game_state_live && sleep_interval > 0 && count_living_robots() > 1)
            {
                std::this_thread::sleep_for(std::chrono::duration<double>(sleep_interval));
            }
        }
    }

    // Display the final state of the arena
    std::ostringstream final_output;

    final_output << "\n=========== GAME OVER ===========\n\n";
    final_output << "Rounds played: " << completed_rounds << "\n";
    final_output << "Living robots: " << count_living_robots() << "\n\n";

    print_board(final_output);

    // Determine the final outcome
    if (count_living_robots() == 1)
    {
        for (const auto& loaded : robots)
        {
            if (loaded.robot->get_health() > 0)
            {
                final_output << "WINNER: " << loaded.name << " (" << loaded.symbol << ")\n";
            }
        }
    }
    else if (count_living_robots() == 0)
    {
        final_output << "DRAW: All robots have been destroyed.\n";
    }
    else
    {
        final_output << "DRAW: Maximum number of rounds reached.\n";
    }

    // Save and display the final results regardless of live mode
    publish(final_output.str());

    if (!game_state_live)
    {
        std::cout << final_output.str();
    }

    std::cout << "\nGame results saved to RobotWarz.log\n";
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

    // Remove an underlying flamethrower if a robot dies on it
    if (robot->get_health() <= 0)
    {
        int row;
        int col;

        robot->get_current_location(row, col);

        if (in_bounds(row, col) && board[row][col] == 'F')
        {
            board[row][col] = '.';
        }
    }

    return damage;
}

// Function to handle robot movement, arena boundaries, obstacles, and collisions.
void Arena::handle_movement(const LoadedRobot& loaded, int direction, int distance, std::ostream& out)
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
        out << loaded.name << " cannot move because it is trapped in a pit.\n";
        return;
    }

    // Validate the requested direction and distance
    if (direction < 1 || direction > 8 || distance <= 0)
    {
        out << loaded.name << " chooses not to move.\n";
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

    out << loaded.name << " attempts to move " << distance << " cells in direction " << direction << ".\n";

    // Move one cell at a time
    for (int step = 0; step < distance; step++)
    {
        int next_row = row + delta_row;
        int next_col = col + delta_col;

        // Check if the robot is attempting to leave the arena
        if (!in_bounds(next_row, next_col))
        {
            out << loaded.name << " reached the arena boundary.\n";
            break;
        }

        // Determine what occupies the next cell
        char object = cell_at(next_row, next_col);

        // Stop before entering a mound
        if (object == 'M')
        {
            out << loaded.name << " encountered a mound at (" << next_row << "," << next_col << ").\n";
            break;
        }

        // Stop before entering a cell occupied by another robot
        if (object == 'R' || object == 'X')
        {
            out << loaded.name << " encountered another robot at (" << next_row << "," << next_col << ").\n";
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

            out << loaded.name << " fell into a pit at (" << row << "," << col << ") and can no longer move.\n";

            break;
        }

        // Check if the robot entered a flamethrower
        if (object == 'F')
        {
            int damage = apply_damage(robot, 30, 50);

            out << loaded.name << " encountered a flamethrower and took " << damage << " damage. Health: " << robot->get_health() << "\n";

            // Stop moving if the robot dies
            if (robot->get_health() <= 0)
            {
                out << loaded.name << " was destroyed by a flamethrower.\n";

                break;
            }
        }
    }

    out << loaded.name << " ends movement at (" << row << "," << col << ").\n";
}

// Function to determine the robot's weapon and handle the requested shot.
void Arena::handle_shot(const LoadedRobot& loaded, int target_row, int target_col, std::ostream& out)
{
    // Dead robots cannot shoot
    if (loaded.robot->get_health() <= 0)
    {
        return;
    }

    // Reject shots outside the arena
    if (!in_bounds(target_row, target_col))
    {
        out << loaded.name << " requested an invalid shot location.\n";
        return;
    }

    // Reject grenade shots when no ammunition remains
    if (loaded.robot->get_weapon() == grenade && loaded.robot->get_grenades() <= 0)
    {
        out << loaded.name << " has no grenades remaining.\n";
        return;
    }

    out << loaded.name << " fires " << loaded.robot->get_weapon() << " at (" << target_row << "," << target_col << ").\n";

    switch (loaded.robot->get_weapon())
    {
        case railgun:
            fire_railgun(loaded, target_row, target_col, out);
            break;

        case flamethrower:
            fire_flamethrower(loaded, target_row, target_col, out);
            break;

        case hammer:
            fire_hammer(loaded, target_row, target_col, out);
            break;

        case grenade:
            fire_grenade(loaded, target_row, target_col, out);
            break;

        default:
            out << "Unknown weapon type.\n";
            break;
    }
}

// Function to calculate the path of a shot from the robot to the arena boundary.
std::vector<std::pair<int, int>> Arena::shot_path(int start_row, int start_col, int target_row, int target_col) const
{
    std::vector<std::pair<int, int>> path;

    // Check that both locations are within the arena
    if (!in_bounds(start_row, start_col) || !in_bounds(target_row, target_col))
    {
        return path;
    }

    // Calculate the difference between the starting location and target
    int delta_row = target_row - start_row;
    int delta_col = target_col - start_col;

    // Determine the number of steps required to reach the target
    int steps = std::max(std::abs(delta_row), std::abs(delta_col));

    // Prevent the robot from shooting directly at itself
    if (steps == 0)
    {
        return path;
    }

    // Calculate how much the row and column change with each step
    double row_increment = static_cast<double>(delta_row) / steps;
    double col_increment = static_cast<double>(delta_col) / steps;

    // Continue the shot until it reaches the arena boundary
    for (int i = 1; i <= std::max(rows, cols); i++)
    {
        int row = start_row + static_cast<int>(std::round(row_increment * i));
        int col = start_col + static_cast<int>(std::round(col_increment * i));

        if (!in_bounds(row, col))
        {
            break;
        }

        path.push_back({row, col});
    }

    return path;
}

// Function to fire a railgun and damage every living robot in its path.
void Arena::fire_railgun(const LoadedRobot& loaded, int target_row, int target_col, std::ostream& out)
{
    int row;
    int col;

    loaded.robot->get_current_location(row, col);

    // Calculate all cells affected by the railgun
    std::vector<std::pair<int, int>> path = shot_path(row, col, target_row, target_col);

    bool hit = false;

    // Check every cell in the railgun path
    for (const auto& [shot_row, shot_col] : path)
    {
        const LoadedRobot* target = robot_at(shot_row, shot_col);

        // Check whether a living enemy occupies the cell
        if (target != nullptr && target->robot != loaded.robot && target->robot->get_health() > 0)
        {
            int damage = apply_damage(target->robot, 10, 20);

            out << loaded.name << " hits " << target->name << " at (" << shot_row << "," << shot_col << ").\n";

            out << target->name << " takes " << damage << " damage. Health: " << target->robot->get_health() << " Armor: " << target->robot->get_armor() << "\n";

            hit = true;

            if (target->robot->get_health() <= 0)
            {
                out << target->name << " has been destroyed!\n";
            }
        }
    }

    if (!hit)
    {
        out << loaded.name << " fires the railgun but hits nothing.\n";
    }
}

// Function to fire a flamethrower three cells wide and four cells long.
void Arena::fire_flamethrower(const LoadedRobot& loaded, int target_row, int target_col, std::ostream& out)
{
    int row;
    int col;

    loaded.robot->get_current_location(row, col);

    // Calculate the difference between the robot and target locations
    int delta_row = target_row - row;
    int delta_col = target_col - col;

    // Determine the number of steps required to reach the target
    int steps = std::max(std::abs(delta_row), std::abs(delta_col));

    // Prevent the robot from shooting directly at itself
    if (steps == 0)
    {
        return;
    }

    // Calculate the directional increments
    double row_increment = static_cast<double>(delta_row) / steps;
    double col_increment = static_cast<double>(delta_col) / steps;

    bool hit = false;

    // Limit the flamethrower to four cells from the robot
    for (int distance = 1; distance <= 4; distance++)
    {
        int flame_row = row + static_cast<int>(std::round(row_increment * distance));
        int flame_col = col + static_cast<int>(std::round(col_increment * distance));

        // Make the flame three cells wide
        for (int width = -1; width <= 1; width++)
        {
            int affected_row = flame_row;
            int affected_col = flame_col;

            // Determine which direction to expand the flame
            if (std::abs(delta_col) >= std::abs(delta_row))
            {
                affected_row += width;
            }
            else
            {
                affected_col += width;
            }

            // Ignore cells outside the arena
            if (!in_bounds(affected_row, affected_col))
            {
                continue;
            }

            // Check whether a robot occupies the affected cell
            const LoadedRobot* target = robot_at(affected_row, affected_col);

            // Apply damage to living robots within the flame
            if (target != nullptr && target->robot != loaded.robot && target->robot->get_health() > 0)
            {
                int damage = apply_damage(target->robot, 30, 50);

                out << loaded.name << " hits " << target->name << " at (" << affected_row << "," << affected_col << ").\n";

                out << target->name << " takes " << damage << " damage. Health: " << target->robot->get_health() << " Armor: " << target->robot->get_armor() << "\n";

                hit = true;

                if (target->robot->get_health() <= 0)
                {
                    out << target->name << " has been destroyed!\n";
                }
            }
        }
    }

    if (!hit)
    {
        out << loaded.name << " fires the flamethrower but hits nothing.\n";
    }
}

// Function to attack the first neighboring cell in the requested direction.
void Arena::fire_hammer(const LoadedRobot& loaded, int target_row, int target_col, std::ostream& out)
{
    int row;
    int col;

    loaded.robot->get_current_location(row, col);

    // Calculate the direction of the attack
    std::vector<std::pair<int, int>> path = shot_path(row, col, target_row, target_col);

    if (path.empty())
    {
        out << loaded.name << " requested an invalid hammer attack.\n";
        return;
    }

    // Only attack the first cell in the path
    auto [hit_row, hit_col] = path.front();

    const LoadedRobot* target = robot_at(hit_row, hit_col);

    // Check whether a living robot occupies the neighboring cell
    if (target != nullptr && target->robot->get_health() > 0)
    {
        int damage = apply_damage(target->robot, 50, 60);

        out << loaded.name << " hits " << target->name << " with the hammer.\n";

        out << target->name << " takes " << damage << " damage. Health: " << target->robot->get_health() << " Armor: " << target->robot->get_armor() << "\n";

        if (target->robot->get_health() <= 0)
        {
            out << target->name << " has been destroyed!\n";
        }
    }
    else
    {
        out << loaded.name << " swings the hammer but hits nothing.\n";
    }
}

// Function to launch a grenade and damage robots within a 3x3 area.
void Arena::fire_grenade(const LoadedRobot& loaded, int target_row, int target_col, std::ostream& out)
{
    // Check whether the robot has any grenades remaining
    if (loaded.robot->get_grenades() <= 0)
    {
        out << loaded.name << " has no grenades remaining.\n";
        return;
    }

    // Consume one grenade
    loaded.robot->decrement_grenades();

    out << loaded.name << " has " << loaded.robot->get_grenades() << " grenades remaining.\n";

    bool hit = false;

    // Check the target cell and its eight surrounding cells
    for (int row = target_row - 1; row <= target_row + 1; row++)
    {
        for (int col = target_col - 1; col <= target_col + 1; col++)
        {
            // Ignore cells outside the arena
            if (!in_bounds(row, col))
            {
                continue;
            }

            const LoadedRobot* target = robot_at(row, col);

            // Apply damage to any living robot within the explosion
            if (target != nullptr && target->robot->get_health() > 0)
            {
                int damage = apply_damage(target->robot, 10, 40);

                out << loaded.name << " hits " << target->name << " with a grenade at (" << row << "," << col << ").\n";

                out << target->name << " takes " << damage << " damage. Health: " << target->robot->get_health() << " Armor: " << target->robot->get_armor() << "\n";

                hit = true;

                if (target->robot->get_health() <= 0)
                {
                    out << target->name << " has been destroyed!\n";
                }
            }
        }
    }

    if (!hit)
    {
        out << loaded.name << " launches a grenade but hits nothing.\n";
    }
}
