# Агент за табла

Курсов проект по „Интелигентни системи“, ФМИ, 2026/27.

Агентът играе табла с търсене *expectiminimax*. Въпросът е коя оценка на позицията го прави най-силен: с ръчно избрани тегла, с тегла от генетичен алгоритъм или научена от партии срещу себе си.

**Състояние:** готови са правилата и воденето на партия (`Game`) с тестове. В браузъра може да се играе за двама или срещу компютъра, който засега избира случайни ходове. Агентът още не е готов.

## Компилиране и тестове
Нужни са CMake 3.20+ и `g++` с C++17. На Windows с MinGW:

```
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
ctest --test-dir build --output-on-failure
```

## Игра в браузъра
Правилата са само в C++. [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) ги компилира до WebAssembly, който браузърът изпълнява:

```
em++ -std=c++17 -O3 -lembind -sSINGLE_FILE -sMODULARIZE -sEXPORT_NAME=createEngine -sENVIRONMENT=web core/Position.cpp core/Game.cpp ai/RandomPlayer.cpp web/WebGame.cpp web/bindings.cpp -o web/engine.js
```

После се отваря `web/index.html`. Сървър не е нужен.
