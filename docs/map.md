# The map of the original

The original is Batman by Jon Ritman and Bernie Drummond, from the tape `Batman (The Hit Squad).tzx`, 49828 bytes. `tools/map/map.json` has the place of everything in that file. `tools/map/orig.py` gives the memory of the running game, `tools/map/dis.py` lists its code in `build/map/code.lst`, and `tools/map/check.py` decodes everything and lists the bytes that nothing explains.

Addresses here are those of the running game.

## From the tape to memory

- The tape has Speedlock 1. Its long block has plain data: the loading screen at 2163, 6912 bytes, and the game at 9075, 40751 bytes. The game goes to 0x5B00 and starts at 0x6580.
- The start moves the part from 0xA4C4 up by 0x374, so it runs from 0xA838. The space from 0xA000 is for work.
- On a 128K machine the start also puts a sound player for the AY and its tunes at 0xC000 in RAM bank 1. It writes other jumps at 18 places and a table at 0x8EE3, so that the game calls this player and not the one for the beeper. The new game has the 128K sounds only.

## The screen

- x counts 2 pixels, from 0x40 at the left edge to 0xBF. y counts 1 pixel, from 0x48 at the top.
- A thing has a place u, v, z. u and v go away from the player, to the left and to the right. z goes down, and 0xC0 is the floor.
- x = u - v + 0x80. y = 2z - u - v + 0x7F.
- A pass changes u or v by 1, so a walking thing moves by 2 pixels across and 1 down.

## Rooms

A room has a number of 16 bits: bits 15 to 12 are its place along u, 11 to 8 along v, 7 to 4 its floor, where a lower number is higher. The first room is 8A40, and the Batcraft is in E500.

`rooms/rooms` has an entry for each room: a byte with the length of the rest, the high byte of the number, and then bits, the highest first.

| Bits | What |
|---|---|
| 4 | bits 7 to 4 of the number |
| 3 | shape, a line of `rooms/shapes`: min u, min v, max u, max v |
| 3 | colour |
| 3 | style of the walls |
| 3 | style of the doors: pictures 2n and 2n + 1 |
| 4 x 3 | the sides max v, max u, min v, min u: 0 wall, 1 open, n from 2 a door at z = 0x96 + 6(9 - n) |
| 3 | floor: 6 kills, 7 has no floor and leads to the room below |
| | things, to a type of 0xFF |

**Things.** A type has 8 bits. From 0xC0 it is a group of `rooms/groups`, followed by three offsets of 3 bits for u, v and z. The first two have a sign, and 7 is taken from the third. Groups can hold groups. Any other type is a line of `rooms/types`: picture, behaviour, flags. After it come two bits. Bit 1: one more bit says for all of them if they are mirrored, else each has its own bit. Bit 0, or no bit 1: a row of places, which ends with 7, 7, 0. A place is u, v, z with 3 bits each: u = 8u + 12, v = 8v + 12, z = 0x96 + 6z.

**Rooms behind.** An open side at max v or max u shows the next room there, with its walls and things. The colours, walls and floor are then those of the last room that was read.

**Doors** have two halves. A door over the floor has blocks under it, and masonry in the wall behind. The part of the nearer half that the wall hides is not drawn: from row 2 x height + 8, two pixels more in each row, up to 8.

**Walls** are panels of 16 x 56 pixels from the far corner to both sides, 8 pixels lower with each. `rooms/wall_order` has their order, two bits for each panel. The place where the order starts depends on the length of the wall and on a door in it. Panel 4 is the space over a door, 5 the end at an open side.

**Floor.** A tile has 24 rows. The left wall's columns start at row 0 and the right wall's at row 8, and it goes on after 16 rows. The front edge has 11 rows.

## Things

A thing has 18 bytes: two links of its list, flags, u, v, z, picture, kind, behaviour, the ways that it moved, the ways that it is pushed, what it stands on, animation, direction, and a number for lifts. `src/game/state.h` has the meaning of each bit.

- **Size.** A box from z - 6 to z, and around the middle: 3 each way, 4 when wide, 4 x 1 for a wall, or a corner of 4 x 4 that is 18 high.
- **Order.** A list goes from the farthest thing to the nearest. There are five: the rooms behind (1, 2), outside at the far side (3), the room (0), and outside at the near side (4). They are drawn in this order. Two things are compared by the ways in which their boxes overlap: `order` in `src/rules/things.c`.
- **Pictures.** Codes 0x00 to 0x0F are doors, 24 x 56. 0x10 to 0x2F are 24 x 32 and are shown by two things, one over the other. 0x30 to 0x4F are 24 x 24, and 0x50 to 0x5F are 32 x 28. Bit 7 mirrors. The mask is a block after the pixels: a set bit there, with no pixel, shows what is behind.

## A pass

The main loop reads the keys, runs every thing from the nearest to the farthest, then the hero, and waits until 4 interrupts have passed since the last wait. So there are 12.5 passes in a second. In full rooms the original needs up to about 7 interrupts and is slower. The new game keeps 4.

### What things do

| Number | What |
|---|---|
| 1 | falls, and goes where it is pushed |
| 2 to 5 | a belt: moves what stands on it |
| 6, 7, 8 | walks, and turns back, left or right when it cannot go on |
| 9, 0C, 0D | walks and turns to a slanted, any or a straight way by chance: 1 in 16, or when it cannot go on |
| 0A | slides on after a push, two steps in a pass |
| 0B | walks, and turns to any way when it cannot go on |
| 0E | goes to the hero |
| 0F | a switch: a push stops everything in the room |
| 10 | goes to the hero along the shorter way |
| 11 | a lift between two heights. 13, 14, 19 and 1A start one |
| 12 | the cloud of a thing that goes away |
| 15 | sinks when something stands on it |
| 16, 1B | goes away when something touches it, or stands on it |
| 17, 18 | as 7 and 6, and does not fall |

A thing falls 2 in a pass, or 1 when the ground is 1 away. It rises 1 when a lift pushes it. A chaser with no direction reads a byte of the original's code as its keys.

### The hero

- He goes 1 in a pass, and 2 while he has speed. The first pass of a new direction only turns him. The speed count goes down by 1 for every 2 passes in which he moves.
- A jump needs the boots. It is 4 passes up, 8 with a jump count or from a spring or a present (pictures 0x51 and 0x36), and 10 with both. He goes up by 2 in a pass. A free pass over him gives 2, and one that is 1 away gives 1.
- He falls 2 in a pass. With the belt he falls 1, and can carry and jump while he does.
- In the air he goes on as before. With the thruster the keys steer him.
- The bag takes the thing under him that can be carried. He puts it down when there is space for 6 over him.
- A deadly thing kills him from every side, and a soft one only from above or below. A shield stops that. The shield count goes down by 1 every 3 passes.
- Through a door or an open side he comes to the next room at its other side. Above z 0x84 he goes to the room above, if it has a floor.
- After he dies, 11 passes show the cloud. Then the game waits for the end of the tune. The room starts again where he came in. With no life left, one time in 4 he gets one more chance.

### Special things

`rooms/items` has 7 bytes for each: the room with bit 0 as "taken", the place, the picture, and what it gives.

| Number | Gives |
|---|---|
| 0 to 3 | the thruster, the belt, the boots, the bag |
| 4 | saves the game |
| 5, 6, 7, 8 | 99 speed, a life, 10 jumps, 99 shield |
| 9 | takes speed, jumps and shield away |
| 10 to 16 | a part of the Batcraft |

In each new game, chance decides which of two things gives a life and which one takes everything.

A saved game keeps the powers, the lives and the parts. It has no other counts.

The game is won in room E500 with all parts, when the hero is at u 0x14, v 0x28, z 0xB4, faces right to the front, and stands still.

The score is 16 for each room, 400 for each power and part, 100 for each other thing, and 900 for the win.

### Chance

The state has 31 bits and starts with 0x216E6F4A. `src/rules/chance.c` has the formula. The menus take a number in each round of their loop, so each game is another one.

## Keys

`text/keymap` has 7 bytes for each half row of keys, one for each control: left, right, down, up, jump, carry, pause. A clear bit is a key. The ninth row is the joystick.

When two directions are down, the setting for the sensitivity decides: low keeps the way that he goes, high takes the new one.

## Text

0x7187 has the strings, each with 0xFF at its end. A code from 0x80 prints another string. From 0x20 it is a letter. The commands: 0 clears the screen, 1 new line, 2 clears to the end of the line, 3 normal height, 4 double height, 5 a colour, 6 to 31 a column and a row.

## Sound

The AY has three channels. A tune has three bytes before it: what to add to each note, tone and noise, and volume. Its first byte is the place in the row. A note has the number in bits 7 to 3, 0 for a rest, and the length in bits 2 to 0. Two 0xFF end it, and 0xFF with another byte starts it again. The volume follows a shape of 8 steps. In a rest and after the end it goes down by 2 in each interrupt.

| Sound | Channel | Setting for the sound |
|---|---|---|
| walk, rise, fall | A | nasty |
| switch, land, jump, bag, cursor | C | nasty, useful |
| bump, crumble | B, when it is free | nasty, useful |
| dying, a special thing, the theme | all | nasty, useful |

The hero asks for one sound in a pass, the one with the highest number: 1 walk, 3 rise, 4 fall, 5 bump, 6 roof, 7 land, 8 jump, 9 bag. It plays when channel B is silent.
