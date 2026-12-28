/* The hero: walking, jumping, falling, the bag, and dying. */
#include "rules.h"
#include "game/tunes.h"

uint8_t nudge;

static uint8_t rising;          /* passes of the jump that are left */
static uint8_t going;           /* keys of this pass with a high half of ones */
static uint8_t went;            /* the same of the last pass */
static uint8_t bag_key;         /* the key was down */
static uint8_t gliding;
static uint8_t from_side, from_u, from_v, from_z;
static uint8_t shield_tick, speed_tick;
static uint8_t still, blink_tick, blink_long;
static uint8_t walk_near, walk_far, dying_frame;    /* places in hero_frames */

#define FRAMES_NEAR     (hero_frames + 1)
#define FRAMES_FAR      (hero_frames + 7)
#define FRAMES_DYING    (hero_frames + 13)

void hero_reset(void)
{
    rising = 0;
    going = 0xFF;
    carried = 0;
    bag_key = 0;
}

/* When the program starts. A variable in a bank has no value of its own then. */
void hero_first(void)
{
    shield_tick = 3;
    speed_tick = 2;
    still = blink_long = 0x30;
    blink_tick = 2;
    hero.act = hero.dir = hero.anim = hero.param = 0;
    hero.pic = 0x10;
    walk_near = walk_far = gliding = blink = 0;
    hero2 = hero;
    hero2.id = 1;
}

void want_noise(uint8_t n)
{
    if (n > noise)
        noise = n;
}

static uint8_t frame_next(uint8_t *at, const uint8_t *frames)
{
    if (!frames[*at])
        *at = 0;
    return frames[(*at)++];
}

void hero_dies(void)
{
    if (counts[COUNT_SHIELD] || dying)
        return;
    dying = 12;
    tune(TUNE_DIE);
}

/* --- parts of a pass -------------------------------------------------------*/

static uint8_t hero_floor(void)
{
    if (!hero_list)
        return 0xC0;
    if ((uint8_t)(bounds[0].max_v - 3) < hero.v)
        return door_z[0];
    if ((uint8_t)(bounds[0].min_v + 2) >= hero.v)
        return door_z[2];
    if ((uint8_t)(bounds[0].max_u - 3) < hero.u)
        return door_z[1];
    return door_z[3];
}

/* One step by the keys, and a second one when he is fast. */
static void hero_go(uint8_t keys)
{
    uint8_t n = keys | 0xF0, d;

    going = n;
    if (n != 0xFF) {
        going = 0;
        want_noise(1);
        if (n != went) {
            went = n;           /* the first pass only turns him */
            n = 0xFF;
        }
    }
    d = keys_dir(n & hero.pushed);
    if (d != NO_DIR) {
        if (!blocked(&hero, d)) {
            thing_step(&hero, way);
            if (!counts[COUNT_SPEED])
                return;
            if (!--speed_tick) {
                speed_tick = 2;
                count_down(COUNT_SPEED);
            }
            d = keys_dir(n);
            if (d == NO_DIR)
                return;
            if (!blocked(&hero, d))
                thing_step(&hero, way);
            else
                want_noise(5);
            return;
        }
        if ((hero.moved | 0xF0) != 0xFF)
            want_noise(5);
    }
    hero.moved |= 0x0F;
}

/* Faces the way of the last keys. Returns 1 when his back shows. */
static uint8_t hero_look(void)
{
    uint8_t d = keys_dir(went);

    if (d & 2)
        hero.flags &= ~F_MIRROR;
    else
        hero.flags |= F_MIRROR;
    return d & 4 ? 1 : 0;
}

static void bag(void)
{
    uint8_t z, n;
    thing_t *t;

    if (!(powers & 8))
        return;
    if (!key_carry) {
        bag_key = 0;
        return;
    }
    if (bag_key)
        return;
    bag_key = 1;
    want_noise(9);
    if (!carried) {
        t = to_carry(&hero);
        if (!t)
            return;
        carried = t;
        panel_changed(PANEL_BAG);
        thing_take_away(t);
        return;
    }
    if (hero_list)
        return;
    z = hero.z;
    for (n = 3; n; --n) {
        if (thing_above(&hero) != FREE) {
            hero.z = z;
            return;
        }
        hero.z -= 2;
    }
    t = carried;
    t->u = hero.u;
    t->v = hero.v;
    t->z = z;
    list_place(t);
    t->flags &= ~F_GHOST;
    t->moved = t->pushed = 0xFF;
    carried = 0;
    panel_changed(PANEL_BAG);
    thing_below(&hero, hero_floor());
}

static void jump(void)
{
    uint8_t n = 0;

    if (!(powers & 4) || hero_list || (key_dirs & 1))
        return;
    if (hero.on && (hero.on->pic == 0x51 || hero.on->pic == 0x36))
        ++n;
    if (count_down(COUNT_JUMPS))
        ++n;
    rising = n == 2 ? 10 : 4 + (n << 2);
    want_noise(8);
}

static void hero_place(uint8_t pic)
{
    hero.pic = pic;
    hero.pushed = nudge;
    list_again(&hero);
    hero_list = list_now;
    list_now = 0;
    if (!tune_busy())
        tune(noise);
}

/* On his feet, or on the way up. */
static void hero_walks(uint8_t keys)
{
    uint8_t back, pic;

    hero_go(keys);
    back = hero_look();
    if (going == 0xFF) {
        walk_near = walk_far = 0;
        pic = 0x13;
        if (!back) {
            pic = 0x10;
            if (!--still) {
                still = 1;
                if (!--blink_tick) {
                    blink_tick = 2;
                    blink ^= 1;
                }
                pic = 0x17;
                if (!--blink_long) {
                    blink_long = 0x60;
                    still = 0x30;
                }
            }
        }
    } else {
        still = 0x30;
        pic = back ? frame_next(&walk_far, FRAMES_FAR) : frame_next(&walk_near, FRAMES_NEAR);
    }
    hero.moved |= 0x20;
    hero_place(pic);
}

static void hero_falls(void)
{
    still = 0x30;
    want_noise(4);
    hero.moved &= ~0x20;
    if (!(powers & 2))
        ++hero.z;
    ++hero.z;
    if (powers & 1)
        hero_go(key_dirs >> 1);
    hero_place(0x15 + hero_look());
}

static void hero_pass(void)
{
    uint8_t r, old;

    noise = 0;
    list_now = hero_list;
    if (rising && hero_list)
        rising = 0;
    else if (rising) {
        --rising;
        r = thing_above(&hero);
        if (r == FREE) {
            --hero.z;
            want_noise(3);
        } else if (!(hero.moved & 0x10)) {
            want_noise(6);
        }
        if (r != FREE)
            hero.moved |= 0x10;
        if (r != AT) {
            hero.moved &= ~0x10;
            hero.moved |= 0x20;
            --hero.z;
        }
        /* In the air he goes on, unless he can steer. */
        if ((powers & 1) && keys_dir(key_dirs >> 1) != NO_DIR)
            hero_walks(key_dirs >> 1);
        else
            hero_walks(went);
        return;
    }
    hero.moved |= 0x10;
    hero.pushed |= 0x20;
    r = thing_below(&hero, hero_floor());
    if (r == FREE) {
        gliding = 0;
        hero_falls();
        return;
    }
    if (r == NEAR) {
        if (powers & 2) {
            if (beside && (beside->flags & F_DEADLY)) {
                gliding = 0;
                hero_falls();
                return;
            }
            old = gliding;
            gliding = 0xFF;
            if (old) {
                bag();
                jump();
            }
            hero_falls();
            return;
        }
        ++hero.z;
        if (((hero.pic - 0x15) & 0xFE) == 0)
            want_noise(7);
    } else {
        if (leaving & 0x80)
            hero.pushed = 0xFF;
        if (!(hero.moved & 0x20))
            want_noise(7);
        hero.moved |= 0x20;
        if (!(hero.pushed & 0x10)) {
            hero.pushed |= 0x10;
            if (thing_above(&hero) == AT)
                want_noise(6);
            else {
                --hero.z;
                hero.moved &= ~0x10;
            }
        }
    }
    gliding = 0;
    bag();
    jump();
    hero_walks(key_dirs >> 1);
}

/* --- the hero in a new room ------------------------------------------------*/

void hero_enter(void)
{
    static const uint8_t side_bit[4] = { 8, 4, 2, 1 };
    uint8_t n = leaving, e;

    hero.act = 0;
    hero.kind = K_HERO;
    hero2.kind = K_HERO | K_SECOND;
    dying_frame = 0;
    hero.flags = F_DOUBLE;
    from_side = n;
    if (n && n < 5) {
        e = (n - 1) ^ 1;
        if (!(room_open & side_bit[e]))
            hero.z = door_z[e];
    }
    switch (n) {
    case 0:
        hero.u = 0x2C;
        hero.v = 0x45;
        hero.z = 0x84;
        break;
    case 1: hero.u = bounds[0].max_u; break;
    case 2: hero.v = bounds[0].max_v; break;
    case 3: hero.u = bounds[0].min_u; break;
    case 4: hero.v = bounds[0].min_v; break;
    case 5:
        hero.u = start_u;
        hero.v = start_v;
        hero.z = start_z;
        break;
    case 6: hero.z = 0x84; break;
    case 7: hero.z = 0xBA; break;
    }
    if (n < 6)
        went = n == 0 ? 0xF7 : n == 1 ? 0xFD : n == 2 ? 0xFB : n == 3 ? 0xFE : n == 4 ? 0xF7 : 0x08;
    leaving = 0x80;
    from_u = hero.u;
    from_v = hero.v;
    from_z = hero.z;
    hero.on = 0;
    hero.moved = hero.pushed = 0xFF;
    list_place(&hero);
    hero_list = list_now;
    dying = 0;
    list_now = 0;
}

/* The next room, by the side that he left through. */
static void next_room(void)
{
    switch (leaving) {
    case 1: case 5: room -= 0x1000; break;
    case 2: room = (room & 0xF0FF) | ((room - 0x100) & 0x0F00); break;
    case 3: room += 0x1000; break;
    case 4: room = (room & 0xF0FF) | ((room + 0x100) & 0x0F00); break;
    case 6: room = (room & 0xFF00) | (uint8_t)(room + 0x10); break;
    default: room = (room & 0xFF00) | (uint8_t)(room - 0x10); break;
    }
}

static uint8_t die_pass(void)
{
    uint8_t n;

    if (--dying) {
        hero.flags = hero2.flags = 0;
        n = frame_next(&dying_frame, FRAMES_DYING);
        hero2.pic = n;
        hero.pic = n ^ 0x80;
        return STAY;
    }
    dying = 1;
    if (tune_busy())
        return STAY;
    lives_lost = lives_lost == 0x99 ? 0 : (lives_lost & 15) == 9 ? lives_lost + 7 : lives_lost + 1;
    if (!count_down(COUNT_LIVES)) {
        if (chance() & 3)
            return GAME_OVER;
        late_show();
    }
    hero.u = from_u;
    hero.v = from_v;
    hero.z = from_z;
    leaving = from_side;
    return NEW_ROOM;
}

uint8_t hero_run(void)
{
    if (dying)
        return die_pass();
    if (!--shield_tick) {
        shield_tick = 3;
        count_down(COUNT_SHIELD);
    }
    nudge = 0xFF;
    if (leaving) {
        /* He walks on until he is in the room. */
        if (hero_list)
            key_dirs = went << 1 | 1;
        else
            leaving = 0;
    }
    hero_pass();
    if (hero.z < 0x84) {
        rising = 0;
        if (!room_above)
            leaving = 7;
    }
    if (!(leaving & 0x7F))
        return STAY;
    next_room();
    return NEW_ROOM;
}
