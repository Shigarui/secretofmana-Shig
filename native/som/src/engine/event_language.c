/* event_language.c: see event_language.h. */
#include "engine/event_language.h"

#include "data/data.h"
#include "menu/text.h"
#include "plus/plus_data.h"
#include "system/language.h"

typedef struct Told { u8 half; u16 first, end; } Told;          /* in SET_EVENTS_FIRST (0) or _SECOND (1) */
typedef struct Passage {
    Told in[LANGUAGES];                 /* with an end of 0 where the version is not read by passages here; empty where it has said it before */
    u8 answers;                         /* bytes at both ends that are the orders of a choice: always the American ones are done */
} Passage;
static const Passage passages[] = {
#define PASSAGE_ROW(half, first, end, half_jp, first_jp, end_jp, half_fr, first_fr, end_fr, half_de, first_de, end_de, answers) \
    { { { half, first, end }, { half_jp, first_jp, end_jp }, { half_fr, first_fr, end_fr }, { half_de, first_de, end_de } }, answers },
#define WHOLE_EVENT(number, in)
#include "data/event_texts.inc"
#undef PASSAGE_ROW
#undef WHOLE_EVENT
};
enum { JP = 1 << JAPANESE, FR = 1 << FRENCH, DE = 1 << GERMAN, ALL = (1 << LANGUAGES) - 1 };
static const struct { u16 number; u8 in; } whole_events[] = {      /* the languages in which it is read whole */
#define PASSAGE_ROW(...)
#define WHOLE_EVENT(number, in) { number, in },
#include "data/event_texts.inc"
#undef PASSAGE_ROW
#undef WHOLE_EVENT
};

enum { NONE = -1, WAIT_BUTTON = 0x28, WAIT_BYTES = 2, FIRST_TEXT = 0x50 };
static KEEP int telling = NONE;         /* the passage that is being told, */
static KEEP Language telling_in;        /* and in which language */
static KEEP u8 whole_in;                /* the languages in which the event that runs, or one it has called, is another one */

static bool says_nothing(const Told *told) { return told->end != 0 && told->first == told->end; }

static const u8 *place_in(const Told *told, Language l, u16 at)
{
    return data_of_version(l, told->half ? SET_EVENTS_SECOND : SET_EVENTS_FIRST, at);
}

/* Whether `at` lies in what is told, the answers' orders and all; and how far from its start. */
static bool lies_in(const Told *told, Language l, const u8 *at, int *offset)
{
    const u8 *first = place_in(told, l, told->first);

    *offset = (int)((intptr_t)(uintptr_t)at - (intptr_t)(uintptr_t)first);
    return *offset >= 0 && *offset < told->end - told->first;
}

/* The passage that begins at a place of the American events. */
static int passage_at(const u8 *at)
{
    for (int half = 0; half < 2; half++) {
        const u8 *start = data_of_version(ENGLISH, half ? SET_EVENTS_SECOND : SET_EVENTS_FIRST, 0);
        ptrdiff_t place = (intptr_t)(uintptr_t)at - (intptr_t)(uintptr_t)start;
        int low = 0, high = COUNT(passages) - 1;

        while (low <= high) {
            int middle = (low + high) / 2;
            const Told *told = &passages[middle].in[ENGLISH];
            ptrdiff_t apart = told->half != half ? told->half - half : told->first - place;

            if (apart == 0)
                return middle;
            if (apart < 0)
                low = middle + 1;
            else
                high = middle - 1;
        }
    }
    return NONE;
}

void EventLanguageForget(void)
{
    telling = NONE;
    whole_in = 0;
}

const u8 *EventBegin(int number, bool called)
{
    const u8 *own = plus_event(language, number);
    u8 whole = own != NULL ? ALL : 0;

    for (int i = 0; i < COUNT(whole_events) && whole == 0; i++)
        if (whole_events[i].number == number)
            whole = whole_events[i].in;
    telling = NONE;
    whole_in = whole | (called ? whole_in : 0);
    return own != NULL ? own : data_event(whole >> language & 1 ? language : ENGLISH, number);
}

const u8 *EventInLanguage(const u8 *at)
{
    if (telling != NONE) {
        const Passage *p = &passages[telling];
        const Told *told = &p->in[telling_in], *american = &p->in[ENGLISH];
        int offset, told_bytes = told->end - told->first - p->answers;

        if (lies_in(told, telling_in, at, &offset) && offset < told_bytes)
            return at;
        telling = NONE;
        if (offset < told_bytes || offset > told_bytes + p->answers)
            return at;                  /* the event has gone elsewhere */
        at = place_in(american, ENGLISH, (u16)(american->end - p->answers)) + (offset - told_bytes);
        if (p->answers != 0)
            return at;                  /* the order of the answer chosen */
    }
    int next = passage_at(at);

    if (next == NONE || passages[next].in[language].end == 0)
        return at;
    if (says_nothing(&passages[next].in[language]))
        return place_in(&passages[next].in[ENGLISH], ENGLISH, passages[next].in[ENGLISH].end);
    telling = next;
    telling_in = language;
    return place_in(&passages[next].in[language], language, passages[next].in[language].first);
}

/* ---- the same page in another language ---- */

/* The bytes of the text at `at`, up to the order behind it, or to the end of its answers' marks. */
static int text_bytes(const u8 *at, Language l)
{
    enum { ROLL_END = 0x7E, FIRST_RUN = 0x5F, LATER_PAGE = 0x68, LAST_RUN = 0x7E };
    const u8 *from = at;
    u8 before = TEXT_OPEN_WINDOW;

    while (*at >= FIRST_TEXT) {
        u8 code = *at;
        bool order_there = before <= TEXT_NEW_PAGE || before == TEXT_OPEN_MONEY || before == TEXT_CLOSE_MONEY;

        if (code == TEXT_ANSWERS_END)
            return (int)(at + 1 - from);
        if (code == TEXT_STAFF_ROLL)
            while (*at != ROLL_END)
                at++;
        else if ((code >= TEXT_ENEMY_NAME && code <= TEXT_PERSON_NAME) || code == TEXT_COLUMN_WIDE
            || code == TEXT_ANSWER || code == TEXT_COLUMN)
            at++;
        else if (l == JAPANESE && code >= FIRST_RUN && code <= LAST_RUN && !(code == TEXT_PRINT_MONEY && order_there))
            at += (code & (code < LATER_PAGE ? 7 : 3)) + 1;
        before = code;
        at++;
    }
    return (int)(at - from);
}

/* The start of page `number` of a passage, or of its last one. A page is a text up to the wait behind it. */
static const u8 *page(const Passage *p, Language l, int number)
{
    const Told *told = &p->in[l];
    const u8 *at = place_in(told, l, told->first), *end = at + (told->end - told->first - p->answers);
    const u8 *found = at;

    while (at < end) {
        if (*at >= FIRST_TEXT) {
            found = at;
            if (number-- == 0)
                break;
            at += text_bytes(at, l);
        } else {
            at += WAIT_BYTES;
        }
    }
    return found;
}

/* The event stands behind a wait for a button of the passage that is told. */
static bool page_waits(const u8 *at)
{
    int offset;

    if (telling == NONE || g.event_state != EVENT_WAITS_BUTTON)
        return false;

    const Told *told = &passages[telling].in[telling_in];
    return lies_in(told, telling_in, at, &offset) || offset == told->end - told->first;
}

bool EventLanguageCanTurn(const u8 *at, Language to)
{
    int offset;

    if (g.event_state == EVENT_NONE)
        return true;
    if (whole_in >> language & 1 || whole_in >> to & 1)
        return false;
    if (telling == NONE || page_waits(at))
        return true;

    const Told *told = &passages[telling].in[telling_in];
    return !lies_in(told, telling_in, at, &offset) || offset >= told->end - told->first - passages[telling].answers;
}

const u8 *EventPageInOther(const u8 *at, Language to)
{
    int pages = 0;

    if (!page_waits(at) || passages[telling].in[to].end == 0 || says_nothing(&passages[telling].in[to]))
        return NULL;

    const Passage *p = &passages[telling];
    const Told *told = &p->in[telling_in];
    for (const u8 *look = place_in(told, telling_in, told->first); look < at;) {
        if (*look >= FIRST_TEXT) {
            pages++;
            look += text_bytes(look, telling_in);
        } else {
            look += WAIT_BYTES;
        }
    }
    if (pages == 0)
        return NULL;
    telling_in = to;
    return page(p, to, pages - 1);
}
