// Climb any wall. D-pad Up turns it on/off. Push the stick into a wall, B lets go.
#include "mods/service.hpp"
#include "mods/svc/hook.hpp"
#include "d/actor/d_a_alink.h"
#include "m_Do/m_Do_controller_pad.h"
#include <cmath>

DEFINE_MOD();
IMPORT_SERVICE(HookService, svc_hook);

DEFINE_HOOK(&daAlink_c::execute, LinkExecute);

static bool sEnabled = false;
static bool sClimbing = false;
static float sHeight = 0.0f;
static int sNoWall = 0;  // frames since the wall was last touched
static int sStep = 0;    // frames spent moving, used to alternate hands
static int sAnim = -1;   // vine animation playing now
static int sProc = -1;   // game state it was started in
static short sAngle = 0; // direction of the wall, locked when climbing starts

// Start a vine animation once; again only if the game replaced it by changing state
static void playVine(daAlink_c* link, daAlink_c::daAlink_ANM anim) {
    if (sAnim != anim || sProc != link->mProcID) {
        link->setSingleAnimeBase(anim);
        sAnim = anim;
        sProc = link->mProcID;
    }
}

static void afterLink(ModContext*, void* args, void*, void*) {
    daAlink_c* link = mods::arg<daAlink_c*>(args, 0);

    if (mDoCPd_c::getTrigUp(PAD_1)) {
        sEnabled = !sEnabled;
        sClimbing = false;
    }
    if (!sEnabled) {
        return;
    }

    float stick = mDoCPd_c::getStickY(PAD_1);
    bool wall = link->mLinkAcch.ChkWallHit();

    if (!sClimbing) {
        if (wall && stick > 0.3f) {
            sClimbing = true;
            sHeight = link->current.pos.y;
            sNoWall = 0;
            sStep = 0;
            sAnim = -1;
            sAngle = link->shape_angle.y;
        }
        return;
    }

    // Let go with B, or by climbing down to the floor
    if (mDoCPd_c::getTrigB(PAD_1) || (stick < -0.3f && link->mLinkAcch.ChkGroundHit())) {
        sClimbing = false;
        return;
    }

    sNoWall = wall ? 0 : sNoWall + 1;
    if (sNoWall > 5) {
        // Ran out of wall: hop up and forward onto the top
        if (stick > 0.3f) {
            link->current.pos.y = sHeight + 40.0f;
            link->mNormalSpeed = 20.0f;
        }
        sClimbing = false;
        return;
    }

    float side = mDoCPd_c::getStickX(PAD_1);
    bool vertical = stick > 0.3f || stick < -0.3f;
    bool sideways = side > 0.3f || side < -0.3f;

    if (vertical) {
        sHeight += stick * 4.0f;
    }
    if (sideways) {
        float facing = sAngle * 3.14159265f / 32768.0f;
        link->current.pos.x -= std::cos(facing) * side * 4.0f;
        link->current.pos.z += std::sin(facing) * side * 4.0f;
    }

    if (vertical || sideways) {
        if (++sStep % 15 == 0) {
            sAnim = -1;  // restart the hand movement
        }
        bool rightHand = sideways ? side > 0.0f : (sStep / 15) % 2 != 0;
        playVine(link, rightHand ? daAlink_c::ANM_CLIMB_RIGHT : daAlink_c::ANM_CLIMB_LEFT);
    } else {
        playVine(link, daAlink_c::ANM_CLIMB_HANG);
    }

    // Keep him facing the wall instead of turning with the stick
    link->shape_angle.y = sAngle;
    link->current.angle.y = sAngle;
    link->current.pos.y = sHeight;
    link->speed.y = 0.0f;
    link->mNormalSpeed = 5.0f;  // keeps him pressed against the wall
}

extern "C" {

MOD_EXPORT ModResult mod_initialize(ModError* error) {
    sEnabled = false;
    sClimbing = false;
    mods::hook::add_post<LinkExecute>(afterLink);
    return MOD_OK;
}

MOD_EXPORT ModResult mod_update(ModError* error) {
    return MOD_OK;
}

MOD_EXPORT ModResult mod_shutdown(ModError* error) {
    return MOD_OK;
}

}
