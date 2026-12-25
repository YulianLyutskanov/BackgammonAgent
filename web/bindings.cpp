#include "WebGame.h"
#include <emscripten/bind.h>
using namespace emscripten;

// The functions that JavaScript can call. Only this file knows about the browser.
EMSCRIPTEN_BINDINGS(backgammon) {
	class_<WebGame>("WebGame")
		.constructor<int, unsigned>()
		.function("roll", &WebGame::roll)
		.function("move", &WebGame::move)
		.function("undo", &WebGame::undo)
		.function("endTurn", &WebGame::endTurn)
		.function("chooseComputerTurn", &WebGame::chooseComputerTurn)
		.function("copyBeforeLastTurn", &WebGame::copyBeforeLastTurn)
		.function("getState", &WebGame::getState)
		.function("getHistory", &WebGame::getHistory);
}
