/*
 * settings.h: what the player has chosen in the pause menu, in one file, "options", beside the saved games: full screen or a window,
 * the filter, the language, and what the buttons are bound to (input/bindings.h).
 */
#ifndef SOM_SYSTEM_SETTINGS_H
#define SOM_SYSTEM_SETTINGS_H

#include "system/types.h"

void settings_open(void);               /* once, in init() */
void settings_save(void);

/* Full screen until the player chooses a window. A change made by the system's own keys or menu is kept as well. */
bool full_screen_offered(void);         /* false where the window cannot change */
bool full_screen_on(void);
void full_screen_set(bool on);
void full_screen_update(void);          /* in every update */

/* What the picture is seen through: the engine's Cathode, a television with a tube, and with its beam scan or without. The beam makes
   what moves sharper, and flickers on some displays, so only the player turns it on. It needs a display of 120 Hz or more: chosen on
   another it is not taken, and one that was chosen before stands as Cathode there, and is back with the display. Off until the player chooses. The file has these numbers, 0 and 1 from before
   there was the third. */
typedef enum Filter { FILTER_OFF, FILTER_CATHODE, FILTER_BEAM_SCAN, FILTERS } Filter;
Filter filter_now(void);
bool filter_next(void);                 /* false: that was the beam scan, the display is too slow, and it is Cathode */

#endif
