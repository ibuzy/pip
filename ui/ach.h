#pragma once
/* Achievements (ach.c): fifty-five, in order of how hard they are. They belong to this Pip: he dies, they are gone with him;
   a new Pip (another `born`) starts with none. Kept in 24 bytes beside the pet (NVS "ach", ach_state). */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    ACH_MEET, ACH_FEED1, ACH_BOOP, ACH_WASH1, ACH_PEEK, ACH_CHASE, ACH_TUMBLE, ACH_SPIRAL, ACH_DRY, ACH_PHOTO,
    ACH_DANCE, ACH_FAKE, ACH_XO, ACH_ROFL, ACH_LULL, ACH_ITCH, ACH_COIN, ACH_MAZE, ACH_MADEUP, ACH_WEEK,
    ACH_UNPLUG, ACH_RHYTHM, ACH_BERSERK, ACH_HICCUP, ACH_SNAKE, ACH_FLIGHT, ACH_MEMORY, ACH_STEPS, ACH_BATHS,
    ACH_FED100, ACH_MONTH, ACH_CHARGED, ACH_BDAY, ACH_NEWYEAR, ACH_HAPPY, ACH_FOODS, ACH_STROKES, ACH_DAYS100, ACH_PIPWON,
    ACH_YOUWON, ACH_REACTION, ACH_TRUST, ACH_HALFYEAR, ACH_RARE, ACH_MILLION, ACH_PIPDAY, ACH_CANDLES, ACH_CALENDAR,
    ACH_SILENT, ACH_OVERFED, ACH_SCRUBBED, ACH_SIXES, ACH_MOON, ACH_NIGHT, ACH_FRIDAY, /* the secret ones: "???" until got */
    ACH_N
};
#define ACH_FOODS_N 7  /* the everyday foods (the blini of Maslenitsa are a bonus, not needed) */
#define ACH_STEPS_DAY 10000
#define ACH_CHARGED_DAYS 30
#define ACH_LOW_PCT 5
#define ACH_COIN_ROW 5       /* heads in a row */
#define ACH_SIX_ROW 3        /* sixes in a row */
#define ACH_SNAKE_LEN 30     /* cells */
#define ACH_FLIGHT_PTS 25
#define ACH_MEMORY_ROUNDS 12
#define ACH_REACTION_MS 50   /* faster than this: a lucky guess more than a reflex (the owner's number) */
#define ACH_HAPPY_LINE 0.9f  /* all six needs over it at once */
#define ACH_TRUST_LINE 0.99f /* full, but for the rounding */
#define ACH_HOLS_N 11        /* the year's holidays: the New Year (0) and pip.c's HOL_* */
#define ACH_NIGHT_H 3        /* a game with him at three in the morning */

const char *ach_name(int i);
const char *ach_desc(int i);
bool ach_got(int i);
bool ach_secret(int i); /* shown as "???" until got */
int ach_count(void);
void ach_progress(int i, int *have, int *need); /* a counted one's way there (need 0: not counted) */

/* what happened (pip.c, apps.c) */
void ach_tick(int64_t born, int age_days, int steps_today, int shown_mood, int rare_mood); /* once a second, a met Pip */
void ach_battery(int pct, bool charging, int age_days);
void ach_fed(int food);     /* 0..: pip.c's FOOD_* */
void ach_washed(void);
void ach_needs(const float *need, int n, float trust); /* once a second: his six needs and his trust, 0..1 */
void ach_holiday(int i);    /* greeted together: 0 the New Year, else pip.c's HOL_* */
void ach_xo_beaten(void);    /* you beat him at noughts and crosses */
void ach_react(const char *name);
void ach_unlock(int i);
uint64_t ach_fresh(void);           /* got and not announced yet: a bit each (ach_ui.c's card) */
void ach_fresh_clear(uint64_t bits); /* announced */
void ach_hush(void);                /* pip_meet_quietly: what the first tick finds he has is no news */
void ach_reset(void);        /* he died: nothing is kept */
void ach_rebase(int64_t d);  /* pip_pet_rebase moved his time: `born` with it */

void ach_debug_all(bool on); /* debug/pipsim: every one got, or none */

const void *ach_state(size_t *size);
bool ach_restore(const void *data, size_t size); /* an older firmware's save too: an update loses nothing */
bool ach_counts(uint32_t born, int *fed, int *pip_won, int *you_won); /* what 1.9.0's save counted for this Pip (stats.c's start) */
bool ach_changed(void);      /* since the last call: the host saves it */
