This is the starter repo for the RobotWarz assignment.

Included are:

* RobotBase.h and RobotBase.cpp - these files will be the basis for your robot and will determine what the arena does with them. Do not change them. If you find a bug, discuss it with the instructor. 
* some .drawio  example diagrams that you can use to guide your design work. 
* some sample Robots - Ratboy and Flame_e_o that you can use to see how robots work
* a test robot program that will load your robot and ensure that it responds correctly when the arena calls its functions.
* a Makefile that makes the test_robot executable linking Robot Base. You can extend this Makefile to make your arena as well. 
* the specification for the RobotWarz assignment.
* the class definition for the RadarObj that will be used by the Arena and the Robot to scan the arena for obstacles and other robots.

Instructions:

1. Do not make changes in these files: 
    * RobotBase.h
    * RobotBase.cpp
    * RadarObj.h

2. Add whatever other classes and files you need to complete the arena. Do not add dependencies to any additional robots you make - they must be stock and portable to other arenas.
3. Your executable must be RobotWarz (but you can name all the rest of the files whatever you want.)
4. This is your personal assignment repo - you can push as often as you like.
5. Report any bugs in the starter code to me by creating a github issue and assigning it to me.

Hints:

- Build a skeleton structure first. Break the problem into manageable chunks.
- This assignment will take you a long time and you will need to iterate on it. If you wait till the last minute you will not be able to finish.
- Look at the sequence diagram to help you understand Robot/Arena interaction.
- Use AI, but don't just feed it the spec. Instead build a structure and ask the AI to help you flesh it out. Get the AI to do the drudgery while you do the thinking.
  
---

# RobotWarz Implementation

## Overview

RobotWarz is a turn-based robot combat simulator written in C++20.
The arena dynamically compiles and loads robots as shared libraries
and manages radar, movement, obstacles, combat, and game termination.

## Compilation

Build the project:

```bash
make
```

Remove generated build files:

```bash
make clean
```

Rebuild the entire project:

```bash
make clean && make
```

## Running the Game

```bash
./RobotWarz config.txt
```

## Configuration

The game accepts a configuration filename as a command-line argument.

Example configuration:

```text
Arena_Size:25 25
Max_Rounds:10000
Sleep_interval:0.5
Game_State_Live:true
Flamethrowers:5
Pits:5
Mounds:5
```

- Arena_Size: Number of rows and columns.
- Max_Rounds: Maximum number of game rounds.
- Sleep_interval: Delay between robot turns in seconds.
- Game_State_Live: Enable or disable live game output.
- Flamethrowers: Number of flamethrower obstacles.
- Pits: Number of pit obstacles.
- Mounds: Number of mound obstacles.

## Project Files

| File | Purpose |
|---|---|
| RobotWarz.cpp | Main program and game initialization |
| Arena.h | Arena class declarations |
| Arena.cpp | Game logic, radar, movement, combat, and logging |
| GameConfig.h | Configuration structure |
| GameConfig.cpp | Configuration file parsing and validation |
| RobotBase.h | Instructor-provided robot base class |
| RobotBase.cpp | Instructor-provided robot implementation |
| RadarObj.h | Radar object definitions |
| Makefile | Project compilation and cleanup |
| config.txt | Default game configuration |
| robots/ | Robot source files loaded at runtime |

## Arena Symbols

| Symbol | Description |
|---|---|
| . | Empty cell |
| R | Living robot |
| X | Destroyed robot |
| M | Mound |
| P | Pit |
| F | Flamethrower obstacle |

## Weapons

| Weapon | Base Damage | Range |
|---|---|---|
| Railgun | 10-20 | Extends to the arena boundary |
| Hammer | 50-60 | One neighboring cell |
| Flamethrower | 30-50 | Three cells wide and four cells long |
| Grenade launcher | 10-40 | 3x3 explosion, limited to 10 shots |

Damage is reduced by 10 percent for each armor point.
Armor is reduced by one point after each successful hit.

## Adding Robots

Place compatible robot source files in the robots/ directory.
Robot filenames must follow the Robot_Name.cpp naming convention.

Each robot must inherit from RobotBase and expose the create_robot()
factory function.

The arena automatically compiles and loads these robots when the
game starts.

## Game Logging

Game events are recorded in RobotWarz.log.

Live mode displays game events in the terminal and applies the
configured sleep interval.

Non-live mode records game events without displaying each turn
or applying the sleep interval.

The log is replaced each time a new game begins.

## Testing Completed

- Configuration file parsing
- Random obstacle and robot placement
- Dynamic robot compilation and loading
- Radar scanning
- Movement and collision handling
- Pit entrapment
- Flamethrower obstacle damage
- All four weapon types
- Multiple-target attacks
- Armor reduction
- Grenade ammunition limits
- Robot destruction
- Winner and draw detection
- Maximum round enforcement
- Live and non-live game modes
- Configurable sleep intervals
- Clean and incremental Makefile builds