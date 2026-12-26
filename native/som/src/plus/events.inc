/*
 * events.inc: events that are told anew in a "New Game +".
 *
 * EVENT(FEATURE, number, ENGLISH, JAPANESE, FRENCH, GERMAN)
 * EVENT_ORDERS(FEATURE, number, orders)     nothing is said in it: the same in every language
 * EVENT_BY_TOUCH(...)          the same, only for a player who plays by touch
 * The orders of the event stand between braces in hexadecimal, what is said between them as it is read. Of those with the same
 * number the last one that holds counts.
 */

/* the first fight: how blows are blocked */
#define FIRST_FIGHT(english, in_japanese, in_french, in_german) \
    "{29 FF 50}MAN:Hang on!\n I'll help you!{25 FE 24 1B}" english ",\nwait for an opening,\nthen counterattack!{28 00 51 2A FF 00}", \
    "{29 FF 50}おとこ「まってろ、\nいまたすけてやる!{25 FE 24 1B}" in_japanese "\nあいてのスキをまって\nはんげきするんだ!{28 00 51 2A FF 00}", \
    "{29 FF 50}HOMME : Attends !\nJe vais t'aider.{25 FE 24 1B}" in_french ",\nattends une ouverture et\ncontre-attaque !{28 00 51 2A FF 00}", \
    "{29 FF 50}FREMDER:Halte durch!\n Ich helfe Dir!{25 FE 24 1B}" in_german ",\n warte auf eine Lücke\n und schlage zurück!{28 00 51 2A FF 00}"
EVENT(MANUAL_BLOCK, 0x7FD, FIRST_FIGHT("Hold the R Button to Block", "Rをおしつづけて ふせぎ、",
                                       "Maintiens R pour parer", " Halte R, um zu blocken"))
EVENT_BY_TOUCH(MANUAL_BLOCK, 0x7FD, FIRST_FIGHT("Hold the shield to Block", "たてをおさえて ふせぎ、",
                                                "Tiens l'écu pour parer", " Halte den Schild gedrückt"))
#undef FIRST_FIGHT

/* The moon palace can be reached before the ship in the desert, and somebody at Karon's Ferry says how. */
EVENT(EARLY_LUNA, 0x2C0,
    "{42 96 1F 12 B9 50}The Moon Temple is just\neast of here, past a pit\nof quicksand.{28 00 52}"
    "It's too wide for me. But\none who charges a weapon\nlong enough might get over!{15 FF}",
    "{42 96 1F 12 B9 50}ここからひがしに、\nルナのすむきゅうでんがあるけど\nすなじごくがジャマなんだ。{28 00 52}"
    "ぼくにはムリだけど\nぶきのちからをうんとためれば\nとびこせるんじゃないかな?{15 FF}",
    "{42 96 1F 12 B9 50}Le Palais de la Lune est\njuste à l'est, derrière une\nfosse de sables mouvants.{28 00 52}"
    "Trop large pour moi ! Mais\nen chargeant son arme assez\nlongtemps, on passerait !{15 FF}",
    "{42 96 1F 12 B9 50} Der Mondpalast liegt gleich\n im Osten, hinter einer\n Grube voller Treibsand.{28 00 52}"
    " Zu breit für mich! Aber\n wer seine Waffe lange\n auflädt, schafft es wohl!{15 FF}")

/* the snowman who heals, and the name of the Ice Palace on its map */
EVENT_ORDERS(FROSTY_THE_FRIENDLY_ALCHEMIST, 0x40A, "{42 0B 33 10 50}")
EVENT_ORDERS(FROSTY_THE_FRIENDLY_ALCHEMIST, 0x623, "{30 FD 00 30 FE 07 17 15}")
EVENT_ORDERS(FROSTY_THE_FRIENDLY_ALCHEMIST, 0x636, "{42 26 05 26 37 42 56 34 26 32 16 23}")
/* the sword's orb is taken from the boy when he comes to the snowman, so that he can win it */
EVENT_ORDERS(FARMABLE_SWORD_ORB, 0x42B, "{30 C1 09 27 31}")

/* the party does not gather where the whip reaches a post */
EVENT_ORDERS(NO_WHIP_TILE_GATHER, 0x6D7, "{30 03 01 1F 10 00}")

/* the shop of the first Neko; and in the fortress the Grand Temple's */
EVENT_ORDERS(NEKO_DISTRIBUTION_NETWORK, 0x088, "{5D 5F 30 FA 01 02}")
EVENT_ORDERS(NEKO_AND_WATTS_IN_FORTRESS, 0x4F1, "{42 4F 1F 13 0F 13 01}")

/* In both games: the rope leads to the front door of the ruins. */
EVENT_ORDERS(REPAIRS, 0x554, "{3E 02 CE 00}")
/* In both games: the whip reaches a post only with a blow that is not charged, which would throw the party off a cliff. */
#define UNLESS_AT_POST "{06 4D 00 06 00 16 FA 42 03 00 16 FA 42 03 2F 16 FA 4D 00 09 04 16 FA 16 FB}"
#define NO_BLOW "{39 00 06 00 31 00 80 08 00}"
EVENT_ORDERS(REPAIRS, 0x6F8, UNLESS_AT_POST)
EVENT_ORDERS(REPAIRS, 0x6FA, NO_BLOW)
#undef UNLESS_AT_POST
#undef NO_BLOW

/* The cannons shoot to more places: what each one offers, and the flights that go with it. */
#define PAID "{30 0F 00 24 08 50 5D 5F}"
#define ONE_OF_THREE "{59 08}({58 5A 0A}1{5A 0C}2{5A 0E}3)"
#define ONE_OF_THREE_LATIN "{59 10}({58 5A 12}1{5A 15}2{5A 18}3 )"
#define TAKE_OFF "{37 32 00 5F 42 0F 1F 10 F8 27 97 24 10 50}"
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0CE,
    "{42 1E 7F 10 D1 42 11 00 10 FB}" PAID " Hi! Our travel special:\n 50 GP a trip!\n"
    "({58 5A 01}Water Temple{5A 0F}Gaia's Navel){5B 10 FF 10 FD 10 FE}",
    "{42 1E 7F 10 D1 42 11 00 10 FB}" PAID "「ぐふふ、いらっしゃい!\n どこ行く?どこでも50ルク!\n"
    "({58 5A 01}みずのしんでん{5A 09}ガイアのヘソ){5B 10 FF 10 FD 10 FE}",
    "{42 1E 7F 10 D1 42 11 00 10 FB}" PAID "Promotion de la semaine :\n50 PO par excursion.\n"
    "({58 5A 03}Palais de l'Eau{5A 14}Gaya ){5B 10 FF 10 FD 10 FE}",
    "{42 1E 7F 10 D1 42 11 00 10 FB}" PAID " Ciao! Habe Super-Angebot:\n 50 GM ein Flug, eh?\n"
    "({58 5A 01}Wasserpalast{5A 10}Elfenteich){5B 10 FF 10 FD 10 FE}")
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0D1,
    "{42 1E 77 29 1E}" PAID " 50 GP a trip! Where to?{28 00 52} 1: Water Temple\n 2: Gaia's Navel\n 3: Upper Land"
    ONE_OF_THREE_LATIN "{5B 10 FF 10 FD 10 FE 10 CD}",
    "{42 1E 77 29 1E}" PAID "「ぐふふ、いらっしゃい!\n どこ行く?どこでも50ルク!{28 00 52} 1:みずのしんでん\n 2:ガイアのヘソ\n 3:上のだいち"
    ONE_OF_THREE "{5B 10 FF 10 FD 10 FE 10 CD}",
    "{42 1E 77 29 1E}" PAID "50 PO pour une balade ?\nOù ?{28 00 52}1 : Palais-Eau\n2 : Gaya\n3 : Haut Pays"
    ONE_OF_THREE_LATIN "{5B 10 FF 10 FD 10 FE 10 CD}",
    "{42 1E 77 29 1E}" PAID " 50 GM pro Flug! Wohin?{28 00 52} 1: Wasserpalast\n 2: Elfenteich\n 3: Hochland"
    ONE_OF_THREE_LATIN "{5B 10 FF 10 FD 10 FE 10 CD}")
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0CF,
    PAID " Howdy!\n 50 GP a trip!\n({58 5A 01}Potos{5A 07}Gaia's Navel{5A 14}Pandora){5B 10 FF 10 EF 10 F0 10 F1}",
    PAID "「ぐほほ、いら～っしゃ～い!\n どこ行く?どこでも50ルク!{28 00 52} 1:ポトス\n 2:ガイアのヘソ\n 3:パンドーラ"
    ONE_OF_THREE "{5B 10 FF 10 EF 10 F0 10 F1}",
    PAID "Mes hommages !\n50 PO par excursion.\n({58 5A 01}Potos{5A 08}Gaya{5A 0E}Pandore){5B 10 FF 10 EF 10 F0 10 F1}",
    PAID " Ciao ragazzi!\n 50 GM für einen Flug!{28 00 52} 1: Quelldorf\n 2: Elfenteich\n 3: Pandoria"
    ONE_OF_THREE_LATIN "{5B 10 FF 10 EF 10 F0 10 F1}")
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0D0,
    PAID " Hand me 50 GP and\n off you fly!\n({58 5A 01}Kakkara{5A 09}Ice Country{5A 15}Potos){5B 10 FF 10 EC 10 ED 10 EE}",
    PAID "「ぐしし、いらっしゃいよん!\n どこ行く?どこでも50ルク!{28 00 52} 1:カッカラさばく\n 2:こおりのくに\n 3:ポトス"
    ONE_OF_THREE "{5B 10 FF 10 EC 10 ED 10 EE}",
    PAID "Tu me donnes 50 PO et je\nte fais l'offre du siècle !\n({58 5A 01}Kakkara{5A 0A}Polaira{5A 13}Potos){5B 10 FF 10 EC 10 ED 10 EE}",
    PAID "Für 50 GM könnt Ihr\nüberall hin! Eh?{28 00 52} 1: Sandalar\n 2: Weihnachtsinsel\n 3: Quelldorf"
    ONE_OF_THREE_LATIN "{5B 10 FF 10 EC 10 ED 10 EE}")
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0E0,
    PAID " Hey! 50 GP, and you're\n out of here!\n({58 5A 01}Matango{5A 0A}Kakkara{5A 13}Pandora){5B 10 FF 10 EA 10 EB 10 E4}",
    PAID "「ぐぴぴ、いらっしゃい!\n どこ行く?どこでも50ルク!{28 00 52} 1:マタンゴ\n 2:カッカラさばく\n 3:パンドーラ"
    ONE_OF_THREE "{5B 10 FF 10 EA 10 EB 10 E4}",
    PAID "Pssst ! Pour 50 PO,\nje te fais voyager !\n({58 5A 01}Bolet{5A 08}Kakkara{5A 11}Pandore){5B 10 FF 10 EA 10 EB 10 E4}",
    PAID " Ciao! Für 50 Mäuse bringe\n ich Euch hier weg! Okay?{28 00 52} 1: Trüffeldorf\n 2: El Oasis\n 3: Pandoria"
    ONE_OF_THREE_LATIN "{5B 10 FF 10 EA 10 EB 10 E4}")
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0E2,
    PAID " Helloo! 50 GP a ride,\n high up in the sky!\n ({58 5A 03}Kakkara{5A 0C}Ice Country ){5B 10 FF 10 E6 10 F3}",
    PAID "「ぐるる、いらっしゃい!\n どこ行く?どこでも50ルク!\n ({58 5A 02}カッカラ{5A 08}こおりのくに ){5B 10 FF 10 E6 10 F3}",
    PAID "Coucou ! Pour 50 PO,\nun tour dans le ciel ?\n({58 5A 03}Kakkara{5A 0C}Polaira ){5B 10 FF 10 E6 10 F3}",
    PAID " Hallo! Für 50 Mäuse geht's\n hoch in die Lüfte!\n({58 5A 01}Sandalar{5A 0B}Weihnachtsinsel){5B 10 FF 10 E6 10 F3}")
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0E4,
    TAKE_OFF " Pandora? Then hold tight!\n{20 FC 1D 33 20 F7 16 13}",
    TAKE_OFF "「パンドーラだね?\n しっかり つかまってよ!\n{20 FC 1D 33 20 F7 16 13}",
    TAKE_OFF "Pandore ? Accroche-toi !\n{20 FC 1D 33 20 F7 16 13}",
    TAKE_OFF " Pandoria? Gut festhalten!\n{20 FC 1D 33 20 F7 16 13}")
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0EE,
    TAKE_OFF " To Potos with you!\n{20 FC 1D 27 20 F7 16 10}", TAKE_OFF "「ポトスまで ひとっとび!\n{20 FC 1D 27 20 F7 16 10}",
    TAKE_OFF "En route pour Potos !\n{20 FC 1D 27 20 F7 16 10}",
    TAKE_OFF " Auf geht's nach Quelldorf!\n{20 FC 1D 27 20 F7 16 10}")
EVENT(EXTRA_CANNON_TRAVEL_ROUTES, 0x0F3,
    TAKE_OFF " Ice Country? Wrap up warm!\n{20 FC 1D 34 20 F7 16 1D}",
    TAKE_OFF "「こおりのくに?\n あたたかくしてね!\n{20 FC 1D 34 20 F7 16 1D}",
    TAKE_OFF "Polaira ? Couvre-toi bien !\n{20 FC 1D 34 20 F7 16 1D}",
    TAKE_OFF " Weihnachtsinsel?\n Zieht Euch warm an!\n{20 FC 1D 34 20 F7 16 1D}")
#undef PAID
#undef ONE_OF_THREE
#undef ONE_OF_THREE_LATIN
#undef TAKE_OFF
