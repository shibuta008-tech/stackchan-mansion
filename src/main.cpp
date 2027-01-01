#include <M5Unified.h>

#include "game.h"
#include "hal.h"

static M5Canvas canvas;

void setup() {
    hal::begin();
    canvas.setColorDepth(16);
    canvas.setPsram(true);
    if (!canvas.createSprite(320, 240)) {
        M5.Display.println("PSRAM error");
        while (true) delay(1000);
    }
    game::begin(&canvas);
    game::playOpening();
}

void loop() {
    hal::update();
    game::tick();
    delay(5);
}
