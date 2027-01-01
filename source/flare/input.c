// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      input.c
//      Purpose :   Keys that aren't the Flare One's, the joystick, and the mouse.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Print Screen    The menu
//      Ctrl-Escape     Restart
//      Ctrl-F12        Turbo, on or off
//
//      The first gamepad is the joystick, or the keypad if the menu says so : 8 4 6 2, and 0 or 5 to fire. The mouse is the
//      light pen when its left button is held, and the Hitchhikers demo's controller.
//

#include "flare.h"
#include "flare_machine.h"
#include "usb_keycodes.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "z80_debugger.h"
#endif

#define LEFT_EDGE       ((DSP_WIDTH - FVID_WIDTH * 2) / 2)                          // Where the picture is on the display
#define WHEEL_LEFT      (66)                                                        // What the demo wants from its controller
#define WHEEL_RIGHT     (173)
#define WHEEL_TOP       (22)
#define WHEEL_BOTTOM    (83)

static volatile bool turboWanted = false,resetWanted = false;
static volatile uint8_t keypadBits = 0;
static int keypad = 0;

int INPGetKeypad(void) { return keypad; }
void INPSetKeypad(int on) { keypad = on;keypadBits = 0; }

/**
 * @brief      The joystick's bit for a key of the keypad, or 0.
 */
static uint8_t _KeypadBit(uint8_t code) {
    switch (code) {
        case KEY_KP8: return 1;
        case KEY_KP2: return 2;
        case KEY_KP4: return 4;
        case KEY_KP6: return 8;
        case KEY_KP0: case KEY_KP5: return 16;
    }
    return 0;
}

/**
 * @brief      A key has gone down or up. (This is in the keyboard's task.)
 */
static void _KeyChanged(uint8_t code,uint8_t modifiers,bool isDown) {
    if (isDown && MENKey(code)) return;
    #ifdef CPU_DEBUGGER
    if (isDown) DBGKeyPressed(code);
    if (isDown && DBGIsStopped()) return;                                           // They are the debugger's.
    #endif
    if (code == KEY_ESC && isDown && (modifiers & 0x11) != 0) { resetWanted = true;return; }
    if (code == KEY_F12 && isDown && (modifiers & 0x11) != 0) { turboWanted = true;return; }
    const uint8_t bit = keypad ? _KeypadBit(code) : 0;
    if (bit != 0) { keypadBits = isDown ? keypadBits | bit : keypadBits & ~bit;return; }
    KEYPress(code,isDown);
}

void INPInitialise(void) { KBDSetKeyHandler(_KeyChanged); }

static uint8_t _Pad(void) {
    const HIDGAMEPAD *p = HIDReadGamepad(0);
    if (p == NULL || !p->connected) return 0;
    return (p->dy < 0 ? 1 : 0) | (p->dy > 0 ? 2 : 0) | (p->dx < 0 ? 4 : 0) | (p->dx > 0 ? 8 : 0) | ((p->a || p->b || p->x || p->y) ? 16 : 0);
}

/**
 * @brief      The mouse, or the PC's pointer, as somewhere on the picture.
 */
static void _Mouse(void) {
    static int x = FVID_WIDTH / 2,y = FVID_HEIGHT / 2;                              // In the picture, hi-res pixels across
    static int32_t lastX = 0,lastY = 0;
    int32_t buttons,moveX,moveY;
    int pointX,pointY;
    HIDGetMouseStatus(NULL,NULL,&buttons);
    if (HIDGetPointer(&pointX,&pointY)) { x = (pointX - LEFT_EDGE) / 2;y = pointY * FVID_HEIGHT / DSP_HEIGHT; }
    else if (HIDGetMouseMovement(&moveX,&moveY)) {
        x += moveX - lastX;y += (moveY - lastY) / 2;
        lastX = moveX;lastY = moveY;
    }
    x = (x < 0) ? 0 : (x >= FVID_WIDTH) ? FVID_WIDTH - 1 : x;
    y = (y < 0) ? 0 : (y >= FVID_HEIGHT) ? FVID_HEIGHT - 1 : y;
    if (buttons & 1) { fvid.penX = FVID_LEFT + x;fvid.penY = FVID_TOP + y;fvid.penSeen = true; }
    KEYSetWheel(WHEEL_LEFT + x * (WHEEL_RIGHT - WHEEL_LEFT) / (FVID_WIDTH - 1),
                WHEEL_TOP + y * (WHEEL_BOTTOM - WHEEL_TOP) / (FVID_HEIGHT - 1),buttons & 0x3F);
}

void INPUpdate(void) {
    KEYSetJoystick(_Pad() | keypadBits);
    _Mouse();
    if (turboWanted) { turboWanted = false;FLARESetSpeed(FLAREGetSpeed() == 0 ? 1 : 0); }
    if (resetWanted) { resetWanted = false;FLAREReset(); }
}
