# Compiler
CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -pedantic
LDLIBS = -ldl -pthread

# Default targets
all: RobotWarz test_robot

# Compile RobotBase as position-independent code
RobotBase.o: RobotBase.cpp RobotBase.h RadarObj.h
	$(CXX) $(CXXFLAGS) -fPIC -c RobotBase.cpp -o RobotBase.o

# Compile Arena
Arena.o: Arena.cpp Arena.h RobotBase.h RadarObj.h
	$(CXX) $(CXXFLAGS) -c Arena.cpp -o Arena.o

# Compile GameConfig
GameConfig.o: GameConfig.cpp GameConfig.h
	$(CXX) $(CXXFLAGS) -c GameConfig.cpp -o GameConfig.o

# Compile RobotWarz
RobotWarz.o: RobotWarz.cpp Arena.h GameConfig.h RobotBase.h RadarObj.h
	$(CXX) $(CXXFLAGS) -c RobotWarz.cpp -o RobotWarz.o

# Build the RobotWarz executable
RobotWarz: RobotWarz.o Arena.o GameConfig.o RobotBase.o
	$(CXX) $(CXXFLAGS) RobotWarz.o Arena.o GameConfig.o RobotBase.o $(LDLIBS) -o RobotWarz

# Build the instructor's robot testing executable
test_robot: test_robot.cpp RobotBase.o RobotBase.h RadarObj.h
	$(CXX) $(CXXFLAGS) test_robot.cpp RobotBase.o -ldl -o test_robot

# Remove generated files
clean:
	rm -f *.o *.so robots/*.so RobotWarz test_robot

.PHONY: all clean