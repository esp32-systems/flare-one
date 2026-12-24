// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      flare_keyboard.c
//      Purpose :   The PC keyboard, the joystick, and the demo's controller.
//      Date :      24th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The Flare One has a PC's keyboard, an XT one : a byte for each key, and with bit 7 set when it is let go.
//      They arrive with their bits the other way round (the ROM's tables, and its test of bit 0).
//
//      Keys come from another task, so go in a queue. The keyboard sends the next once the Z80 has cleared the
//      last, and not while its clock is held low. When it is let go after a while it says that it has started.
//

#include <string.h>
#include "common_module.h"
#include "usb_keycodes.h"
#include "flare_machine.h"

#define QUEUE           (64)                                                        // A power of 2
#define BYTE_LINES      (16)                                                        // A byte takes about a millisecond.
#define START_LINES     (80)                                                        // To test itself
#define HELD_LINES      (100)                                                       // The clock low for this resets it
#define STARTED         (0xAA)
#define REPEAT_AFTER    (25)                                                        // Frames
#define REPEAT_EVERY    (5)
#define TYPE_WAIT       (50)

enum { K_RESET = 1,K_CLOCK = 2,K_INTERRUPT = 4 };

static volatile uint8_t queue[QUEUE];
static volatile uint32_t added = 0,taken = 0;
static uint8_t control,data;
static bool valid;                                                                  // There is a byte
static int wait,held;                                                               // Lines until the next, and that the clock is low
static volatile uint8_t repeating = 0;                                              // The key held down, 0 for none
static volatile int repeatIn = 0;

static uint8_t stick = 0,stickHeld = 0;
static uint8_t wheelX = 120,wheelY = 53,wheelButtons = 0,wheelWhich = 0;

//
//      Each key's code, by its USB one. The keypad's are also the arrows, and so on, as an XT has no others.
//
static const uint8_t codes[256] = {
    [KEY_ESC] = 0x01,[KEY_1] = 0x02,[KEY_2] = 0x03,[KEY_3] = 0x04,[KEY_4] = 0x05,[KEY_5] = 0x06,[KEY_6] = 0x07,[KEY_7] = 0x08,[KEY_8] = 0x09,
    [KEY_9] = 0x0A,[KEY_0] = 0x0B,[KEY_MINUS] = 0x0C,[KEY_EQUAL] = 0x0D,[KEY_BACKSPACE] = 0x0E,[KEY_TAB] = 0x0F,
    [KEY_Q] = 0x10,[KEY_W] = 0x11,[KEY_E] = 0x12,[KEY_R] = 0x13,[KEY_T] = 0x14,[KEY_Y] = 0x15,[KEY_U] = 0x16,[KEY_I] = 0x17,[KEY_O] = 0x18,
    [KEY_P] = 0x19,[KEY_LEFTBRACE] = 0x1A,[KEY_RIGHTBRACE] = 0x1B,[KEY_ENTER] = 0x1C,[KEY_LEFTCTRL] = 0x1D,[KEY_RIGHTCTRL] = 0x1D,
    [KEY_A] = 0x1E,[KEY_S] = 0x1F,[KEY_D] = 0x20,[KEY_F] = 0x21,[KEY_G] = 0x22,[KEY_H] = 0x23,[KEY_J] = 0x24,[KEY_K] = 0x25,[KEY_L] = 0x26,
    [KEY_SEMICOLON] = 0x27,[KEY_APOSTROPHE] = 0x28,[KEY_GRAVE] = 0x29,[KEY_LEFTSHIFT] = 0x2A,[KEY_BACKSLASH] = 0x2B,
    [KEY_Z] = 0x2C,[KEY_X] = 0x2D,[KEY_C] = 0x2E,[KEY_V] = 0x2F,[KEY_B] = 0x30,[KEY_N] = 0x31,[KEY_M] = 0x32,[KEY_COMMA] = 0x33,[KEY_DOT] = 0x34,
    [KEY_SLASH] = 0x35,[KEY_RIGHTSHIFT] = 0x36,[KEY_KPASTERISK] = 0x37,[KEY_LEFTALT] = 0x38,[KEY_RIGHTALT] = 0x38,[KEY_SPACE] = 0x39,
    [KEY_CAPSLOCK] = 0x3A,[KEY_F1] = 0x3B,[KEY_F2] = 0x3C,[KEY_F3] = 0x3D,[KEY_F4] = 0x3E,[KEY_F5] = 0x3F,[KEY_F6] = 0x40,[KEY_F7] = 0x41,
    [KEY_F8] = 0x42,[KEY_F9] = 0x43,[KEY_F10] = 0x44,[KEY_NUMLOCK] = 0x45,
    [KEY_KP7] = 0x47,[KEY_KP8] = 0x48,[KEY_KP9] = 0x49,[KEY_KPMINUS] = 0x4A,[KEY_KP4] = 0x4B,[KEY_KP5] = 0x4C,[KEY_KP6] = 0x4D,[KEY_KPPLUS] = 0x4E,
    [KEY_KP1] = 0x4F,[KEY_KP2] = 0x50,[KEY_KP3] = 0x51,[KEY_KP0] = 0x52,[KEY_KPDOT] = 0x53,[KEY_KPENTER] = 0x1C,[KEY_KPSLASH] = 0x35,
    [KEY_HOME] = 0x47,[KEY_UP] = 0x48,[KEY_PAGEUP] = 0x49,[KEY_LEFT] = 0x4B,[KEY_RIGHT] = 0x4D,[KEY_END] = 0x4F,[KEY_DOWN] = 0x50,
    [KEY_PAGEDOWN] = 0x51,[KEY_INSERT] = 0x52,[KEY_DELETE] = 0x53
};

static void _Add(uint8_t code) {
    if (added - taken >= QUEUE) return;
    queue[added % QUEUE] = code;
    __atomic_store_n(&added,added + 1,__ATOMIC_RELEASE);
}

void KEYPress(uint8_t usbCode,bool isDown) {
    const uint8_t code = codes[usbCode];
    if (code == 0) return;
    _Add(isDown ? code : code | 0x80);
    if (isDown) { repeating = code;repeatIn = REPEAT_AFTER; } else if (repeating == code) repeating = 0;
}

void KEYReset(void) {
    taken = added;control = K_CLOCK;data = 0;valid = false;wait = held = 0;repeating = 0;
}

bool KEEPINRAM(KEYInterrupts)(void) { return valid && (control & K_INTERRUPT); }

static uint8_t _Reverse(uint8_t n) {
    n = (n >> 4) | (n << 4);
    n = ((n & 0xCC) >> 2) | ((n & 0x33) << 2);
    return ((n & 0xAA) >> 1) | ((n & 0x55) << 1);
}

void KEEPINRAM(KEYLine)(void) {
    if (!(control & K_CLOCK)) { held++;return; }
    if (wait > 0) { wait--;return; }
    if (valid || taken == __atomic_load_n(&added,__ATOMIC_ACQUIRE)) return;
    data = _Reverse(queue[taken % QUEUE]);valid = true;
    taken = taken + 1;
}

uint8_t KEYReadData(void) { return data; }

uint8_t KEYReadStatus(void) { return (valid ? 1 : 0) | ((control & K_INTERRUPT) ? 0x40 : 0); }

void KEYWriteControl(uint8_t n) {
    if ((n & K_CLOCK) && !(control & K_CLOCK)) {
        if (held >= HELD_LINES) { taken = added;_Add(STARTED);wait = START_LINES;valid = false; }
        held = 0;
    }
    control = n;
    if (n & K_RESET) { if (valid) wait = BYTE_LINES;valid = false; }
    FLAREUpdateInterrupt();
}

// *******************************************************************************************
//
//                                      Typing by itself
//
// *******************************************************************************************

static char typing[512];
static int typed = 0,typingStep = 0;
static uint8_t typingKey;
static bool typingShift,typingControl;

void KEYType(const char *text) {
    strncpy(typing,text,sizeof(typing) - 1);typing[sizeof(typing) - 1] = '\0';
    typed = typingStep = 0;
}
bool KEYIsTyping(void) { return typing[typed] != '\0'; }

/**
 * @brief      The next key : press it for some frames, let it go, and wait for the program to have it.
 */
static void _Type(void) {
    static const char plain[] = "1234567890-=\b\tqwertyuiop[]\n\0asdfghjkl;'`\0\\zxcvbnm,./";
    static const char shifted[] = "!@#$%^&*()_+\0\0QWERTYUIOP{}\0\0ASDFGHJKL:\"~\0|ZXCVBNM<>?";
    const char c = typing[typed];
    if (c == '\0') return;
    if (c == KEY_TYPE_WAIT) {
        if (++typingStep >= TYPE_WAIT) { typingStep = 0;typed++; }
        return;
    }
    if (typingStep == 0) {
        if (taken != added) return;
        const char *p = memchr(plain,c,sizeof(plain) - 1),*s = memchr(shifted,c,sizeof(shifted) - 1);
        typingControl = c > 0 && c < 27 && p == NULL;
        if (typingControl) p = memchr(plain,c + 'a' - 1,sizeof(plain) - 1);
        typingShift = p == NULL && s != NULL;
        typingKey = (c == ' ') ? 0x39 : (c == 27) ? 0x01 : (p != NULL) ? p - plain + 2 : (s != NULL) ? s - shifted + 2 : 0;
        if (typingShift) _Add(0x2A);
        if (typingControl) _Add(0x1D);
        if (typingKey != 0) _Add(typingKey);
    }
    if (typingStep == 2) {
        if (typingKey != 0) _Add(typingKey | 0x80);
        if (typingShift) _Add(0xAA);
        if (typingControl) _Add(0x9D);
    }
    if (++typingStep == 4) { typingStep = 0;typed++; }
}

void KEYFrame(void) {
    _Type();
    if (repeating != 0 && --repeatIn <= 0) { repeatIn = REPEAT_EVERY;_Add(repeating); }
}

// *******************************************************************************************
//
//                                          Joysticks
//
// *******************************************************************************************

void KEYSetJoystick(uint8_t bits) { stick = bits; }
void KEYHoldJoystick(uint8_t bits) { stickHeld = bits; }
uint8_t KEYReadJoystick(void) { return ~(stick | stickHeld) & 0x1F; }

//
//      The Hitchhikers demo has the Konix's controller, at E0 : 5 or 6 is written for up and down, or left and right, and
//      it is read a moment later. Port A0 has its buttons and pedals, 0 when pressed (demo).
//
void KEYSetWheel(uint8_t horizontal,uint8_t vertical,uint8_t buttons) { wheelX = horizontal;wheelY = vertical;wheelButtons = buttons; }
void KEYWriteWheel(uint8_t n) { wheelWhich = n; }
uint8_t KEYReadWheel(int port) { return (port == 0xA0) ? (uint8_t)~wheelButtons : (wheelWhich == 5) ? wheelY : wheelX; }
