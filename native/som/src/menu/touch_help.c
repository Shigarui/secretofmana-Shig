/* touch_help.c: see touch_help.h. */
#include "menu/touch_help.h"

#include "input/told.h"
#include "menu/text_lines.h"
#include "pause/letters.h"
#include "system/kept.h"
#include "system/language.h"

/* A row of a help window is read in two lines, the first of LINE_LETTERS letters: one that has no more ends with two line ends, a longer one
   with one. Each has as many rows as the game's own, which the window counts on. By g.help_text. */
static const char *const japanese_texts[] = {
    "ニューゲーム:  オリジナルのゲームを、かんぜんさいげん。\n" "ニューゲーム+: あたらしいあそびと、手ごわいバランス。\n"
    "ゲームにさんか: どの機器でも、ともだちとプレイ。\n" "ゲームファイル: 前のぼうけんの続きから。\n",
    "セーブをすると、ふるいデータが消えます。\n" "セーブする:「セーブ」  しない:「戻る」",
    "ゲージをなぞるとカラーが変わります。\n" "ウィンドウを左右になぞるともよう、上下でわくが変わります。\n" "「OK」でとうろく、「戻る」でキャンセル",
    NULL,
    "行動パターンを決めてください。\n" "パワーをどこまでためますか?\n" "012345678",
    "武器のレベルかくにんができます。\n" "見たい武器をさわると、見ることができます。\n\n",
    "魔法のレベルかくにんができます。\n" "見たい精れいをさわると、見ることができます。\n\n",
    "へんこうしたいボタンのウィンドウをさわってください。\n" "上のコントローラーをさわると、タイプが変わります。\n"
    "「OK」でとうろく、「戻る」でキャンセル\n\n",
    NULL
};
static const char *const english_texts[] = {
    "NEW GAME:   THE ORIGINAL GAME, FULLY RESTORED\n" "NEW GAME +: NEW GAMEPLAY AND BALANCE FOR MORE OF A CHALLENGE\n"
    "JOIN GAME:  PLAY WITH YOUR FRIENDS ON ANY DEVICE\n" "GAME FILE:  CONTINUE A PRIOR ADVENTURE\n",
    "SAVING OVER AN OLD FILE WILL ERASE THE OLD DATA.\n" "TAP “SAVE” TO SAVE IT.  TAP “BACK” TO LEAVE IT.",
    "DRAG A GAUGE TO CHANGE ITS COLOR. SWIPE THE WINDOW ABOVE:\n" "SIDEWAYS FOR ITS PATTERN, UP AND DOWN FOR ITS FRAME.\n"
    "TAP “OK” TO SET.  TAP “BACK” TO EXIT.",
    " TAP A LETTER TO ENTER IT, OR THE NAME TO TYPE IT.\n" " NAMES CAN BE UP TO 6 LETTERS LONG.\n" " TAP “OK” TO CONTINUE.\n\n",
    "TAP A PLACE FOR ACTION TYPE AND A LEVEL FOR THE GAUGE.\n" "KEEP GAUGE UP TO WHICH LEVEL?  TAP IT, THEN TAP “OK”.\n" " 0 1 2 3 4 5 6 7 8",
    "CHECK THE WEAPON SKILL/LEVEL DATA HERE.\n" "TAP A WEAPON TO SEE ITS DATA.\n\n\n",
    "CHECK THE MAGIC SKILL/LEVEL DATA HERE.\n" "TAP AN ELEMENTAL TO SEE ITS DATA.\n\n",
    "TAP A WINDOW TO CHANGE WHAT ITS BUTTON DOES.\n" "TAP THE CONTROLLER ABOVE TO CHANGE ITS TYPE.\n"
    "TAP “OK” TO SET.  TAP “BACK” TO EXIT.\n\n",
    NULL
};
static const char *const french_texts[] = {
    "Nouveau Jeu :   le jeu d'origine, entièrement restauré\n"
    "Nouveau Jeu + : un jeu et un équilibre inédits, plus corsés\n"
    "Rejoindre :     jouez entre amis, sur tous les appareils\n"
    "Fichier :       reprenez une aventure commencée",
    "Sauvegarder sur un fichier utilisé efface ses données.\n"
    "Touchez “Sauver” pour sauvegarder et “Retour” pour quitter.",
    "Glissez sur une jauge pour changer sa couleur. Sur la\n"
    "fenêtre du haut, glissez de côté pour son motif, de haut\n"
    "en bas pour son cadre. “OK” : valider. “Retour” : quitter.",
    "Touchez une lettre pour l'entrer, ou le nom pour l'écrire.\n"
    "6 lettres maximum pour un nom !\n\n"
    "Touchez “OK” pour continuer.\n\n",
    "Touchez un type d'action et un niveau pour la jauge.\n"
    "Le niveau de la jauge ? Touchez-le, puis touchez “OK”.\n"
    " 0 1 2 3 4 5 6 7 8",
    "Vérifiez ici les niveaux/effets des armes.\n"
    "Touchez une arme pour consulter ses données.\n\n",
    "Vérifiez ici les niveaux/effets des magies.\n"
    "Touchez un Elément pour consulter ses données.\n\n",
    "Touchez une fenêtre pour changer la fonction du bouton.\n"
    "Touchez la manette du haut pour changer son type.\n"
    "Touchez “OK” pour valider et “Retour” pour quitter.\n\n",
    NULL
};
static const char *const german_texts[] = {
    "Neues Spiel:   Das Original, vollständig wiederhergestellt\n"
    "Neues Spiel +: Neues Spielgefühl, neue Balance, mehr Risiko\n"
    "Mitspielen:    Spiele mit Freunden auf jedem Gerät\n"
    "Altes Spiel:   Setze ein früheres Abenteuer fort",
    "Speicherst Du auf einem alten Spiel, wird dieses gelöscht.\n"
    "“Sichern”: Speichern     “Zurück”: Menü verlassen",
    "Ziehe an einem Regler, um seine Farbe zu ändern. Wische\n"
    "über das Fenster oben: seitwärts für das Muster, auf und ab\n"
    "für den Rahmen. “OK”: bestätigen  “Zurück”: verlassen",
    "Tippe auf einen Buchstaben oder auf den Namen, um ihn zu\n"
    "schreiben. Ein Name kann aus max. 6 Buchstaben bestehen.\n"
    "Tippe auf “OK”, um fortzufahren.\n\n",
    "Tippe auf ein Verhalten und auf einen Level.\n"
    "Bis zu welchem Level aufladen? Antippen, dann auf “OK”.\n"
    " 0 1 2 3 4 5 6 7 8",
    "Waffen-Information: Level und Wirkung der Waffen.\n"
    "Tippe auf eine Waffe, um Infos über sie zu bekommen.\n\n",
    "Magie-Information: Level und Wirkung der Zauber.\n"
    "Tippe auf einen Elementargeist, um Infos zu bekommen.\n\n",
    "Tippe auf ein Fenster, um die Belegung zu ändern.\n"
    "Tippe auf den Controller oben, um seinen Typ zu ändern.\n"
    "“OK”: Wahl bestätigen  “Zurück”: Menü verlassen\n\n",
    NULL
};
static const char *const *const texts[LANGUAGES] = { english_texts, japanese_texts, french_texts, german_texts };

/* The name's help for a keyboard; the Japanese screen has none. */
static const char *const name_by_keyboard[LANGUAGES] = {
    [ENGLISH] =
    " TYPE A NAME, OR PICK LETTERS WITH THE ARROWS AND SPACE.\n" " NAMES CAN BE UP TO 6 LETTERS LONG.\n" " PRESS RETURN TO CONTINUE.\n\n",
    [FRENCH] =
    "Tapez un nom, ou choisissez avec les flèches et espace.\n"
    "6 lettres maximum pour un nom !\n\n"
    "Appuyez sur RETURN pour continuer.\n",
    [GERMAN] =
    "Tippe einen Namen oder wähle mit Pfeilen und Leertaste.\n"
    "Ein Name kann aus max. 6 Buchstaben bestehen.\n"
    "Drücke RETURN, um fortzufahren.\n\n"
};

static const char *help_text(int number)
{
    enum { HELP_START = 0, HELP_NAME = 3 };

    /* the choice of a game has two choices more than the cartridge's text tells of; ours names no button */
    if (number == HELP_START || told_flag(g.menu_pad, TOLD_BY_TOUCH))
        return texts[language][number];
    return number == HELP_NAME && told_flag(g.menu_pad, TOLD_BY_KEYBOARD) ? name_by_keyboard[language] : NULL;
}

void MenuCodes(const char *s, u8 *codes, int most)
{
    int length = 0;

    while (*s != 0 && length < most - 2) {
        if (*s == '\n') {
            codes[length++] = MENU_CODE_LINE_END;
            s++;
        } else {
            length += letter_codes(&s, &codes[length]);
        }
    }
    codes[length] = MENU_CODE_END;
}

const u8 *TouchHelp(int number)
{
    enum { MOST = 400 };
    static KEEP u8 made[MOST];          /* g.text_pointer stays at its end after the menu is gone */
    const char *s = help_text(number);

    if (s == NULL)
        return NULL;
    MenuCodes(s, made, MOST);
    return made;
}
