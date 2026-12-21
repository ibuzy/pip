/* The achievements' faces (ach_ui.c): each one's icon, in the theme's own look (badge_art.c, made by tools/badges.py), and
   the card that pops up when one is got. */
#pragma once
#include "lvgl.h"
#include <stdbool.h>

#define BADGE_PICS 27 /* ach.h's ACH_N, the secret's "?", the padlock */
#define BADGE_SECRET 25
#define BADGE_LOCK 26
typedef struct { lv_image_dsc_t plate, pic[BADGE_PICS]; } badge_set_t;
extern const badge_set_t badge_art[3][2]; /* [theme][0 the list's size, 1 the card's] */
extern const lv_image_dsc_t badge_lock[3]; /* the small padlock in a locked one's corner */

/* achievement i's icon at x, y (its size: badge_px): got in the theme's inks, else grey with a padlock, the secret one a "?" */
lv_obj_t *ach_badge(lv_obj_t *parent, int i, int x, int y, bool big);
int badge_px(bool big);

void ach_ui_start(void);         /* shell_create: watches for ones got and shows their card when it may */
const char *ach_ui_card(void);   /* pipsim's status: "-" none up, the achievement's number, or "+N" for several at once */
