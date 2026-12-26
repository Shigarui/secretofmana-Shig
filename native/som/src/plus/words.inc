/*
 * words.inc: names and descriptions that are others in a "New Game +".
 *
 * WORDS(FEATURE, table of data/tables.h, number in it, ENGLISH, JAPANESE, FRENCH, GERMAN)
 * Bytes between braces are the game's own signs, in hexadecimal.
 */

/* the spells and what the menu says about them, at the places they always had */
WORDS(SPEED_DOWN_HIT_AND_EVADE_DOWN, spell_description_pointers, 0x02, " TANGLES AND \nLOWERS ACC & EVA.", "てきをもつれ\nさせ、めいちゅうとかいひを下げる",
      " EMPETRE/BAIS\nSE % DEGATS & FUITE.", " FESSELT/SENK\nT TREFFER & AUSWEICHEN.")
WORDS(MUD_SABER_REPLACES_STONE_SABER, spell_names, 0x03, "MUD SABER", "マッドセイバー",
      "SABRE BOUE", "SCHLAMMKLINGE")
WORDS(MUD_SABER_REPLACES_STONE_SABER, spell_description_pointers, 0x03, " WEAPONS GAIN\n THE POWER OF EARTH!", "仲間の武器に\n、だいちのちからをもたせる",
      " ARMES AVEC L\nA FORCE DE LA TERRE !", " WAFFEN ERHAL\nTEN DIE KRAFT DER ERDE.")
WORDS(HELLFIRE_REPLACES_EXPLODER, spell_names, 0x0D, "HELLFIRE", "ヘルファイア",
      "FEU D'ENFER", "HÖLLENFEUER")
WORDS(HELLFIRE_REPLACES_EXPLODER, spell_description_pointers, 0x0D, " BURNS OFF FR\nACTION OF ENEMY HP.", "じごくのほの\nおが、てきのHPをけずる",
      " LE FEU CONSU\nME LES PV DE L'ENNEMI.", " VERBRENNT DI\nE KRAFTPUNKTE DER GEGNER.")
WORDS(DUST_FLARE_REPLACES_FIRE_BOUQUET, spell_names, 0x10, "DUST FLARE", "ダストフレア",
      "SABLE ARDENT", "GLUTSTAUB")
WORDS(DUST_FLARE_REPLACES_FIRE_BOUQUET, spell_description_pointers, 0x10, " HOT DUST PET\nRIFIES ENEMY.", "あついスナが\n、てきをせきかさせる",
      " DU SABLE BRU\nLANT PETRIFIE L'ENNEMI.", " HEISSER STAU\nB VERSTEINERT DIE GEGNER.")
WORDS(INFERNO_BARRIER_REPLACES_BLAZE_WALL, spell_names, 0x11, "INFERNO BARRIER", "インフェルノバリア",
      "MUR D'ENFER", "INFERNOWAND")
WORDS(INFERNO_BARRIER_REPLACES_BLAZE_WALL, spell_description_pointers, 0x11, " A WALL OF FI\nRE BURNS ATTACKERS.", "ほのおのカベ\nが、なぐるてきをひダルマにする",
      " UN MUR DE FE\nU BRULE LES ATTAQUANTS.", " EINE FEUERWA\nND VERBRENNT ANGREIFER.")
WORDS(LUNAR_MAGIC_CELESTIAL_CASCADE, spell_description_pointers, 0x1A, " CAUSES RANDO\nM EFFECTS.", "てきになにが\nおこるかわからない",
      " PROVOQUE DES\n EFFETS IMPREVISIBLES.", " VERURSACHT Z\nUFÄLLIGE EFFEKTE.")
WORDS(HERBAL_BOOST_REPLACES_MOON_ENERGY, spell_names, 0x1D, "HERBAL BOOST", "ハーブブースト",
      "TONUS VEGETAL", "KRÄUTERKRAFT")
WORDS(SLEEP_FLOWER_POISON, spell_description_pointers, 0x1E, " CAUSES SLEEP\n & POISON.", "てきをねむら\nせ、どくにもする",
      " ENDORT ET EM\nPOISONNE L'ENNEMI.", " SCHLÄFERT EI\nN UND VERGIFTET.")
WORDS(BURST_HEALTH_COST, spell_description_pointers, 0x1F, " SELF-EXPLODE\nS TO HARM ENEMIES.", "HPをつかって\nばくはつし、てきをおそう",
      " EXPLOSE POUR\n BLESSER LES ENNEMIS.", " SPRENGT SICH\n, UM GEGNER ZU VERLETZEN.")
WORDS(SHADOW_SABER_REPLACES_EVIL_GATE, spell_names, 0x24, "SHADOW SABER", "シャドウセイバー",
      "SABRE OMBRE", "SCHATTENKLINGE")
WORDS(SHADOW_SABER_REPLACES_EVIL_GATE, spell_description_pointers, 0x24, " WEAPONS GAIN\n THE POWER TO TAKE MP!", "仲間の武器に\nMPすいとりのちからをもたせる",
      " ARMES POUVAN\nT PRENDRE PM !", " WAFFEN ERHAL\nTEN DIE KRAFT, MP ZU STEHLEN.")

/* the items */
WORDS(MAGICAL_HERB, thing_names, 0x8C, "Magical Herb", "まほうのハーブ",
      "Herbe magique", "Zauberkräuter")
WORDS(FAERIE_COCONUT, thing_names, 0x93, "Faerie Coconut", "ようせいのココナッツ",
      "Coco des fées", "Elfenkokosnuß")

WORDS(KILLABLE_SNOWMEN, enemy_names, 0x54, "Snowman", "ゆきだるま",
      "Bonhomme neige", "Schneemann")
WORDS(FROSTY_THE_FRIENDLY_ALCHEMIST, place_name_pointers, 7, "ice palace", "クリスタルパレス",
      "PALAIS-GLACE", "EISPALAST")

WORDS(WALL_FACE_UNCRUSHABLE_BARRELS, enemy_attack_texts, 0x0C, "Moogle Beam", "モーグリビーム",
      "Raimimi", "Zapplerstrahl")
