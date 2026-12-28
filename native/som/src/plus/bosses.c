/* bosses.c: see bosses.h. */
#include "plus/bosses.h"

#include <string.h>

#include "actor/actor.h"
#include "engine/objects.h"
#include "engine/spells.h"
#include "plus/plus.h"
#include "plus/spells.h"
#include "system/kept.h"

/* A spell that is only seen. Nobody pays for it, and no name is told. */
static void show(Actor *caster, int spell)
{
    caster->spell = (u8)spell;
    caster->spell_level = 1;
    caster->spell_spirit = 0;
    ActorCastSpellNow(caster);
}

void plus_boss_waterspout(Actor *boss)
{
    if (boss->boss.mode == 0 || boss->effect != EFFECT_NONE)
        return;
    memset(boss->spell_targets, 0, sizeof boss->spell_targets);
    boss->spell_targets[0] = (u8)(actor_number(boss) + 1);
    boss->spell_target_count = 1;
    show(boss, SPELL_WATERSPOUT);
}

void plus_boss_pulls(const Actor *boss)
{
    enum { CLOSE = 0x30, OUT_OF_REACH = 0x40, SPEED = 2, ACT_KNEELS = 6 };

    for (int i = 0; i < HEROES && boss->boss.mode != 0; i++) {
        Actor *hero = &g.actors[i];
        const HeroGap *gap = &boss->gaps[i];

        if (hero->state != ACTOR_IN_PLAY || hero->lift >= OUT_OF_REACH || gap->across + gap->down < CLOSE)
            continue;
        hero->facing = gap->hero_left ? FACING_LEFT : FACING_RIGHT;
        hero->speed_x = gap->hero_left ? SPEED : -SPEED;
        hero->speed_y = gap->hero_above ? SPEED : -SPEED;
        hero->act = ACT_KNEELS;
    }
}

void plus_boss_avenged(Actor *beaten)
{
    enum { TIMES = 2 };

    memset(beaten->spell_targets, 0, sizeof beaten->spell_targets);
    beaten->spell_target_count = 0;
    for (int i = HEROES; i < HEROES + ENEMIES; i++) {
        Actor *other = &g.actors[i];

        if (other == beaten || other->state != ACTOR_IN_PLAY || (other->condition & AILMENT_DEAD))
            continue;
        plus_raise_barrier(other, AILMENT_FROZEN, TIMES);
        beaten->spell_targets[beaten->spell_target_count++] = (u8)(i + 1);
    }
    if (beaten->spell_target_count != 0)
        show(beaten, SPELL_BARRIER_OF_ICE);
}

/* ---- what nobody can block ---- */

enum {
    FIRST_WAIT = 180, WAIT = 120,       /* frames */
    WHILE = 300,                        /* frames in which only so much can be taken: */
    PART = 4                            /* of the most hit points he can have */
};
typedef struct Spared { u16 left, taken; } Spared;     /* frames left of that while, and what was taken in it */
static KEEP Spared spared[HEROES];
static KEEP u16 waits;                  /* frames */

void plus_boss_fight_anew(void)
{
    memset(spared, 0, sizeof spared);
    waits = FIRST_WAIT;
}

/* While an event goes on no hero can do anything, so that is no part of the wait. */
void plus_boss_frame(void)
{
    if (g.event_state != EVENT_NONE)
        return;
    if (waits != 0)
        waits--;
    for (int i = 0; i < HEROES; i++)
        if (spared[i].left != 0 && --spared[i].left == 0)
            spared[i].taken = 0;
}

bool plus_boss_waits(const Actor *boss) { return plus(PLUS_BOSSES_LEAVE_A_CHANCE) && waits != 0 && (boss->marks & MARK_BOSS); }

/* A blow he could have blocked is none of this: it reaches him while he is free. */
void plus_boss_spares(Actor *hero, const Actor *boss, u16 damage_before)
{
    if (!plus(PLUS_BOSSES_LEAVE_A_CHANCE) || !actor_is_hero(hero) || !(boss->marks & MARK_BOSS) || hero->damage <= damage_before)
        return;

    Spared *s = &spared[actor_number(hero)];
    const int most = hero->hit_points_most / PART, room = most > s->taken ? most - s->taken : 0;
    int damage = hero->damage - damage_before;

    if (damage > room)
        damage = room != 0 ? room : 1;
    if (s->left == 0)
        s->left = WHILE;
    s->taken += (u16)damage;
    hero->damage = (u16)(damage_before + damage);
    waits = WAIT;
}
