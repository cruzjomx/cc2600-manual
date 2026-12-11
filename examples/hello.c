// hello.c - Hello World for the Atari 2600 with cc2600
#include "vcs.h"
#include "vcs_colors.h"
#include "minikernel.h"     // ready-made routine to draw 48 pixel wide text

unsigned char X, Y;         // the X and Y registers of the 6502

// Each letter is 8 pixels wide and 7 lines tall, one byte per line.
// The bottom line comes first. Six letters per row of text.
aligned(256) const char hello[42] = {
    0x84, 0x84, 0x84, 0xfc, 0x84, 0x84, 0x84,   // H
    0xfc, 0x80, 0x80, 0xf8, 0x80, 0x80, 0xfc,   // E
    0xfc, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,   // L
    0xfc, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,   // L
    0x78, 0x84, 0x84, 0x84, 0x84, 0x84, 0x78,   // O
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00    // space
};
aligned(256) const char world[42] = {
    0x84, 0xcc, 0xb4, 0xb4, 0x84, 0x84, 0x84,   // W
    0x78, 0x84, 0x84, 0x84, 0x84, 0x84, 0x78,   // O
    0x84, 0x88, 0x90, 0xf8, 0x84, 0x84, 0xf8,   // R
    0xfc, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,   // L
    0xf0, 0x88, 0x84, 0x84, 0x84, 0x88, 0xf0,   // D
    0x30, 0x00, 0x30, 0x30, 0x30, 0x30, 0x30    // !
};

void main()
{
    mini_kernel_position_sprites_center();  // put the text in the middle

    while (1) {
        // 1. VSYNC: tell the TV a new picture starts (3 lines)
        *VBLANK = 2;
        *VSYNC = 2;
        strobe(WSYNC);
        strobe(WSYNC);
        strobe(WSYNC);
        *VSYNC = 0;

        // 2. VBLANK: time for the game logic (37 lines)
        *TIM64T = 43;
        while (*INTIM);         // wait for the timer
        strobe(WSYNC);
        *VBLANK = 0;            // the picture is visible from here

        // 3. The picture (192 lines)
        *TIM64T = 227;
        *COLUBK = VCS_BLUE;     // background color
        Y = 70;                 // skip 70 lines
        do { strobe(WSYNC); Y--; } while (Y);
        *COLUP0 = VCS_YELLOW;   // text color
        *COLUP1 = VCS_YELLOW;
        mini_kernel_display_text(hello, 7);
        Y = 12;
        do { strobe(WSYNC); Y--; } while (Y);
        *COLUP0 = VCS_WHITE;
        *COLUP1 = VCS_WHITE;
        mini_kernel_display_text(world, 7);
        while (*INTIM);         // the timer fills the rest of the screen
        strobe(WSYNC);

        // 4. Overscan: more time for the logic (30 lines)
        *VBLANK = 2;
        *TIM64T = 35;
        while (*INTIM);
        strobe(WSYNC);
    }
}
