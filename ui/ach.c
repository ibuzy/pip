/* Achievements: fifty-five, listed from the easiest to the hardest, each a name and a line on how it is got. They are this
   Pip's: when he dies they go with him (ach_reset), and a Pip with another birth time (a new one, a pet save not read)
   starts with none; the last seven are secret ("???" until got). One got shows in the list (Пип > Достижения) with its icon, and
   is announced: ach_unlock queues it (`fresh`, not kept: a power-off before it showed loses only the card) and ach_ui.c
   pops a card up for it when the screen is lit and nothing more important is on top.
   What is kept is packed in 24 bytes (NVS "ach", ach_state): the ones got as bits, the foods tried, the rare faces seen and
   the holidays met as bits and the day of his life the battery last ran under ACH_LOW_PCT. What is counted (meals, baths,
   strokes, games won, steps) is the statistics' (stats.c): ach_tick looks at it once a second. */
#include "ach.h"
#include "pet.h"
#include "moods.h"
#include "stats.h"
#include <string.h>

#define ACH_VER 3
typedef struct { /* fields in their natural places: 24 bytes, no padding */
    uint8_t ver, foods;   /* foods: FOOD_COOKIE..FOOD_BERRY tried, a bit each */
    uint16_t rare;        /* pet_rare_cards seen, a bit each */
    uint32_t born;        /* whose they are: pet_t.born (unix seconds) */
    uint64_t got;         /* ACH_*, a bit each */
    uint16_t low_day;     /* the day of his life the battery was last under ACH_LOW_PCT */
    uint16_t hols;        /* the holidays met, a bit each (ach_holiday) */
    uint32_t spare;
} ach_keep_t;
_Static_assert(sizeof(ach_keep_t) == 24, "ach_keep_t is 24 bytes");
_Static_assert(ACH_N < 64 && PET_RARE_N <= 16 && ACH_FOODS_N <= 8 && ACH_HOLS_N <= 16, "the bits fit");

static ach_keep_t k = {.ver = ACH_VER};
#define ACH_ALL ((UINT64_C(1) << ACH_N) - 1) /* the bits of every achievement */
static bool dirty;
static uint64_t fresh; /* got and not announced yet (ach_ui.c takes them) */
static bool hush;      /* pip_meet_quietly: the first tick's ones (he was met before the run) are not announced */

/* 1.9.0 and 1.9.1 kept twenty-five, in another order and with the meals and games counted here: an update takes every one
   along. The counts go to the statistics, which 1.9.0 did not have (stats_tick, ach_counts) */
typedef struct {
    uint8_t ver, foods;
    uint16_t rare;
    uint32_t got, born;
    uint16_t fed, pip_won, you_won, low_day;
} ach_keep2_t;
_Static_assert(sizeof(ach_keep2_t) == 20, "as 1.9.1 kept it");
static const uint8_t was2[] = { /* what each bit of theirs is now */
    ACH_MEET, ACH_FEED1, ACH_WASH1, ACH_TUMBLE, ACH_FAKE, ACH_XO, ACH_ROFL, ACH_MADEUP, ACH_WEEK, ACH_BERSERK,
    ACH_HICCUP, ACH_STEPS, ACH_FED100, ACH_MONTH, ACH_CHARGED, ACH_BDAY, ACH_NEWYEAR, ACH_FOODS, ACH_DAYS100, ACH_PIPWON,
    ACH_YOUWON, ACH_RARE, ACH_PIPDAY, ACH_CANDLES, ACH_MOON};
static ach_keep2_t old; /* .born 0: none was read */

static const struct { const char *name, *desc; } list[ACH_N] = {
    [ACH_MEET]     = {"Привет, Пип!",      "Пип родился и впервые увидел тебя"},
    [ACH_FEED1]    = {"Первое угощение",   "Накорми Пипа в первый раз"},
    [ACH_BOOP]     = {"Точно в нос",       "Коснись Пипа прямо между глаз"},
    [ACH_WASH1]    = {"Первая ванна",      "Помой Пипа губкой"},
    [ACH_PEEK]     = {"Ку-ку!",            "Положи Пипа лицом вниз и сразу переверни обратно"},
    [ACH_CHASE]    = {"Догонялки",         "Поиграй с Пипом в догонялки пальцем"},
    [ACH_TUMBLE]   = {"Карусель",          "Переверни Пипа четыре раза подряд"},
    [ACH_SPIRAL]   = {"Гипнотизёр",        "Закружи Пипа, рисуя на нём спираль"},
    [ACH_DRY]      = {"Тёплый ветер",      "Высуши мокрого Пипа своим дыханием"},
    [ACH_PHOTO]    = {"Улыбочку!",         "Сделай снимок телефоном с помощью Пипа"},
    [ACH_DANCE]    = {"Потанцуем?",        "Включи музыку, под которую Пип затанцует"},
    [ACH_FAKE]     = {"Попался!",          "Поймай Пипа, когда он притворяется спящим"},
    [ACH_XO]       = {"Хитрый ход",        "Обыграй Пипа в крестики-нолики"},
    [ACH_ROFL]     = {"До слёз",           "Щекочи Пипа, пока он не захохочет до слёз"},
    [ACH_LULL]     = {"Баю-бай",           "Укачай уставшего Пипа, чтобы он уснул"},
    [ACH_ITCH]     = {"Вот тут чешется",   "Найди и почеши место, которое зудит"},
    [ACH_COIN]     = {"Везунчик",          "Выбрось орла пять раз подряд"},
    [ACH_MAZE]     = {"Выход найден",      "Пройди лабиринт"},
    [ACH_MADEUP]   = {"Мир и дружба",      "Помирись с обиженным Пипом, долго гладя его"},
    [ACH_WEEK]     = {"Неделя вместе",     "Пипу исполнилась неделя"},
    [ACH_UNPLUG]   = {"Вовремя",           "Сними Пипа с зарядки между 80 и 95%"},
    [ACH_RHYTHM]   = {"Чувство ритма",     "Повтори за Пипом самый длинный ритм"},
    [ACH_BERSERK]  = {"Последняя капля",   "Доведи Пипа до безумия"},
    [ACH_HICCUP]   = {"Народное средство", "Испугай икающего Пипа, и икота пройдёт"},
    [ACH_SNAKE]    = {"Длинный хвост",     "Отрасти змейку до 30 клеток"},
    [ACH_FLIGHT]   = {"Высший пилотаж",    "Набери 25 очков в Flappy Pip"},
    [ACH_MEMORY]   = {"Отличная память",   "Пройди 12 раундов в «Повтори за мной»"},
    [ACH_STEPS]    = {"Марафонец",         "Пройди с Пипом 10\xC2\xA0" "000 шагов за день"},
    [ACH_BATHS]    = {"Чистюля",           "Помой Пипа 50 раз"},
    [ACH_FED100]   = {"Сытый Пип",         "Накорми Пипа 100 раз"},
    [ACH_MONTH]    = {"Месяц вместе",      "Пипу исполнился месяц"},
    [ACH_CHARGED]  = {"Всегда бодрый",     "Целый месяц заряд не падал ниже 5%"},
    [ACH_BDAY]     = {"С днём рождения!",  "Пип поздравил тебя с днём рождения"},
    [ACH_NEWYEAR]  = {"С Новым годом!",    "Встреть Новый год вместе с Пипом"},
    [ACH_HAPPY]    = {"Полное счастье",    "Подними все шесть потребностей Пипа выше 90%"},
    [ACH_FOODS]    = {"Гурман",            "Пип попробовал все 7 видов еды"},
    [ACH_STROKES]  = {"Тысяча ласк",       "Погладь Пипа 1000 раз"},
    [ACH_DAYS100]  = {"Сто дней",          "Пипу исполнилось 100 дней"},
    [ACH_PIPWON]   = {"Непобедимый",       "Пип обыграл тебя 100 раз"},
    [ACH_YOUWON]   = {"Чемпион",           "Выиграй у Пипа 100 раз"},
    [ACH_REACTION] = {"Быстрее молнии",    "Нажми в «Реакции» быстрее 50 мс"},
    [ACH_TRUST]    = {"Лучшие друзья",     "Заслужи полное доверие Пипа"},
    [ACH_HALFYEAR] = {"Полгода вместе",    "Пипу исполнилось 180 дней"},
    [ACH_RARE]     = {"Коллекционер",      "Заметь все 12 редких эмоций Пипа"},
    [ACH_MILLION]  = {"Миллион шагов",     "Пройди с Пипом миллион шагов"},
    [ACH_PIPDAY]   = {"Именинник",         "Отметь первый день рождения Пипа"},
    [ACH_CANDLES]  = {"Задуй свечи",       "Подуй вместе с Пипом на свечи его торта"},
    [ACH_CALENDAR] = {"Календарь",         "Встреть с Пипом все праздники года"},
    [ACH_SILENT]   = {"Немое кино",        "Выключи на брелоке все звуки"},
    [ACH_OVERFED]  = {"Объедение",         "Закорми сытого Пипа до тошноты"},
    [ACH_SCRUBBED] = {"Чище некуда",       "Мой чистого Пипа, пока он не откажется"},
    [ACH_SIXES]    = {"Три шестёрки",      "Выбрось шестёрку три раза подряд"},
    [ACH_MOON]     = {"Лунатик",           "Застань Пипа, когда он воет на полную луну"},
    [ACH_NIGHT]    = {"Полуночник",        "Поиграй с Пипом в три часа ночи"},
    [ACH_FRIDAY]   = {"Пятница, 13-е",     "Загляни к Пипу в пятницу 13-го"},
};

const char *ach_name(int i) { return i >= 0 && i < ACH_N ? list[i].name : ""; }
const char *ach_desc(int i) { return i >= 0 && i < ACH_N ? list[i].desc : ""; }
bool ach_got(int i) { return i >= 0 && i < ACH_N && (k.got >> i & 1); }
bool ach_secret(int i) { return i >= ACH_SILENT && i < ACH_N; }
int ach_count(void) { return __builtin_popcountll(k.got); }

void ach_unlock(int i)
{
    if (i < 0 || i >= ACH_N || ach_got(i)) return;
    k.got |= UINT64_C(1) << i, fresh |= UINT64_C(1) << i, dirty = true;
}

uint64_t ach_fresh(void) { return fresh; }
void ach_fresh_clear(uint64_t bits) { fresh &= ~bits; }
void ach_hush(void) { hush = true; }

/* the ones that are a count of the statistics' */
static const struct { uint8_t ach, stat; uint32_t need; } counted[] = {
    {ACH_FED100, ST_FED, 100}, {ACH_BATHS, ST_BATHS, 50}, {ACH_STROKES, ST_STROKES, 1000}, {ACH_PIPWON, ST_PIP_WON, 100},
    {ACH_YOUWON, ST_YOU_WON, 100}, {ACH_MILLION, ST_STEPS, 1000000},
};

static int bits(uint32_t v) { return __builtin_popcount(v); }

void ach_progress(int i, int *have, int *need)
{
    int h = 0, n = 0;
    switch (i) {
    case ACH_FOODS: h = bits(k.foods), n = ACH_FOODS_N; break;
    case ACH_RARE: h = bits(k.rare), n = PET_RARE_N; break;
    case ACH_CALENDAR: h = bits(k.hols), n = ACH_HOLS_N; break;
    default:
        for (unsigned c = 0; c < sizeof counted / sizeof *counted; c++)
            if (counted[c].ach == i) n = (int)counted[c].need, h = stats_get(counted[c].stat) < counted[c].need ? (int)stats_get(counted[c].stat) : n;
    }
    *have = h < n ? h : n, *need = n;
}

void ach_reset(void)
{
    if (!k.got && !k.born && !k.foods && !k.rare && !k.hols) return;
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
    if (age >= 180) ach_unlock(ACH_HALFYEAR);
    for (unsigned c = 0; c < sizeof counted / sizeof *counted; c++)
        if (stats_get(counted[c].stat) >= counted[c].need) ach_unlock(counted[c].ach);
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
    ach_unlock(ACH_FEED1);
    if (food >= 0 && food < ACH_FOODS_N && !(k.foods >> food & 1)) k.foods |= (uint8_t)(1u << food), dirty = true;
    if (bits(k.foods) >= ACH_FOODS_N) ach_unlock(ACH_FOODS);
}

void ach_washed(void) { ach_unlock(ACH_WASH1); }

void ach_needs(const float *need, int n, float trust)
{
    if (trust >= ACH_TRUST_LINE) ach_unlock(ACH_TRUST);
    for (int i = 0; i < n; i++)
        if (need[i] <= ACH_HAPPY_LINE) return;
    ach_unlock(ACH_HAPPY);
}

void ach_holiday(int i)
{
    if (i < 0 || i >= ACH_HOLS_N || k.hols >> i & 1) return;
    k.hols |= (uint16_t)(1u << i), dirty = true;
    if (bits(k.hols) >= ACH_HOLS_N) ach_unlock(ACH_CALENDAR);
}

void ach_xo_beaten(void) { ach_unlock(ACH_XO); }

void ach_react(const char *name)
{
    if (!name) return;
    if (!strcmp(name, "made up")) ach_unlock(ACH_MADEUP);
    else if (!strcmp(name, "boop")) ach_unlock(ACH_BOOP);
    else if (!strcmp(name, "itch: there")) ach_unlock(ACH_ITCH);
    else if (!strcmp(name, "hiccups gone")) ach_unlock(ACH_HICCUP);
    else if (!strcmp(name, "tumbling")) ach_unlock(ACH_TUMBLE);
    else if (!strcmp(name, "new year tree") || !strcmp(name, "wreath")) ach_unlock(ACH_NEWYEAR);
}

void ach_rebase(int64_t d)
{
    if (old.born) old.born = (uint32_t)((int64_t)old.born + d);
    if (k.born) k.born = (uint32_t)((int64_t)k.born + d), dirty = true;
}

void ach_debug_all(bool on) { k.got = on ? ACH_ALL : 0, dirty = true; }

const void *ach_state(size_t *size) { *size = sizeof k; return &k; }

static bool restore2(const void *data)
{
    memcpy(&old, data, sizeof old);
    ach_keep_t n = {.ver = ACH_VER, .foods = old.foods, .rare = old.rare, .born = old.born, .low_day = old.low_day};
    for (unsigned i = 0; i < sizeof was2; i++)
        if (old.got >> i & 1) n.got |= UINT64_C(1) << was2[i];
    if (n.got >> ACH_NEWYEAR & 1) n.hols = 1; /* the New Year is the calendar's first (bit 0) */
    k = n, fresh = 0, dirty = true; /* kept the new way from now on */
    return true;
}

bool ach_counts(uint32_t born, int *fed, int *pip_won, int *you_won)
{
    if (!born || old.born != born) return false;
    *fed = old.fed, *pip_won = old.pip_won, *you_won = old.you_won;
    return true;
}

bool ach_restore(const void *data, size_t size)
{
    if (size == sizeof(ach_keep2_t) && *(const uint8_t *)data == 2) return restore2(data);
    if (size != sizeof k || ((const ach_keep_t *)data)->ver != ACH_VER) return false; /* another layout: none got */
    memcpy(&k, data, sizeof k), fresh = 0;
    k.got &= ACH_ALL;
    return true;
}

bool ach_changed(void) { bool d = dirty; dirty = false; return d; }
