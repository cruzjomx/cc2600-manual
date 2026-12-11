// dotdash.c - Dot Dash: eat all the dots in the corridor, avoid the ghost.
// The flashing dots at both ends let you eat the ghost for a while.
#include "vcs.h"
#include "vcs_colors.h"
#define MK_ARMY_FONT
#include "minikernel.h"
#include "position.h"

unsigned char X, Y;

// Graphics, 8 lines each. Index 0 is not used: lines go from 8 (top) to 1 (bottom).
// Lines 5 and 4 must be the same: the dots are drawn on those two lines.
const char muncher_open[9]   = {0, 0x3c, 0x7e, 0xfc, 0xf0, 0xf0, 0xfc, 0x7e, 0x3c};
const char muncher_closed[9] = {0, 0x3c, 0x7e, 0xff, 0xff, 0xff, 0xff, 0x7e, 0x3c};
const char ghost_gfx[9]      = {0, 0xdb, 0xff, 0xff, 0xff, 0xff, 0xdb, 0x7e, 0x3c};
const char blank[7]          = {0, 0, 0, 0, 0, 0, 0};

// The 20 dots are playfield pixels. These tables tell, for each dot, which of
// the 6 playfield bytes holds it (PF0, PF1, PF2 left, then PF0, PF1, PF2 right)
// and which bit.
const char dot_byte[20] = {0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5};
const char dot_mask[20] = {0x20, 0x80, 0x40, 0x10, 0x04, 0x01, 0x02, 0x08, 0x20, 0x80,
                           0x20, 0x80, 0x40, 0x10, 0x04, 0x01, 0x02, 0x08, 0x20, 0x80};
const char all_dots[6]  = {0xa0, 0x55, 0xaa, 0xa0, 0x55, 0xaa};

char dots[6];               // the dots still there
char pf0l, pf1l, pf2l;      // what is drawn this frame (power dots may be hidden)
char pf0r, pf1r, pf2r;
char dots_left;
char *muncher_ptr;          // current picture of the muncher
char g0, g1;                // sprite lines 5 and 4 (the dot lines)
char player_x, ghost_x;
char facing_left;
char scared;                // > 0: the ghost is blue and can be eaten
char ghost_wait, ghost_speed;
char lives, frame, sound;
int score;

void reset_positions()
{
    player_x = 76;
    ghost_x = 4;
    scared = 0;
}

void new_level()
{
    X = 5;
    do {
        dots[X] = all_dots[X];
        X--;
    } while (X != 0xFF);
    dots_left = 20;
    reset_positions();
}

void new_game()
{
    lives = 3;
    score = 0;
    ghost_speed = 3;        // the ghost moves 2 frames out of 3
    new_level();
}

void play_sound(char type, char freq)
{
    *AUDC0 = type;
    *AUDF0 = freq;
    *AUDV0 = 6;
    sound = 6;
}

void eat_dot()
{
    char i;
    if (player_x & 4) return;       // between two dots
    i = player_x >> 3;              // dot under the muncher's mouth
    X = dot_byte[Y = i];
    if (!(dots[X] & dot_mask[Y])) return;   // already eaten
    dots[X] = dots[X] ^ dot_mask[Y];
    dots_left--;
    if (i == 0 || i == 19) {        // power dot
        scared = 250;
        score += 5;
        play_sound(12, 4);
    } else {
        score++;
        play_sound(4, 20);
    }
    if (!dots_left) {               // level cleared: faster ghost
        if (ghost_speed < 6) ghost_speed++;
        new_level();
    }
}

void move_ghost()
{
    ghost_wait++;
    if (ghost_wait == ghost_speed) {    // rest one frame out of ghost_speed
        ghost_wait = 0;
        return;
    }
    if (scared) {
        scared--;
        if (frame & 1) return;          // half speed when scared
        if (ghost_x < player_x) {       // run away
            if (ghost_x > 0) ghost_x--;
        } else {
            if (ghost_x < 152) ghost_x++;
        }
    } else {
        if (ghost_x < player_x) ghost_x++;
        else if (ghost_x > player_x) ghost_x--;
    }
}

void check_catch()
{
    char d;
    if (ghost_x > player_x) d = ghost_x - player_x;
    else d = player_x - ghost_x;
    if (d >= 6) return;
    if (scared) {                   // eat the ghost: it goes to the far end
        score += 20;
        scared = 0;
        if (player_x < 76) ghost_x = 152;
        else ghost_x = 0;
        play_sound(4, 2);
    } else {                        // caught!
        lives--;
        play_sound(8, 15);
        reset_positions();
    }
}

void game_logic()
{
    frame++;
    if (sound) {
        sound--;
        if (!sound) *AUDV0 = 0;
    }
    if (!lives) {                   // game over: press fire
        if (!(*INPT4 & 0x80)) new_game();
        return;
    }
    if (!(*SWCHA & 0x80) && player_x < 152) {   // right
        player_x++;
        facing_left = 0;
    }
    if (!(*SWCHA & 0x40) && player_x > 0) {     // left
        player_x--;
        facing_left = 8;
    }
    eat_dot();
    move_ghost();
    check_catch();
}

void prepare_picture()
{
    if (frame & 8) muncher_ptr = muncher_open;  // open and close the mouth
    else muncher_ptr = muncher_closed;
    g0 = muncher_ptr[5];
    g1 = ghost_gfx[5];
    *REFP0 = facing_left;
    *COLUP0 = VCS_YELLOW;
    if (!scared) *COLUP1 = VCS_RED;
    else if (scared < 60 && (frame & 8)) *COLUP1 = VCS_WHITE;  // almost over
    else *COLUP1 = VCS_LBLUE;
    pf0l = dots[0];
    pf1l = dots[1];
    pf2l = dots[2];
    pf0r = dots[3];
    pf1r = dots[4];
    pf2r = dots[5];
    if (frame & 16) {               // power dots flash
        pf0l = pf0l & 0x80;         // hide dot 0
        pf2r = pf2r & 0x7f;         // hide dot 19
    }
}

// One line of dots. The left half of the playfield is written first; the right
// half must be written when the TV beam is in the middle of the line (cycles
// 38 to 48 for PF0). Each "LDA / STA" takes 6 cycles.
inline void dot_line()
{
    strobe(WSYNC);
    *GRP0 = g0;             // cycle 6
    *GRP1 = g1;             // 12
    *PF0 = pf0l;            // 18
    *PF1 = pf1l;            // 24
    *PF2 = pf2l;            // 30
    csleep(6);              // 36
    *PF0 = pf0r;            // 42
    *PF1 = pf1r;            // 48
    *PF2 = pf2r;            // 54
}

void main()
{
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

        // 2. VBLANK (37 lines)
        *TIM64T = 43;
        game_logic();
        *NUSIZ0 = 0;
        *NUSIZ1 = 0;
        *VDELP0 = 0;
        *VDELP1 = 0;
        set_x(0, player_x);
        set_x(1, ghost_x);
        apply_x();
        prepare_picture();
        while (*INTIM);
        strobe(WSYNC);
        *VBLANK = 0;

        // 3. The picture (192 lines)
        *TIM64T = 227;
        *COLUBK = VCS_BLACK;
        *COLUPF = VCS_BLUE;
        Y = 60;
        do { strobe(WSYNC); Y--; } while (Y);
        *PF0 = 0xF0;            // top wall
        *PF1 = 0xFF;
        *PF2 = 0xFF;
        Y = 4;
        do { strobe(WSYNC); Y--; } while (Y);
        *PF0 = 0;               // inside the corridor
        *PF1 = 0;
        *PF2 = 0;
        Y = 4;
        do { strobe(WSYNC); Y--; } while (Y);
        *COLUPF = VCS_WHITE;    // the dots are white
        Y = 8;                  // sprite lines 8, 7, 6
        do {
            strobe(WSYNC);
            *GRP0 = muncher_ptr[Y];
            *GRP1 = ghost_gfx[Y];
            Y--;
        } while (Y != 5);
        dot_line();             // sprite lines 5 and 4, with the dots
        dot_line();
        Y = 3;                  // sprite line 3: also clear the dots
        strobe(WSYNC);
        *GRP0 = muncher_ptr[Y];
        *GRP1 = ghost_gfx[Y];
        *PF0 = 0;
        *PF1 = 0;
        *PF2 = 0;
        Y--;
        do {                    // sprite lines 2, 1
            strobe(WSYNC);
            *GRP0 = muncher_ptr[Y];
            *GRP1 = ghost_gfx[Y];
            Y--;
        } while (Y);
        strobe(WSYNC);
        *GRP0 = 0;
        *GRP1 = 0;
        Y = 4;
        do { strobe(WSYNC); Y--; } while (Y);
        *COLUPF = VCS_BLUE;
        *PF0 = 0xF0;            // bottom wall
        *PF1 = 0xFF;
        *PF2 = 0xFF;
        Y = 4;
        do { strobe(WSYNC); Y--; } while (Y);
        *PF0 = 0;
        *PF1 = 0;
        *PF2 = 0;
        *REFP0 = 0;
        Y = 30;
        do { strobe(WSYNC); Y--; } while (Y);
        // score: lives, a space, then 4 digits
        mk_s0 = _mk_digits[X = lives];
        mk_s1 = blank;
        mini_kernel_update_score_4_digits(score);
        *COLUP0 = VCS_WHITE;
        *COLUP1 = VCS_WHITE;
        mini_kernel_6_sprites();
        while (*INTIM);
        strobe(WSYNC);

        // 4. Overscan (30 lines)
        *VBLANK = 2;
        *TIM64T = 35;
        while (*INTIM);
        strobe(WSYNC);
    }
}
