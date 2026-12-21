/* Achievements: twenty-five, listed from the easiest to the hardest, each a name and a line on how it is got. They are this
   Pip's: when he dies they go with him (ach_reset), and a Pip with another birth time (a new one, a pet save not read)
   starts with none; the last is a secret ("???" until got). One got shows in the list (Пип > Достижения) with its icon, and
   is announced: ach_unlock queues it (`fresh`, not kept: a power-off before it showed loses only the card) and ach_ui.c
   pops a card up for it when the screen is lit and nothing more important is on top.
   What is kept is packed in 20 bytes (NVS "ach", ach_state): the ones got as bits, the foods tried and the rare faces
   seen as bits, three counters and the day of his life the battery last ran under ACH_LOW_PCT. */
#include "ach.h"
#include "pet.h"
#include "moods.h"
#include <string.h>

#define ACH_VER 2
typedef struct { /* fields in their natural places: 20 bytes, no padding */
    uint8_t ver, foods;   /* foods: FOOD_COOKIE..FOOD_BERRY tried, a bit each */
    uint16_t rare;        /* pet_rare_cards seen, a bit each */
    uint32_t got;         /* ACH_*, a bit each */
    uint32_t born;        /* whose they are: pet_t.born (unix seconds) */
    uint16_t fed, pip_won, you_won, low_day; /* low_day: the day of his life the battery was last under ACH_LOW_PCT */
} ach_keep_t;
_Static_assert(sizeof(ach_keep_t) == 20, "ach_keep_t is 20 bytes");
_Static_assert(ACH_N <= 32 && PET_RARE_N <= 16 && ACH_FOODS_N <= 8, "the bits fit");

static ach_keep_t k = {.ver = ACH_VER};
#define ACH_ALL (ACH_N >= 32 ? 0xFFFFFFFFu : (1u << ACH_N) - 1) /* the bits of every achievement */
static bool dirty;
static uint32_t fresh; /* got and not announced yet (ach_ui.c takes them) */
static bool hush;      /* pip_meet_quietly: the first tick's ones (he was met before the run) are not announced */

static const struct { const char *name, *desc; } list[ACH_N] = {
    [ACH_MEET]    = {"Привет, Пип!",     "Пип родился и впервые увидел тебя"},
    [ACH_FEED1]   = {"Первое угощение",  "Накорми Пипа в первый раз"},
    [ACH_WASH1]   = {"Первая ванна",     "Помой Пипа губкой"},
    [ACH_TUMBLE]  = {"Карусель",         "Переверни Пипа четыре раза подряд"},
    [ACH_FAKE]    = {"Попался!",         "Поймай Пипа, когда он притворяется спящим"},
    [ACH_XO]      = {"Хитрый ход",       "Обыграй Пипа в крестики-нолики"},
    [ACH_ROFL]    = {"До слёз",          "Щекочи Пипа, пока он не захохочет до слёз"},
    [ACH_MADEUP]  = {"Мир и дружба",     "Помирись с обиженным Пипом, долго гладя его"},
    [ACH_WEEK]    = {"Неделя вместе",    "Пипу исполнилась неделя"},
    [ACH_BERSERK] = {"Последняя капля",  "Доведи Пипа до безумия"},
    [ACH_HICCUP]  = {"Народное средство", "Испугай икающего Пипа, и икота пройдёт"},
    [ACH_STEPS]   = {"Марафонец",        "Пройди с Пипом 10\xC2\xA0" "000 шагов за день"},
    [ACH_FED100]  = {"Сытый Пип",        "Накорми Пипа 100 раз"},
    [ACH_MONTH]   = {"Месяц вместе",     "Пипу исполнился месяц"},
    [ACH_CHARGED] = {"Всегда бодрый",    "Целый месяц заряд не падал ниже 5%"},
    [ACH_BDAY]    = {"С днём рождения!", "Пип поздравил тебя с днём рождения"},
    [ACH_NEWYEAR] = {"С Новым годом!",   "Встреть Новый год вместе с Пипом"},
    [ACH_FOODS]   = {"Гурман",           "Пип попробовал все 7 видов еды"},
    [ACH_DAYS100] = {"Сто дней",         "Пипу исполнилось 100 дней"},
    [ACH_PIPWON]  = {"Непобедимый",      "Пип обыграл тебя 100 раз"},
    [ACH_YOUWON]  = {"Чемпион",          "Выиграй у Пипа 100 раз"},
    [ACH_RARE]    = {"Коллекционер",     "Заметь все 12 редких эмоций Пипа"},
    [ACH_PIPDAY]  = {"Именинник",        "Отметь первый день рождения Пипа"},
    [ACH_CANDLES] = {"Задуй свечи",      "Подуй вместе с Пипом на свечи его торта"},
    [ACH_MOON]    = {"Лунатик",          "Застань Пипа, когда он воет на полную луну"},
};

const char *ach_name(int i) { return i >= 0 && i < ACH_N ? list[i].name : ""; }
const char *ach_desc(int i) { return i >= 0 && i < ACH_N ? list[i].desc : ""; }
bool ach_got(int i) { return i >= 0 && i < ACH_N && (k.got >> i & 1); }
bool ach_secret(int i) { return i == ACH_MOON; }
int ach_count(void) { return __builtin_popcount(k.got); }

void ach_unlock(int i)
{
    if (i < 0 || i >= ACH_N || ach_got(i)) return;
    k.got |= 1u << i, fresh |= 1u << i, dirty = true;
}

uint32_t ach_fresh(void) { return fresh; }
void ach_fresh_clear(uint32_t bits) { fresh &= ~bits; }
void ach_hush(void) { hush = true; }

static int bits(uint32_t v) { return __builtin_popcount(v); }

void ach_progress(int i, int *have, int *need)
{
    int h = 0, n = 0;
    switch (i) {
    case ACH_FED100: h = k.fed, n = 100; break;
    case ACH_PIPWON: h = k.pip_won, n = 100; break;
    case ACH_YOUWON: h = k.you_won, n = 100; break;
    case ACH_FOODS: h = bits(k.foods), n = ACH_FOODS_N; break;
    case ACH_RARE: h = bits(k.rare), n = PET_RARE_N; break;
    }
    *have = h < n ? h : n, *need = n;
}

static void inc(uint16_t *c) { if (*c < 0xFFFF) (*c)++; dirty = true; }

void ach_reset(void)
{
    if (!k.got && !k.born && !k.fed && !k.foods && !k.rare && !k.pip_won && !k.you_won) return;
    memset(&k, 0, sizeof k), k.ver = ACH_VER, dirty = true, fresh = 0;
}

void ach_tick(int64_t born, int age, int steps, int shown, int rare_mood)
{
    uint32_t b = (uint32_t)born;
    if (k.born != b) { /* another Pip than these were for: a fresh start (none claimed yet: what came before this tick
                          is his), the battery's month from today */
        if (k.born) memset(&k, 0, sizeof k), k.ver = ACH_VER, fresh = 0;
        k.born = b, k.low_day = (uint16_t)(age > 0 ? age : 1), dirty = true;
    }
    if (k.got == ACH_ALL) return; /* every one got: nothing left to look at (another Pip is still told apart above) */
    ach_unlock(ACH_MEET);
    if (age >= 7) ach_unlock(ACH_WEEK);
    if (age >= 30) ach_unlock(ACH_MONTH);
    if (age >= 100) ach_unlock(ACH_DAYS100);
    if (steps >= ACH_STEPS_DAY) ach_unlock(ACH_STEPS);
    if (age - k.low_day >= ACH_CHARGED_DAYS) ach_unlock(ACH_CHARGED);
    if (shown == PIP_BERSERK) ach_unlock(ACH_BERSERK);
    if (shown == PIP_ROFL) ach_unlock(ACH_ROFL);
    if (shown == PIP_MOONSTRUCK) ach_unlock(ACH_MOON);
    if (shown == PIP_PIPDAY && age > 1) ach_unlock(ACH_PIPDAY);
    if (rare_mood != PET_NO_MOOD && shown == rare_mood) /* a rare face seen: today's card, on his face */
        for (int i = 0; i < PET_RARE_N; i++)
            if (pet_rare_cards[i] == rare_mood && !(k.rare >> i & 1)) {
                k.rare |= (uint16_t)(1u << i), dirty = true;
                if (bits(k.rare) >= PET_RARE_N) ach_unlock(ACH_RARE);
            }
    if (hush) hush = false, fresh = 0; /* met quietly (pipsim): what he had at the start is no news */
}

void ach_battery(int pct, bool charging, int age)
{
    if (pct < 0 || charging || pct >= ACH_LOW_PCT || !k.born || age <= 0 || k.low_day == age) return;
    k.low_day = (uint16_t)age, dirty = true; /* ran low today: the month starts over */
}

void ach_fed(int food)
{
    inc(&k.fed);
    ach_unlock(ACH_FEED1);
    if (k.fed >= 100) ach_unlock(ACH_FED100);
    if (food >= 0 && food < ACH_FOODS_N && !(k.foods >> food & 1)) k.foods |= (uint8_t)(1u << food), dirty = true;
    if (bits(k.foods) >= ACH_FOODS_N) ach_unlock(ACH_FOODS);
}

void ach_washed(void) { ach_unlock(ACH_WASH1); }

void ach_game(bool pip_won)
{
    inc(pip_won ? &k.pip_won : &k.you_won);
    if (k.pip_won >= 100) ach_unlock(ACH_PIPWON);
    if (k.you_won >= 100) ach_unlock(ACH_YOUWON);
}

void ach_xo_beaten(void) { ach_unlock(ACH_XO); }

void ach_react(const char *name)
{
    if (!name) return;
    if (!strcmp(name, "made up")) ach_unlock(ACH_MADEUP);
    else if (!strcmp(name, "hiccups gone")) ach_unlock(ACH_HICCUP);
    else if (!strcmp(name, "tumbling")) ach_unlock(ACH_TUMBLE);
    else if (!strcmp(name, "new year tree") || !strcmp(name, "wreath")) ach_unlock(ACH_NEWYEAR);
}

bool ach_counts(uint32_t born, int *fed, int *pip_won, int *you_won)
{
    if (!born || k.born != born) return false;
    *fed = k.fed, *pip_won = k.pip_won, *you_won = k.you_won;
    return true;
}

void ach_rebase(int64_t d) { if (k.born) k.born = (uint32_t)((int64_t)k.born + d), dirty = true; }

void ach_debug_all(bool on) { k.got = on ? ACH_ALL : 0, dirty = true; }

const void *ach_state(size_t *size) { *size = sizeof k; return &k; }

bool ach_restore(const void *data, size_t size)
{
    if (size != sizeof k || ((const ach_keep_t *)data)->ver != ACH_VER) return false; /* another layout: none got */
    memcpy(&k, data, sizeof k), fresh = 0;
    if (k.got >> ACH_N) k.got &= (1u << ACH_N) - 1;
    return true;
}

bool ach_changed(void) { bool d = dirty; dirty = false; return d; }
