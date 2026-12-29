# Played by touch

Only the first player plays by touch. What he sees he touches: an entry of a ring, a file, a letter, a gauge. Controls are there only for what has no
picture of its own, and they are those of the place he is in. The console's buttons are nowhere, and there is no way to bring them up.

## On a map

| Control | What it does | There when |
|---|---|---|
| Stick | walks, in the game's eight directions; its middle goes where the left thumb lands | always |
| Weapon | a tap strikes, held it charges; the frame round it is the gauge, in its colours | the map has fights, or somebody can be talked to |
| Bubble | talks to the one under it; he can be tapped as well, and the weapon does the same and shows the bubble | the B button would talk to him now |
| Dash | runs while held | always; grey while the weapon recharges |
| Corners with an arrow | keep the hero's facing while he walks. The thumb slides up to it from the weapon, which stays held; or another finger does | the weapon has been held for 40 updates and the hero is being walked |
| Menu | his own ring menu | the story has begun |
| Faces | a tap opens that hero's ring menu, held for 24 updates the player leads him | he has such companions |
| Join | brings the player in, as Start does | he leads nobody |

In a "New Game +" ([PLUS.md](PLUS.md)) there are besides:

| Control | What it does | There when |
|---|---|---|
| His other weapon | changes to it | he has chosen one; grey while somebody else holds it or he is not free |
| Quick | the quick menu | he has companions with magic, or there are items |
| Shield | held, he blocks; dragged from where it landed, the thumb turns him. The hero himself can be held as well | the map has fights; grey while he cannot block, as when his weapon still recharges |

The shield is beside the stick, for the left thumb, so that the right one stays on the weapon. The other weapon is over that, with room between them for what
keeps the facing.

A tap on the weapon strikes at once, though the shield is held or the hero would still hold his weapon up for 14 frames after it (`plus/blocking.c`). With the
shield still held he blocks again after the blow, and with the weapon held as well he charges behind it. On a pad that press does nothing.

For each blow the hero turns away the phone knocks once in his player's hand (`nshvc_knock`), if the phone's own setting for touch allows it. An iPad cannot.

The finger on the stick turns him while he runs. In a barrel, which only running takes off, the weapon is grey.

A bubble has three dots for people, an exclamation mark for chests and things, a coin for shops and inns.

A tap on Menu or a face during a blow is not lost, as a button of the console's is: it waits for up to 40 updates until the hero is free
(`PlayerWish()` in `engine/player_buttons.c`).

## While an event speaks

A tap anywhere goes on with the text, and so does the arrow, which is there only while the text waits for that, not while its letters come. An answer
is tapped. Back is there where the choice can be left.

An event holds the player it is for, and the others walk on, as in the original. Whoever can walk keeps the stick, and Dash goes on as it was. A quick tap on the
stick's side goes on with the text when the finger is lifted, and a thumb that steers does not. The arrow is there only for the player the text waits for.

## In a ring menu

| Touch | What it does |
|---|---|
| Go round with the ring, or to the side beside it | the ring goes with the finger; lifted, it settles on an entry, further on after a quick stroke |
| Tap an entry | the ring turns to it and picks it |
| Stroke up or down beside the ring, or the arrows | the ring after or before |
| Tick, Back | picks the entry at the top; leaves |
| Faces | that hero's ring |
| Tap a target, or slide to it and let go | it is for him; All, where a spell can go to all of them |

In a "New Game +" the ring of weapons has a control that makes the weapon at the top the hero's second one. In the quick menu the faces choose whose spells, Items the
things; a tap on an element shows its spells, one on a spell or a thing takes it, and then whom it is for is tapped, or All. The game goes on meanwhile.

In a shop a tap goes on when the shopkeeper has said something; to a question the tick is yes and Back is no.

## In the menus that fill the screen

| Menu | What is touched |
|---|---|
| Game select, files | the window of the choice |
| Name | the letter; a finger that stays down carries the frame along, and the letter it is lifted from counts. Or the name, for the phone's keyboard |
| Action grid | the square and the number, in either order; OK keeps both |
| Window edit | the gauges are dragged; a stroke over the sample changes its pattern to the side and its frame up and down |
| Controller edit, only with a controller | the window of a button gives it the next thing to do; the controller at the top exchanges its shoulders |
| Status | the faces, or a stroke to the side, for another hero |
| Skills | the weapon or the spirit; a stroke to the side, or the control, for the other skills |

In a "New Game +" the skills have the faces too, and a control to the status, from which another leads to the skills.

OK, Save, Erase and Back are beside the menu. The game's own pictures of the cross and the buttons are left out, and the help that names them is told anew
for a finger (`menu/touch_help.c`). Only Controller edit shows a controller's buttons, since it is for them: the ring of
settings has it when the player has a controller, and six entries without it when he has none.

Where a name is entered in English, French or German the phone's keyboard is there at once, which has all the letters. It hides the table: a tap off the letters
and the name puts it away. In Japanese, where names are mostly kana, it comes only when the name is tapped. Return is OK. How a name is typed on
any keyboard is in [DEPARTURES.md](DEPARTURES.md).

## Elsewhere

- The title: a tap anywhere.
- A flight: the stick, Rise and Sink, View, and Map for the map of the world.
- The map of the world: the stick, the other map, and Back.
- The choice of a game: New Game, New Game + and the saved games are tapped.

## How it looks

Everything is made of the game's own pictures, out of the player's data and as he has set it: its windows in the style and colour chosen under "Window
Edit", the weapon as on the ring menu, the faces from the line with the heroes' points, the gauge's colours, the letters. Where the game has no picture
there is one drawn in dots like its own (`input/touch_signs.c`): the boot, the shield, the bubbles, the arrow and the tick. A dot of the controls has the shape of the
game's and is a whole number of pixels.

The controls keep out of the screen's unsafe edges, and over the line with the heroes' points where that reaches so far.

## The files

| File in `src/input/` | |
|---|---|
| `touch.c` | the fingers: what each holds, and the buttons that comes to |
| `touch_offers.c` | what the game can be asked for now |
| `touch_places.c` | where everything is |
| `touch_draw.c`, `touch_signs.c` | the pictures |

| File in `src/menu/` | |
|---|---|
| `ring_touch.c` | a finger on a ring |
| `menu_touch.c` | a finger on the menus that fill the screen |
| `touch_help.c` | the help texts of those |

A finger's button counts only in the place it landed in, so nothing that opens or closes under it takes what was meant for something else. Dash alone goes on
from the map into a text and out of it, as long as the hero can run.

Everything the game reads of it is kept for running ahead ([RUNAHEAD.md](RUNAHEAD.md)); the pictures are drawing alone.

A tap shorter than an update counts from nativeshvc 6.28.1 on.
