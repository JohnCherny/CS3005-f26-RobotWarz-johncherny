#include "Arena.h"
#include <iostream>

int main()
{
    std::cout << "Welcome to RobotWarz!\n\n";

    Arena arena(20, 20);

    arena.print_board();

    return 0;
}