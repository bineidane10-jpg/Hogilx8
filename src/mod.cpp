// Real vine climbing on any wall, by changing the wall type the game reads.
// D-pad Up: on/off. D-pad Down (while on): try the next wall type.
#include "mods/service.hpp"
#include "mods/svc/hook.hpp"
#include "d/actor/d_a_alink.h"
#include "d/d_bg_s.h"
#include "m_Do/m_Do_controller_pad.h"

DEFINE_MOD();
IMPORT_SERVICE(HookService, svc_hook);

DEFINE_HOOK(&daAlink_c::execute, LinkExecute);
// Hooked by name: the normal hook cannot compile with this function's const argument
DEFINE_HOOK_SYMBOL("dBgS::GetWallCode", int(dBgS*, cBgS_PolyInfo*), WallCode);

static bool sEnabled = false;
static int sType = 0;  // number of D-pad Down presses; 0 = walls unchanged

static void afterLink(ModContext*, void*, void*, void*) {
    if (mDoCPd_c::getTrigUp(PAD_1)) {
        sEnabled = !sEnabled;
    }
    if (sEnabled && mDoCPd_c::getTrigDown(PAD_1)) {
        sType = (sType + 1) % 16;
    }
}

static void afterWallCode(ModContext*, void*, void* retval, void*) {
    if (sEnabled && sType != 0 && retval != nullptr) {
        *static_cast<int*>(retval) = sType;
    }
}

extern "C" {

MOD_EXPORT ModResult mod_initialize(ModError* error) {
    sEnabled = false;
    sType = 0;
    mods::hook::add_post<LinkExecute>(afterLink);
    mods::hook::add_post<WallCode>(afterWallCode);
    return MOD_OK;
}

MOD_EXPORT ModResult mod_update(ModError* error) {
    return MOD_OK;
}

MOD_EXPORT ModResult mod_shutdown(ModError* error) {
    return MOD_OK;
}

}
