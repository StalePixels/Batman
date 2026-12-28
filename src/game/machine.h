/* Time, sound and keys. In main memory. */
#ifndef MACHINE_H
#define MACHINE_H

#include <stdint.h>

/* Time goes in parts of 1/300 s, so that a frame is a whole number of them at
 * 50 Hz and at 60 Hz. */
#define STEP        6           /* 1/50 s */
#define PASS        (4 * STEP)

extern volatile uint8_t clock;
extern volatile uint8_t frames;

void frame_50(void);
void frame_60(void);
void frame_wait(void);

/* --- sound.c ----------------------------------------------------------------*/

extern uint8_t sound_level;     /* 0 quiet, 1 some, 2 all */
extern uint8_t tune_bytes[0x12D];   /* the original's tunes, from 0xC000 */
extern uint8_t tune_tables[31 + 128];
void sound_start(void);
void sound_step(void);          /* 50 times a second */

/* --- keys.c -----------------------------------------------------------------*/

#define CONTROLS    7           /* left, right, down, up, jump, carry, pause */
#define KEY_SHIFT   0
#define KEY_ENTER   30
#define KEY_JOYSTICK 40
#define KEY_NONE    0xFF

extern uint8_t keymap[9][CONTROLS]; /* 8 half rows of keys, then the joystick */
extern uint8_t joystick;        /* 0 none */
extern uint8_t steady;          /* the first way of two keys stays */
extern uint8_t pause_key;

void keys_start(void);
void keys_read(void);           /* key_dirs, key_carry and pause_key */
uint8_t key_down(void);         /* the number of a key, or KEY_NONE */

#endif
