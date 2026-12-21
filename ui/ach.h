#pragma once
/* Achievements (ach.c): twenty-five, in order of how hard they are. They belong to this Pip: he dies, they are gone with him;
   a new Pip (another `born`) starts with none. Kept in 20 bytes beside the pet (NVS "ach", ach_state). */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    ACH_MEET, ACH_FEED1, ACH_WASH1, ACH_TUMBLE, ACH_FAKE, ACH_XO, ACH_ROFL, ACH_MADEUP, ACH_WEEK, ACH_BERSERK,
    ACH_HICCUP, ACH_STEPS, ACH_FED100, ACH_MONTH, ACH_CHARGED, ACH_BDAY, ACH_NEWYEAR, ACH_FOODS, ACH_DAYS100, ACH_PIPWON,
    ACH_YOUWON, ACH_RARE, ACH_PIPDAY, ACH_CANDLES,
    ACH_MOON, /* the secret one: "???" until got */
    ACH_N
};
#define ACH_FOODS_N 7  /* the everyday foods (the blini of Maslenitsa are a bonus, not needed) */
#define ACH_STEPS_DAY 10000
#define ACH_CHARGED_DAYS 30
#define ACH_LOW_PCT 5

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
void ach_game(bool pip_won); /* a game with him ended: he won, or you did */
void ach_xo_beaten(void);    /* you beat him at noughts and crosses */
void ach_react(const char *name);
void ach_unlock(int i);
uint32_t ach_fresh(void);           /* got and not announced yet: a bit each (ach_ui.c's card) */
void ach_fresh_clear(uint32_t bits); /* announced */
void ach_hush(void);                /* pip_meet_quietly: what the first tick finds he has is no news */
void ach_reset(void);        /* he died: nothing is kept */
void ach_rebase(int64_t d);  /* pip_pet_rebase moved his time: `born` with it */
bool ach_counts(uint32_t born, int *fed, int *pip_won, int *you_won); /* this Pip's meals and games (stats.c's start) */

void ach_debug_all(bool on); /* debug/pipsim: every one got, or none */

const void *ach_state(size_t *size);
bool ach_restore(const void *data, size_t size);
bool ach_changed(void);      /* since the last call: the host saves it */
