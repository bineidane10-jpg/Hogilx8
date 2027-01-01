#include "mods/service.hpp"
#include "mods/svc/hook.hpp"

#include "d/actor/d_a_alink.h"
#include "m_Do/m_Do_controller_pad.h"

DEFINE_MOD();

static bool climbEnabled = false;
static bool previousPress = false;

extern "C" void mod_initialize() {
    climbEnabled = false;
    previousPress = false;
}

extern "C" void mod_update() {
    bool pressed = mDoCPd::getTrigUp(0);

    if (pressed && !previousPress) {
        climbEnabled = !climbEnabled;
    }

    previousPress = pressed;
}

extern "C" void mod_shutdown() {
    climbEnabled = false;
}
