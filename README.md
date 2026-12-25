# Агент за табла

Курсов проект по „Интелигентни системи“, ФМИ, 2026/27.

Агентът играе табла с търсене *expectiminimax*. Въпросът е коя оценка на позицията го прави най-силен: с ръчно избрани тегла, с тегла от генетичен алгоритъм или научена от партии срещу себе си.

**Състояние:** готови са правилата, воденето на партия и агентът с ръчно избрани тегла, всички с тестове. В браузъра може да се играе за двама, срещу случаен играч или срещу агента (Alpha Yuli) с дълбочина на търсене 1 или 2. Генетичният алгоритъм намери тегла, които още не са сравнени с ръчните. Предстоят научената оценка и сравнението им.

## Компилиране и тестове
Нужни са CMake 3.20+ и `g++` с C++17. На Windows с MinGW:

```
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
ctest --test-dir build --output-on-failure
```

## Генетичен алгоритъм
Намира тегла за оценката. Аргументите са дълбочина на търсене, партии на индивид за едно поколение, seed и файл за резултата (папката му трябва да съществува):

```
build/train_ga 2 1000 1 results/genetic_depth2_pop50_seed1.csv
```

Във файла се записва по един ред на поколение. На дълбочина 2 отнема около 3 часа и половина, на дълбочина 1 няколко минути.

Намерените тегла са в `ai/genetic/geneticWeights.h`.

## Игра в браузъра
Правилата са само в C++. [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) ги компилира до WebAssembly, който браузърът изпълнява:

```
em++ -std=c++17 -O3 -lembind -sSINGLE_FILE -sMODULARIZE -sEXPORT_NAME=createEngine -sENVIRONMENT=web core/Position.cpp core/Game.cpp ai/PositionFeatures.cpp ai/WeightedEvaluator.cpp ai/ExpectiminimaxPlayer.cpp ai/RandomPlayer.cpp web/WebGame.cpp web/bindings.cpp -o web/engine.js
```

После се отваря `web/index.html`. Сървър не е нужен.
