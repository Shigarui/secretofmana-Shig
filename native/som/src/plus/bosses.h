/* bosses.h: "New Game +": what some of the great enemies do besides. */
#ifndef SOM_PLUS_BOSSES_H
#define SOM_PLUS_BOSSES_H

#include "system/state.h"

/* The one that spins, once it is angry: a spout of water around it, and a pull towards it on every hero who is not close by. */
void plus_boss_waterspout(Actor *boss);
void plus_boss_pulls(const Actor *boss);

/* One of the three that catch heroes is beaten: the others get a barrier of ice. */
void plus_boss_avenged(Actor *beaten);

/* What nobody can block, as it reaches a hero while the game holds him in a pose: a spell, or an attack that is shown on him. A great enemy
   begins its fight with a wait, waits again after each of these, and takes no more than a part of his hit points with them in a while. */
void plus_boss_fight_anew(void);                /* a map starts */
void plus_boss_frame(void);
bool plus_boss_waits(const Actor *boss);        /* the time to its next attack does not run yet */
void plus_boss_spares(Actor *hero, const Actor *boss, u16 damage_before);       /* it has just added to hero->damage */

#endif
