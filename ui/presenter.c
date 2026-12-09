/* Утилиты > Презентер: the keychain as a computer's mouse and slide clicker over Bluetooth (phone.h phone_on_pc).
   Turned (the gyro) the cursor goes that way - whichever way he is held: flat with his top edge to the screen, or
   upright with the glass toward you; a finger drawn on the glass moves it too, a tap on the left half is the left
   button, on the right half the right one. The top key is the next slide (the right arrow), the bottom one the
   previous (the left arrow) - held back BACK_MS so that two quick presses, the shell's way home, send nothing.
   A phone gets none of it (the host lets only a computer be the mouse): "только для компьютера". */
#include "phone.h"
#include "pip.h"
#include "shell.h"
#include "theme.h"
#include "voice.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCR 466
#define PR_SEND_MS 15     /* a mouse report at most this often (the link's quick pace is 7.5..15 ms) */
#define PR_GAIN 14.0f     /* px a degree turned, slowly */
#define PR_FAST 160.0f    /* deg/s at which a turn moves the cursor twice as far a degree */
#define PR_DEAD 1.5f      /* deg/s left after the bias: a steady hand's tremor */
#define PR_STILL 1.5f     /* deg/s the gyro strays from its own mean: under it for PR_STILL_S he is held still, and what it
                             reads then is its offset (this one's is ~6 deg/s on y: by the size alone it was never learnt) */
#define PR_STILL_S 0.5f
#define PR_HUSH_MS 400    /* a finger on the glass and this long after: the gyro moves nothing (a tap jolts him; a double
                             click needs both clicks in one place) */
#define PR_TOUCH 2.2f     /* px on the computer a px drawn on the glass */
#define PR_TAP_PX 12      /* a finger moved less than this and let go within PR_TAP_MS is a click */
#define PR_TAP_MS 400
#define PR_BACK_MS 470    /* just past the shell's BACK_TWICE_MS: a second press in it goes home, no arrow */
#define KEY_RIGHT 0x4F    /* HID keyboard usages */
#define KEY_LEFT 0x50

static const phone_pc_t *host;
static float tr_yaw, tr_pitch, tr_w[3]; /* the last turn, for debug "prtrace" */
void phone_on_pc(const phone_pc_t *h) { host = h; }

static struct {
    lv_obj_t *scr, *help, *side[2];
    lv_timer_t *timer, *back;
    int link;
    uint32_t code;
    float bias[3], up[3], mean[3]; /* the gyro's offset; which way is up (from the accelerometer); the gyro smoothed */
    float still_t, dx, dy;
    int lit_side;
    uint32_t lit_until, down_at, up_at;
    lv_point_t from, last;
    bool down, moved;
} pr = {.link = PHONE_PC_OFF};

static void pr_build(void);

static void pr_send(int buttons, int dx, int dy)
{
    if (host && host->mouse && pr.link == PHONE_PC_ON) host->mouse(buttons, dx, dy);
}

static void pr_click(int side) /* down and up, and the half it was on lights a moment */
{
    pr_send(1 << side, 0, 0);
    pr_send(0, 0, 0);
    if (pr.side[side]) lv_obj_set_style_text_color(pr.side[side], lv_color_hex(th->accent), 0);
    pr.lit_side = side, pr.lit_until = lv_tick_get() + 160;
}

static void pr_tick(lv_timer_t *t) /* what the gyro and the finger moved, as whole pixels; the rest kept */
{
    (void)t;
    if (pr.lit_side >= 0 && (int32_t)(lv_tick_get() - pr.lit_until) >= 0) {
        if (pr.side[pr.lit_side]) lv_obj_set_style_text_color(pr.side[pr.lit_side], lv_color_hex(th->dim), 0);
        pr.lit_side = -1;
    }
    int dx = (int)pr.dx, dy = (int)pr.dy;
    if (!dx && !dy) return;
    if (dx > 127) dx = 127;
    if (dx < -127) dx = -127;
    if (dy > 127) dy = 127;
    if (dy < -127) dy = -127;
    pr.dx -= dx, pr.dy -= dy;
    pr_send(0, dx, dy);
}

static void pr_input(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (!pr.scr || pr.link != PHONE_PC_ON) return;
    lv_point_t p;
    lv_indev_get_point(lv_indev_active(), &p);
    if (code == LV_EVENT_PRESSED) {
        pr.down = true, pr.moved = false, pr.from = pr.last = p, pr.down_at = lv_tick_get();
    } else if (code == LV_EVENT_PRESSING && pr.down) {
        if (abs(p.x - pr.from.x) + abs(p.y - pr.from.y) >= PR_TAP_PX) pr.moved = true;
        if (pr.moved) pr.dx += (p.x - pr.last.x) * PR_TOUCH, pr.dy += (p.y - pr.last.y) * PR_TOUCH;
        pr.last = p;
    } else if (code == LV_EVENT_RELEASED && pr.down) {
        pr.down = false, pr.up_at = lv_tick_get();
        if (!pr.moved && lv_tick_elaps(pr.down_at) < PR_TAP_MS) pr_click(pr.from.x >= SCR / 2);
    }
}

void phone_presenter_imu(float ax, float ay, float az, float dt)
{
    if (!pr.scr || pr.link != PHONE_PC_ON || dt <= 0 || dt > 0.2f) return;
    const float *g = shell_gyro_now();
    float n = sqrtf(ax * ax + ay * ay + az * az);
    if (n > 0.6f && n < 1.4f) pr.up[0] = ax / n, pr.up[1] = ay / n, pr.up[2] = az / n; /* a jolt is not "up" */
    float dev = 0, km = dt / 0.3f;
    for (int i = 0; i < 3; i++) dev += fabsf(g[i] - pr.mean[i]), pr.mean[i] += (g[i] - pr.mean[i]) * (km > 1 ? 1 : km);
    pr.still_t = dev < PR_STILL ? pr.still_t + dt : 0;
    if (pr.still_t > PR_STILL_S) { /* held still: the gyro's steady reading is its own offset */
        float k = dt / (pr.still_t < 2 ? 0.5f : 2.0f);
        for (int i = 0; i < 3; i++) pr.bias[i] += (pr.mean[i] - pr.bias[i]) * (k > 1 ? 1 : k);
    }
    float w[3] = {g[0] - pr.bias[0], g[1] - pr.bias[1], g[2] - pr.bias[2]};
    if (pr.down || lv_tick_elaps(pr.up_at) < PR_HUSH_MS) return; /* tapping: the gyro leaves the cursor where it is */
    const float *u = pr.up;
    /* where he points: his top edge (held flat) or the back of the glass (held upright, the glass to you) - the one
       nearer level; across it, level, the axis a nod turns about */
    float p[3] = {0, 1, 0};
    if (fabsf(u[1]) > fabsf(u[2])) p[0] = 0, p[1] = 0, p[2] = -1;
    float a[3] = {p[1] * u[2] - p[2] * u[1], p[2] * u[0] - p[0] * u[2], p[0] * u[1] - p[1] * u[0]};
    float an = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
    if (an < 0.3f) return; /* pointing straight up or down: no telling left from right */
    /* rocked about his own length (the way he points) is no move: that turn taken out, and while it is most of what he
       does the cursor stays (a hand rocking him turns him a little the other ways too) */
    float roll = w[0] * p[0] + w[1] * p[1] + w[2] * p[2];
    for (int i = 0; i < 3; i++) w[i] -= roll * p[i];
    float rest = sqrtf(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]);
    float r = fabsf(roll) / (rest + 2), quiet = r < 0.7f ? 1 : r > 1.4f ? 0 : (1.4f - r) / 0.7f;
    float yaw = w[0] * u[0] + w[1] * u[1] + w[2] * u[2];             /* about up: + turns left */
    float pitch = (w[0] * a[0] + w[1] * a[1] + w[2] * a[2]) / an;    /* about the level axis: + nods up */
    tr_yaw = yaw, tr_pitch = pitch, tr_w[0] = w[0], tr_w[1] = w[1], tr_w[2] = w[2];
    float s = sqrtf(yaw * yaw + pitch * pitch);
    if (s < PR_DEAD) return;
    float k = (s - PR_DEAD) / s * PR_GAIN * (1 + s / PR_FAST) * dt * quiet;
    pr.dx -= yaw * k, pr.dy -= pitch * k;
    shell_used(); /* moved: the screen stays lit */
}

static void back_now(lv_timer_t *t) { (void)t; pr.back = NULL; if (host && host->key && pr.link == PHONE_PC_ON) host->key(KEY_LEFT); }

bool phone_presenter_button(int id)
{
    if (!pr.scr) return false;
    if (pr.link != PHONE_PC_ON) return false; /* nothing to click: either key goes back */
    if (id == PIP_BTN_PWR) { if (host && host->key) host->key(KEY_RIGHT); return true; }
    if (pr.back) lv_timer_delete(pr.back); /* the bottom key: the previous slide, unless a second press takes us home */
    pr.back = lv_timer_create(back_now, PR_BACK_MS, NULL);
    lv_timer_set_repeat_count(pr.back, 1);
    return true;
}

static lv_obj_t *lines(lv_obj_t *scr, const lv_font_t *f, uint32_t c, const char *text, int y, int space)
{
    /* a label a line: th_label keeps 92 bytes (~45 letters of Cyrillic), the help is longer */
    lv_obj_t *l = NULL;
    for (const char *s = text; *s; y += lv_font_get_line_height(f) + space) {
        const char *e = strchr(s, '\n');
        char one[96];
        int n = e ? (int)(e - s) : (int)strlen(s);
        if (n > (int)sizeof one - 1) n = sizeof one - 1;
        memcpy(one, s, n), one[n] = 0;
        l = th_text_at(scr, f, c, th_label(one), -1, y);
        s += e ? n + 1 : n;
    }
    return l;
}

static void pr_build(void) /* the screen for the link's state: built anew when it changes */
{
    lv_obj_t *scr = pr.scr;
    lv_obj_clean(scr);
    pr.side[0] = pr.side[1] = NULL, pr.lit_side = -1;
    th_header(scr, shell_title("presenter"), 40);
    if (pr.link != PHONE_PC_ON) {
        /* the words of every app with no link (phone.c offline); a phone linked: it does not work with one */
        bool phone = phone_linked();
        lines(scr, th->body, th->text, phone ? "Не работает с телефоном" : "Нет связи", 176, 0);
        lines(scr, th->small, th->dim, !phone_pc_allowed() ? "Подключение компьютера\nзапрещено на панели"
                                       : phone_bt_closed() ?"Скрыт от новых устройств\nв Настройки > Приватность"
                                       : phone ? "Нужно подключение к компьютеру" : "Нужно Bluetooth подключение", 226, 6);
        return;
    }
    th_box(scr, SCR / 2 - 1, 120, 2, 226, 1, th->faint); /* the two buttons' halves */
    pr.side[0] = lines(scr, th->small, th->dim, "левая", 220, 0);
    lv_obj_align(pr.side[0], LV_ALIGN_TOP_MID, -96, 220);
    pr.side[1] = lines(scr, th->small, th->dim, "правая", 220, 0);
    lv_obj_align(pr.side[1], LV_ALIGN_TOP_MID, 96, 220);
    lines(scr, th->small, th_mute(), "Дважды нижняя — выход", 366, 0);
}

void phone_presenter_pair(bool ok) { if (host && host->pair) host->pair(ok); }

void phone_pc_link(int state, uint32_t code)
{
    phone_pair_pc(state == PHONE_PC_PAIRING, code); /* the pairing card over whatever is on screen, as a phone's */
    bool changed = state != pr.link || code != pr.code;
    pr.link = state, pr.code = code;
    if (state != PHONE_PC_ON) pr.dx = pr.dy = 0;
    if (pr.scr && changed) pr_build();
    if (pr.scr && changed) shell_edge_sign(); /* linked: no back gesture; gone: back as any app */
}

void phone_presenter_open(lv_obj_t *scr)
{
    pr.scr = scr, pr.down = false, pr.dx = pr.dy = 0, pr.still_t = 0, pr.lit_side = -1;
    pr.up[0] = 0, pr.up[1] = 0, pr.up[2] = 1;
    lv_obj_add_flag(scr, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(scr, pr_input, LV_EVENT_ALL, NULL);
    if (host && host->active) host->active(true); /* a computer may pair now, and its link goes quick */
    pr_build();
    pr.timer = lv_timer_create(pr_tick, PR_SEND_MS, NULL);
}

void phone_presenter_close(void)
{
    if (pr.timer) lv_timer_delete(pr.timer), pr.timer = NULL;
    if (pr.back) lv_timer_delete(pr.back), pr.back = NULL; /* two quick presses: home, no arrow */
    if (host && host->active) host->active(false);
    pr.scr = NULL, pr.side[0] = pr.side[1] = NULL;
}

const char *phone_presenter_status(void) /* the sim's status: the link (0 off, 1 pairing, 2 on) while it is open, else "-" */
{
    static char b[16];
    if (!pr.scr) return "-";
    snprintf(b, sizeof b, "%d", pr.link);
    return b;
}

bool phone_presenter_live(void) { return pr.link == PHONE_PC_ON; }
const char *phone_presenter_trace(char *out, int n)
{
    snprintf(out, n, "up %.2f %.2f %.2f w %.1f %.1f %.1f yaw %.1f pitch %.1f bias %.1f %.1f %.1f", pr.up[0], pr.up[1], pr.up[2],
             tr_w[0], tr_w[1], tr_w[2], tr_yaw, tr_pitch, pr.bias[0], pr.bias[1], pr.bias[2]);
    return out;
}

void phone_presenter_relink(void) /* a phone came or went: "Нет связи" or "Не работает с телефоном" */
{
    if (pr.scr && pr.link != PHONE_PC_ON && pr.link != PHONE_PC_PAIRING) pr_build();
}
