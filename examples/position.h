// position.h - put sprites at a horizontal position (0..159)
//
// Use it in the VBLANK part of the frame, or between two parts of the picture:
//     set_x(0, player_x);   // object 0 = player 0
//     set_x(1, enemy_x);    // object 1 = player 1
//     apply_x();            // move them to the exact pixel
// Objects: 0 = player 0, 1 = player 1, 2 = missile 0, 3 = missile 1, 4 = ball.

#ifndef POSITION_H
#define POSITION_H

void set_x(char obj, char x)
{
    char steps;
    // The TIA can only place objects every 15 pixels (5 CPU cycles):
    // count the 15 pixel steps, the rest is a fine move done by apply_x().
    steps = 1;
    x += 16;                          // offset found by measuring
    while (x >= 15) {
        x -= 15;
        steps++;
    }
    Y = obj;
    HMP0[Y] = (7 - x) << 4;           // fine move, from -7 to +7 pixels
    X = steps;
    strobe(WSYNC);                    // start of a new line
    csleep(7);                        // wait until the visible part of the line
    do { X--; } while (X);            // wait 5 cycles per step
    RESP0[Y] = 0;                     // the object starts here
}

void apply_x()
{
    strobe(WSYNC);
    strobe(HMOVE);                    // apply the fine moves
    strobe(WSYNC);
    strobe(HMCLR);                    // clear them for next time
}

#endif
