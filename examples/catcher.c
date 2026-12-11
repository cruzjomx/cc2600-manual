// catcher.c - Star Catcher: catch the falling stars with your basket
#include "vcs.h"
#include "vcs_colors.h"
#define MK_ARMY_FONT        // use the digits of the minikernel
#include "minikernel.h"
#include "position.h"

unsigned char X, Y;

#define SKY_LINES 150       // height of the sky, in lines

// Graphics: one byte per line, bottom line first.
// The basket has an extra 0 first: its loop counts lines 8 to 1.
const char star_gfx[8]   = {0x00, 0x10, 0x38, 0x7c, 0xfe, 0x7c, 0x38, 0x10};
const char basket_gfx[9] = {0, 0x3c, 0x7e, 0xff, 0xab, 0xd5, 0xff, 0x81, 0x81};
const char blank[7]      = {0, 0, 0, 0, 0, 0, 0};

char basket_x;              // basket position (0..152)
char star_x, star_y;        // star position (star_y = 0 at the bottom)
char speed;                 // how fast the star falls
char lives;
int score;
char rnd;                   // random numbers
char sound;                 // sound timer
char gfx;                   // star line for the next scanline

void new_star()
{
    // random numbers: a simple "LFSR"
    if (rnd & 1) rnd = (rnd >> 1) ^ 0xB4;
    else rnd = rnd >> 1;
    star_x = (rnd & 0x7F) + 12;
    star_y = SKY_LINES;
}

void new_game()
{
    basket_x = 76;
    lives = 3;
    score = 0;
    speed = 1;
    new_star();
}

void play_sound(char type)
{
    *AUDC0 = type;          // 4 = pure tone, 8 = noise
    *AUDF0 = 8;
    *AUDV0 = 8;
    sound = 10;             // play for 10 frames
}

void game_logic()
{
    if (sound) {
        sound--;
        if (!sound) *AUDV0 = 0;
    }
    if (!lives) {           // game over: press fire to play again
        if (!(*INPT4 & 0x80)) new_game();
        return;
    }
    // joystick: bit 7 = right, bit 6 = left (0 = pressed)
    if (!(*SWCHA & 0x80) && basket_x < 152) basket_x += 2;
    if (!(*SWCHA & 0x40) && basket_x > 0) basket_x -= 2;
    // the star falls
    if (star_y > speed) {
        star_y -= speed;
        return;
    }
    // it reached the basket line: caught or missed?
    if (star_x + 8 > basket_x && star_x < basket_x + 8) {
        score++;
        play_sound(4);
        if ((score & 7) == 0 && speed < 4) speed++;     // faster every 8 stars
    } else {
        lives--;
        play_sound(8);
    }
    new_star();
}

void main()
{
    rnd = 0x5A;
    new_game();
    lives = 0;              // start in "game over": press fire

    while (1) {
        // 1. VSYNC (3 lines)
        *VBLANK = 2;
        *VSYNC = 2;
        strobe(WSYNC);
        strobe(WSYNC);
        strobe(WSYNC);
        *VSYNC = 0;

        // 2. VBLANK (37 lines): logic and sprite positions
        *TIM64T = 43;
        game_logic();
        *NUSIZ0 = 0;            // normal sprites (the score changes them)
        *NUSIZ1 = 0;
        *VDELP0 = 0;
        *VDELP1 = 0;
        set_x(0, basket_x);     // player 0 = basket
        set_x(1, star_x);       // player 1 = star
        apply_x();
        *COLUP0 = VCS_ORANGE;
        *COLUP1 = VCS_YELLOW;
        if (lives) gfx = 0;
        else gfx = 0xFF;        // game over: no star
        while (*INTIM);
        strobe(WSYNC);
        *VBLANK = 0;

        // 3. The picture (192 lines)
        *TIM64T = 227;
        *COLUBK = VCS_BLUE;     // the sky
        Y = SKY_LINES;
        do {
            strobe(WSYNC);
            *GRP1 = gfx;        // draw the line we prepared
            gfx = 0;
            X = Y - star_y;     // inside the star?
            if (X < 8) gfx = star_gfx[X];
            if (!lives) gfx = 0;
            Y--;
        } while (Y);
        strobe(WSYNC);
        *GRP1 = 0;
        Y = 8;                  // the basket, 8 lines
        do {
            strobe(WSYNC);
            *GRP0 = basket_gfx[Y];
            Y--;
        } while (Y);
        strobe(WSYNC);
        *GRP0 = 0;
        *COLUBK = VCS_GREEN;    // the ground
        Y = 6;
        do { strobe(WSYNC); Y--; } while (Y);
        // score: lives, a space, then 4 digits
        mk_s0 = _mk_digits[X = lives];
        mk_s1 = blank;
        mini_kernel_update_score_4_digits(score);
        *COLUP0 = VCS_WHITE;
        *COLUP1 = VCS_WHITE;
        mini_kernel_6_sprites();
        while (*INTIM);         // the timer fills the rest
        strobe(WSYNC);

        // 4. Overscan (30 lines)
        *VBLANK = 2;
        *TIM64T = 35;
        while (*INTIM);
        strobe(WSYNC);
    }
}
