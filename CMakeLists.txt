cmake_minimum_required(VERSION 3.20)
project(BackgammonAgent CXX)

# optimized build unless asked otherwise: thousands of games have to be played
if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON) # optimizes all the files together, the games are 13% faster

add_library(core core/Position.cpp core/Game.cpp)
find_package(Threads REQUIRED) # winRate plays its games on several threads
add_library(ai
	ai/evaluation/PositionFeatures.cpp ai/evaluation/WeightedEvaluator.cpp ai/evaluation/BetaEvaluator.cpp
	ai/players/ExpectiminimaxPlayer.cpp ai/players/OutsidePlayer.cpp ai/players/RandomPlayer.cpp
	ai/games/playGame.cpp ai/games/winRate.cpp)
target_link_libraries(ai core Threads::Threads)

add_library(genetic ai/genetic/geneticAlgorithm.cpp ai/genetic/betaGeneticAlgorithm.cpp ai/genetic/geneticSteps.cpp)
target_link_libraries(genetic ai)

add_executable(train_ga apps/train_ga.cpp)
target_link_libraries(train_ga genetic)
add_executable(tournament apps/tournament.cpp)
target_link_libraries(tournament ai)
add_executable(play_outside apps/play_outside.cpp)
target_link_libraries(play_outside ai)

enable_testing()
add_executable(PositionTests tests/PositionTests.cpp)
target_link_libraries(PositionTests core)
add_test(NAME PositionTests COMMAND PositionTests)

add_executable(GameTests tests/GameTests.cpp)
target_link_libraries(GameTests core)
add_test(NAME GameTests COMMAND GameTests)

add_executable(RandomPlayerTests tests/RandomPlayerTests.cpp)
target_link_libraries(RandomPlayerTests ai)
add_test(NAME RandomPlayerTests COMMAND RandomPlayerTests)

add_executable(PositionFeaturesTests tests/PositionFeaturesTests.cpp)
target_link_libraries(PositionFeaturesTests ai)
add_test(NAME PositionFeaturesTests COMMAND PositionFeaturesTests)

add_executable(WeightedEvaluatorTests tests/WeightedEvaluatorTests.cpp)
target_link_libraries(WeightedEvaluatorTests ai)
add_test(NAME WeightedEvaluatorTests COMMAND WeightedEvaluatorTests)

add_executable(BetaEvaluatorTests tests/BetaEvaluatorTests.cpp)
target_link_libraries(BetaEvaluatorTests ai)
add_test(NAME BetaEvaluatorTests COMMAND BetaEvaluatorTests)

add_executable(ExpectiminimaxPlayerTests tests/ExpectiminimaxPlayerTests.cpp)
target_link_libraries(ExpectiminimaxPlayerTests ai)
add_test(NAME ExpectiminimaxPlayerTests COMMAND ExpectiminimaxPlayerTests)

# The page itself is built with Emscripten (see README.md), here only its C++ part is tested.
add_executable(WebGameTests tests/WebGameTests.cpp web/WebGame.cpp)
target_link_libraries(WebGameTests ai)
add_test(NAME WebGameTests COMMAND WebGameTests)
