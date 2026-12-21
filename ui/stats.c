/* Statistics: what this Pip has lived through with you, shown in Пип > Статистика. Counts (taps, keys, strokes, tickles,
   meals, baths, sleeps, games won by each, steps over his life and the most in a day) and the records of the games played
   for a score (the ball, the snake, "Повтори за мной", Flappy Pip, "Реакция": a record lasts his life, not a power-on).
   His, as the achievements are: he dies, they are gone (stats_reset); another `born` starts from nothing. The first tick
   of a Pip met before they were counted takes the meals and games from the achievements' counters (ach_counts), so the
   two never disagree. Kept in 68 bytes (NVS "stats"), saved with the pet: a tap is no reason to write the flash. */
#include "stats.h"
#include "ach.h"
#include <string.h>

#define STATS_VER 1
typedef struct { /* natural places, no padding: 68 bytes */
    uint8_t ver, asleep;  /* asleep: as the last tick saw him (a sleep counts as it starts) */
    uint16_t spare;
    uint32_t born;        /* whose they are: pet_t.born */
    uint32_t steps_seen;  /* today's steps as the last tick saw them: the rest of the walk adds to ST_STEPS */
    uint32_t n[ST_N];
    uint16_t rec[REC_N + 1]; /* + 1: an even count */
} stats_keep_t;
_Static_assert(sizeof(stats_keep_t) == 68, "stats_keep_t is 68 bytes");

static stats_keep_t k = {.ver = STATS_VER};
static bool dirty;

void stats_add(int which)
{
    if (which < 0 || which >= ST_N || k.n[which] == UINT32_MAX) return;
    k.n[which]++, dirty = true;
}

uint32_t stats_get(int which) { return which >= 0 && which < ST_N ? k.n[which] : 0; }

int stats_best(int rec) { return rec >= 0 && rec < REC_N ? k.rec[rec] : 0; }

bool stats_beat(int rec, int score)
{
    if (rec < 0 || rec >= REC_N || score <= 0) return false;
    if (score > 0xFFFF) score = 0xFFFF;
    bool better = rec == REC_REACTION ? !k.rec[rec] || score < k.rec[rec] : score > k.rec[rec];
    if (better) k.rec[rec] = (uint16_t)score, dirty = true;
    return better;
}

void stats_tick(int64_t born, int steps, bool asleep)
{
    uint32_t b = (uint32_t)born;
    if (k.born != b) { /* another Pip than these were for: from nothing (none claimed yet: what came before is his) */
        if (k.born) memset(&k, 0, sizeof k), k.ver = STATS_VER;
        k.born = b, k.asleep = asleep, dirty = true;
        int fed, pw, yw; /* his meals and games before the statistics counted them: the achievements did */
        if (ach_counts(b, &fed, &pw, &yw)) {
            if (k.n[ST_FED] < (uint32_t)fed) k.n[ST_FED] = (uint32_t)fed;
            if (k.n[ST_PIP_WON] < (uint32_t)pw) k.n[ST_PIP_WON] = (uint32_t)pw;
            if (k.n[ST_YOU_WON] < (uint32_t)yw) k.n[ST_YOU_WON] = (uint32_t)yw;
        }
    }
    uint32_t s = steps > 0 ? (uint32_t)steps : 0;
    if (s < k.steps_seen) k.steps_seen = 0; /* a new day: today's count started over */
    if (s > k.steps_seen) {
        k.n[ST_STEPS] += s - k.steps_seen, k.steps_seen = s, dirty = true;
        if (s > k.n[ST_STEPS_DAY]) k.n[ST_STEPS_DAY] = s;
    }
    if (asleep != (bool)k.asleep) {
        if (asleep) stats_add(ST_SLEEPS);
        k.asleep = asleep, dirty = true;
    }
}

void stats_reset(void)
{
    stats_keep_t z = {.ver = STATS_VER};
    if (!memcmp(&k, &z, sizeof k)) return;
    k = z, dirty = true;
}

void stats_rebase(int64_t d) { if (k.born) k.born = (uint32_t)((int64_t)k.born + d), dirty = true; }

const void *stats_state(size_t *size) { *size = sizeof k; return &k; }

bool stats_restore(const void *data, size_t size)
{
    if (size != sizeof k || ((const stats_keep_t *)data)->ver != STATS_VER) return false; /* another layout: from nothing */
    memcpy(&k, data, sizeof k);
    return true;
}

bool stats_changed(void) { bool d = dirty; dirty = false; return d; }
