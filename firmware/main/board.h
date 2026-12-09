/* What the board glue in main.c shares with ble.c. */
#pragma once
#include <stdbool.h>

void ui_lock(void);   /* LVGL is not thread-safe: every touch of the UI from another task goes inside */
void ui_unlock(void);
#include <stdint.h>
extern int tz_min;    /* local time zone, minutes east of UTC; the iPhone or the panel sets it, kept in NVS "tz" */
void settings_time(int64_t unix_s, int tz); /* the real clock from the panel (the computer's), and its zone */
void settings_panel(bool on); /* the panel's heartbeat ("panel 1" every ~2 s; 0, or its Bluetooth link gone, ends it): Pip shows "РЕЖИМ НАСТРОЙКИ" */
bool settings_clock_known(void); /* the real clock is set since power-on (a phone or the panel told it) */

bool ble_start(void); /* the iPhone link: ANCS notifications and calls, AMS music, CTS time; false: NimBLE did not start */
void ble_stop(void);  /* the whole stack down, the controller too (wifi.c: a sync needs its internal RAM) */
bool ble_idle(void);  /* up and nobody on any link */
bool ble_ready(void); /* up and the host synced with the controller */
void ble_quiet(bool quiet); /* every link down and no advertising (saving energy while asleep); false: back on air */
void board_deep(bool on); /* debug: the deep sleep of face down, forced */
void ble_pace(int level); /* 0 lit, 1 dark, 2 asleep face down: how often the radio wakes (advertising, the phone's link) */
void batlog_dump(void (*out)(const char *)); /* the battery log as "@B seq uptime_s mV % flags lit% unix_s" rows (unix_s 0: clock not set), then "@B end" */
void batlog_clear(void);
void batlog_fake(int minutes); /* debug "bat fake <min>": made-up rows ending now, to try the panel's chart */

void debug_start(void);
int board_perf(char *out, int cap); /* "@P {...}": face, LVGL and panel times since the last call, then reset (debug `perf`) */
void settings_save(void);       /* power, features, brightness, privacy into NVS */
void settings_bright(int pct);  /* the panel's full brightness, 10..100 */
int settings_brightness(void);
bool settings_auto_bright(void);
int settings_logs(void);          /* the developer's logs that write to flash: 1 the battery's, 2 the moods' (both off after a flash) */
void settings_set_logs(int bits);
void settings_set_auto_bright(bool on); /* dimmer as the battery runs down, never darker than 20% */
void debug_line(char *line);              /* a command line from the BLE debug link (queued for the debug task) */
bool ble_debug_on(void);
bool board_usb(void);    /* on a USB cable (the debug link's USB side can be there) */
void ble_debug_send(const char *s, int n); /* to the BLE debug page */
 /* the USB debug link: status out, commands in (tools/pipdebug.py) */

/* wifi.c: the real clock over Wi-Fi (SNTP) from a network the panel saved */
enum { WT_OK, WT_NONE, WT_NOT_FOUND, WT_PASSWORD, WT_JOIN, WT_NO_IP, WT_NTP, WT_NOMEM }; /* a try's result (@C "wifi") */
void wifi_boot(void);        /* app_main: a sync first if the clock is unknown and a network is saved, then ble_start */
void wifi_tick(bool dark);   /* the sensors' task: the daily sync when due, dark and nobody on Bluetooth */
void wifi_time_told(void);   /* the real time came (the iPhone's CTS, the panel): the daily sync waits a day from now */
bool wifi_sync_now(void);    /* the panel's "Проверить": Bluetooth stops for it */
bool wifi_scan(void);        /* the panel's "Найти сети": Bluetooth stops for it too */
const char *wifi_scan_json(void); /* the last scan: [[ssid, rssi, open], ...] */
int wifi_scans(void);        /* scans finished since power-on */
void wifi_set(const char *ssid, const char *pass); /* saved in NVS; "" forgets */
bool wifi_saved(void);
const char *wifi_ssid(void);
int wifi_result(void);       /* WT_* of the last try, -1 none since power-on */
int64_t wifi_last_ok(void);  /* unix s of the last good sync, 0 never */
bool wifi_busy(void);
int wifi_rounds(void);       /* tries finished since power-on */
int wifi_least_kb(void);     /* the least internal RAM free during the last try, KB */
void board_reboot(void);     /* main.c: the pet saved, then esp_restart */
void wifi_update_check(bool on);    /* the panel's "Проверка обновлений" (NVS "updchk"): off, nothing is fetched */
bool wifi_update_check_on(void);
const char *wifi_update_new(void);  /* a newer version the last check found, not shown yet; NULL none */
void wifi_update_shown(void);       /* main.c showed it: until the next day's check finds it again */

/* backup.c: the keychain's data ("keypet" in NVS) as a file for the panel: "nvs dump" out (@V), "nvs begin/key/data/end" in */
void backup_cmd(int n, char **arg, void (*out)(const char *));
void backup_boot(void); /* app_main, before anything reads "keypet": a copy that came in goes into it */
