// -----------------------------------------------------------------------------------------------------------------------------
// Sound
#pragma once

#include "../../Common.h"

#ifdef STATUS_BUZZER

class Sound {
  public:
    void init();  // get sound pins ready
    void alert(); // sound/buzzer
    void click(); // sound/click
    void beep();  // sound/beep

    bool enabled = false;
  private:
    bool ready = false;
};

#endif
