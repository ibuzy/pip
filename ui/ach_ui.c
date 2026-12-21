/* The achievements' faces: their icons and the card that pops up when one is got.

   An icon is one object drawing two A8 masks from flash (badge_art.c, tools/badges.py) in two inks: the theme's plate (a
   medal in Стандартная, a tile of cells in Ретро, a scalloped rosette in Барби) and the picture on it. Not got: the same in
   greys with a small padlock in its corner; a secret one shows a "?" until got. No RAM but the object.

   The card: ach_unlock queues what is got (ach_fresh); a timer here shows it once the screen is lit and nothing more
   important is on top - not over a call, the pairing, a notification's banner, "Время вышло", "Новая версия", the
   setup or update screen, a dead or unborn Pip, his birth. A dark screen is not lit for it: it waits for the next lit one.
   It slides down from the top with a little overshoot: the icon big, "Достижение" and its name beside it; it rings the
   achievement's two bells (VOICE_POINT, the interface's level), stays CARD_MS and slides back up; a tap puts it away
   sooner. Several in the queue come one after another, CARD_GAP_MS apart; CARD_MANY or more at once (the first boot after
   an update finds his age and the meeting at once) are one card: "Новые достижения", their icons in a row. */
#include "ach_ui.h"
#include "ach.h"
#include "theme.h"
#include "shell.h"
#include "phone.h"
#include "pip.h"
#include "voice.h"
#include <stdio.h>
#include <string.h>

#define SCR 466
#define CARD_W 300
#define CARD_Y 58       /* its top once down: the round glass leaves the corners alone (the banner's 60) */
#define CARD_PAD 12
#define CARD_MS 3200    /* how long it stays down */
#define CARD_GAP_MS 500 /* between two cards */
#define CARD_MANY 3     /* this many at once: one card for them all */
#define CARD_ICONS 4    /* icons in that card's row at most ("+N" after them) */

/* ---------------- the icon ---------------- */
int badge_px(bool big) { return badge_art[theme_index()][big].plate.header.w; }

static void inks(bool on, uint32_t *plate, uint32_t *pic, uint32_t *lock)
{
    switch (theme_index()) {
    case TH_DIAG: *plate = on ? th->text : th_off(), *pic = on ? th->bg : th_mute(), *lock = th->dim; break;
    case TH_BARBIE: *plate = on ? th->accent : th->faint, *pic = on ? th->text : 0x986080, *lock = 0xB880A0; break;
    default: *plate = on ? th->accent : 0x303030, *pic = on ? th->bg : 0x808080, *lock = 0xA0A0A0; break; /* greys in 8s: no green tint */
    }
}

static void mask(lv_layer_t *l, const lv_image_dsc_t *img, int x, int y, uint32_t color)
{
    lv_draw_image_dsc_t d;
    lv_draw_image_dsc_init(&d);
    d.src = img, d.recolor = lv_color_hex(color), d.recolor_opa = LV_OPA_COVER;
    lv_area_t a = {x, y, x + (int)img->header.w - 1, y + (int)img->header.h - 1};
    lv_draw_image(l, &d, &a);
}

static void badge_draw(lv_event_t *e)
{
    lv_obj_t *o = lv_event_get_target(e);
    lv_layer_t *l = lv_event_get_layer(e);
    int v = (int)(intptr_t)lv_obj_get_user_data(o), i = v & 0xFF, t = theme_index();
    bool big = v >> 8 & 1, on = v >> 9 & 1; /* as it was when the screen was built, with the row's plate */
    const badge_set_t *b = &badge_art[t][big];
    lv_area_t c;
    lv_obj_get_coords(o, &c);
    uint32_t plate, pic, lock;
    inks(on, &plate, &pic, &lock);
    mask(l, &b->plate, c.x1, c.y1, plate);
    mask(l, &b->pic[!on && ach_secret(i) ? BADGE_SECRET : i], c.x1, c.y1, pic);
    if (on) return;
    const lv_image_dsc_t *k = &badge_lock[t]; /* the padlock in the bottom right corner, on a ring of the background */
    int n = (int)b->plate.header.w, kn = (int)k->header.w, x = c.x1 + n - kn + 3, y = c.y1 + n - kn + 3;
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = lv_color_hex(th->bg), d.radius = t == TH_DIAG ? 0 : LV_RADIUS_CIRCLE;
    lv_area_t a = {x - 3, y - 3, x + kn + 2, y + kn + 2};
    lv_draw_rect(l, &d, &a);
    mask(l, k, x, y, lock);
}

lv_obj_t *ach_badge(lv_obj_t *parent, int i, int x, int y, bool big)
{
    lv_obj_t *o = lv_obj_create(parent);
    lv_obj_remove_style_all(o);
    int n = badge_px(big);
    lv_obj_set_size(o, n, n);
    lv_obj_set_pos(o, x, y);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_user_data(o, (void *)(intptr_t)(i | big << 8 | ach_got(i) << 9));
    lv_obj_add_event_cb(o, badge_draw, LV_EVENT_DRAW_MAIN, NULL);
    return o;
}

/* ---------------- the card ---------------- */
static struct {
    lv_obj_t *card;   /* down, or on its way */
    lv_timer_t *watch;
    uint32_t up_at, gone_at;
    bool leaving;
    char what[8];     /* pipsim's status */
} cd = {.what = "-"};

const char *ach_ui_card(void) { return cd.card && !cd.leaving ? cd.what : "-"; }

static bool may_show(void) /* nothing more important on top, and someone to see it */
{
    return pip_display_on() && !shell_in_setup() && !shell_is_updating() && !pip_dead() && !pip_unmet() && !phone_where() && !apps_alert_on() &&
           !apps_notice_on() && strcmp(shell_where(), "?");
}

static void y_exec(void *o, int32_t v) { lv_obj_set_y(o, v); }
static void gone(lv_anim_t *a)
{
    lv_obj_delete(a->var);
    if (a->var == cd.card) cd.card = NULL, cd.leaving = false, cd.gone_at = lv_tick_get();
}

static void card_hide(bool now)
{
    if (!cd.card || cd.leaving) return;
    if (now) { /* something more important came: away at once */
        lv_anim_delete(cd.card, y_exec);
        lv_obj_delete(cd.card), cd.card = NULL, cd.gone_at = lv_tick_get(), pip_glance(0, 0, 0);
        return;
    }
    cd.leaving = true, pip_glance(0, 0, 0); /* his eyes back up as it goes */
    lv_obj_remove_flag(cd.card, LV_OBJ_FLAG_CLICKABLE);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, cd.card);
    lv_anim_set_exec_cb(&a, y_exec);
    lv_anim_set_values(&a, lv_obj_get_y(cd.card), -lv_obj_get_height(cd.card) - 6);
    lv_anim_set_duration(&a, 240);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in);
    lv_anim_set_completed_cb(&a, gone);
    lv_anim_start(&a);
}

static void card_tap(lv_event_t *e) { (void)e; card_hide(false); }

static lv_obj_t *line(lv_obj_t *p, const lv_font_t *f, uint32_t color, const char *text, int x, int y, int w, bool wrap)
{
    lv_obj_t *l = th_text_at(p, f, color, text, x, y);
    lv_obj_set_width(l, w);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_LEFT, 0);
    lv_label_set_long_mode(l, wrap ? LV_LABEL_LONG_WRAP : LV_LABEL_LONG_DOT);
    if (!wrap) lv_obj_set_height(l, lv_font_get_line_height(f)); /* one line, cut with "..." */
    return l;
}

_Static_assert(BADGE_SECRET == ACH_N && BADGE_LOCK == ACH_N + 1 && BADGE_PICS == ACH_N + 2, "tools/badges.py draws one each");
static void card_show(uint64_t bits)
{
    int n = __builtin_popcountll(bits), t = theme_index();
    bool many = n >= CARD_MANY;
    const lv_font_t *f_head = th->tiny_bold ? th->tiny_bold : th->small, *f_name = th->button ? th->button : th->small;
    int hh = lv_font_get_line_height(f_head), hn = lv_font_get_line_height(f_name), big = badge_px(true), small = badge_px(false);
    int radius = t == TH_BARBIE ? 24 : 0; /* Стандартная and Ретро have square corners everywhere */
    lv_obj_t *c = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(c);
    lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(c, lv_color_hex(t == TH_DIAG ? th->bg : th->panel), 0);
    lv_obj_set_style_radius(c, radius, 0);
    lv_obj_set_style_border_width(c, 2, 0);
    lv_obj_set_style_border_color(c, lv_color_hex(t == TH_DIAG ? th->text : t == TH_BARBIE ? th->accent : th->faint), 0);
    lv_obj_remove_flag(c, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(c, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(c, card_tap, LV_EVENT_CLICKED, NULL);
    int h;
    if (!many) { /* one: its icon big on the left, the words beside it */
        int i = __builtin_ctzll(bits), x = CARD_PAD + big + 12, w = CARD_W - x - CARD_PAD;
        lv_obj_t *nm = line(c, f_name, th->text, ach_name(i), x, 0, w, true);
        lv_obj_update_layout(nm);
        int lines = lv_obj_get_height(nm) / hn;
        if (lines > 2) lv_obj_set_height(nm, 2 * hn), lv_label_set_long_mode(nm, LV_LABEL_LONG_DOT), lines = 2;
        int words = hh + 2 + lines * hn, inner = words > big ? words : big;
        h = CARD_PAD * 2 + inner;
        int y = CARD_PAD + (inner - words) / 2 - 2; /* the border takes 2 px */
        line(c, f_head, t == TH_DIAG ? th->dim : th->accent == th->text ? th->dim : th->accent, th_label("Достижение"), x, y, w, false);
        lv_obj_set_y(nm, y + hh + 2);
        ach_badge(c, i, CARD_PAD - 2, CARD_PAD - 2 + (inner - big) / 2, true);
        snprintf(cd.what, sizeof cd.what, "%d", i);
    } else { /* several: one card, their icons in a row */
        char t2[48];
        snprintf(t2, sizeof t2, "%s: %d", th_label("Новые достижения"), n);
        int y = CARD_PAD - 2;
        lv_obj_t *hd = line(c, f_name, th->text, t2, 0, y, CARD_W - 2 * CARD_PAD, false);
        lv_obj_set_style_text_align(hd, LV_TEXT_ALIGN_CENTER, 0), lv_obj_set_x(hd, CARD_PAD - 2);
        y += hn + 8;
        int shown = n > CARD_ICONS ? CARD_ICONS : n, more = n - shown, gap = 10;
        int row = shown * small + (shown - 1) * gap + (more ? gap + 44 : 0), x = (CARD_W - 4 - row) / 2;
        uint64_t left = bits;
        for (int k = 0; k < shown; k++) { /* the hardest ones: the list's order is easiest first */
            int i = 63 - __builtin_clzll(left);
            left &= ~(UINT64_C(1) << i);
            ach_badge(c, i, x, y, false), x += small + gap;
        }
        if (more) {
            char m[8];
            snprintf(m, sizeof m, "+%d", more);
            lv_obj_t *l = line(c, f_name, th->dim, m, x, y + (small - hn) / 2, 44, false);
            (void)l;
        }
        h = y + small + CARD_PAD;
        snprintf(cd.what, sizeof cd.what, "+%d", n);
    }
    lv_obj_set_size(c, CARD_W, h);
    lv_obj_set_pos(c, (SCR - CARD_W) / 2, -h - 6);
    lv_anim_t a; /* down from above the glass, a little past its place and back */
    lv_anim_init(&a);
    lv_anim_set_var(&a, c);
    lv_anim_set_exec_cb(&a, y_exec);
    lv_anim_set_values(&a, -h - 6, CARD_Y);
    lv_anim_set_duration(&a, 420);
    lv_anim_set_path_cb(&a, lv_anim_path_overshoot);
    lv_anim_start(&a);
    cd.card = c, cd.leaving = false, cd.up_at = lv_tick_get();
    ach_fresh_clear(bits);
    voice_app(VOICE_POINT); /* an achievement's "ding-ding" */
    pip_glance(SCR / 2, 330, (CARD_MS + 400) / 1000.0f); /* on his face he lowers his eyes and makes room, as for a banner */
}

static void watch(lv_timer_t *tm)
{
    (void)tm;
    bool ok = may_show();
    if (cd.card) {
        if (!ok) card_hide(true);
        else if (!cd.leaving && lv_tick_elaps(cd.up_at) >= CARD_MS) card_hide(false);
        return;
    }
    uint64_t bits = ach_fresh();
    if (!bits || !ok || lv_tick_elaps(cd.gone_at) < CARD_GAP_MS) return;
    if (__builtin_popcountll(bits) < CARD_MANY) bits &= ~(bits - 1); /* the easiest first, one at a time */
    card_show(bits);
}

void ach_ui_start(void)
{
    if (!cd.watch) cd.watch = lv_timer_create(watch, 200, NULL);
    cd.gone_at = lv_tick_get() - CARD_GAP_MS;
}
