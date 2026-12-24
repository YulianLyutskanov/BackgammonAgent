cmake_minimum_required(VERSION 3.20)
project(BackgammonAgent CXX)

# optimized build unless asked otherwise: thousands of games have to be played
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra)

add_library(core core/Position.cpp core/Game.cpp)

enable_testing()
add_executable(PositionTests tests/PositionTests.cpp)
target_link_libraries(PositionTests core)
add_test(NAME PositionTests COMMAND PositionTests)

add_executable(GameTests tests/GameTests.cpp)
target_link_libraries(GameTests core)
add_test(NAME GameTests COMMAND GameTests)
