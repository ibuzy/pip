#pragma once
/* Statistics (stats.c): what this Pip has lived through with you - counts and the games' records. They are his: he dies,
   they go with him (stats_reset); a Pip of another `born` starts from nothing. Kept beside the pet (NVS "stats",
   stats_state), saved with him (not on every tap: flash wears). */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { /* counts */
    ST_TAPS,     /* taps on the glass over his face */
    ST_KEYS,     /* presses of either key, anywhere */
    ST_STROKES,  /* touches that stroked him */
    ST_TICKLES,  /* tickles */
    ST_FED,      /* meals */
    ST_BATHS,
    ST_SLEEPS,   /* times he fell asleep */
    ST_PIP_WON,  /* games with him he won */
    ST_YOU_WON,  /* and you did */
    ST_STEPS,    /* steps over his whole life */
    ST_STEPS_DAY, /* the most in a day */
    ST_N
};
enum { REC_BALL, REC_SNAKE, REC_REPEAT, REC_FLIGHT, REC_REACTION, REC_N }; /* records; the reaction's in ms, lower is better */

void stats_add(int which);
uint32_t stats_get(int which);
int stats_best(int rec);              /* 0: none yet */
bool stats_beat(int rec, int score);  /* a score: true (and kept) when it is a new record */
void stats_tick(int64_t born, int steps_today, bool asleep); /* once a second, a met Pip (before ach_tick, which reads the counts) */
void stats_reset(void);               /* he died */
void stats_rebase(int64_t d);         /* pip_pet_rebase moved his time */

const void *stats_state(size_t *size);
bool stats_restore(const void *data, size_t size);
bool stats_changed(void);             /* since the last call: the host saves it with the pet */
