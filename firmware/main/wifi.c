/* The real clock over Wi-Fi (SNTP), for a keychain with no iPhone near: Android tells no time, and run flat Pip lost it.
   A network saved by the panel (debug.c "wifi ssid/pass", NVS "wssid" "wpass"; none: Wi-Fi is never touched):
     - at power-on, when the clock is not known (a reset keeps it: the RTC), before Bluetooth starts;
     - then whenever nobody told the time for WIFI_DAY_H (the iPhone's CTS, the panel's "time", Wi-Fi itself) and a
       try is due (WIFI_RETRY_H after a failure), with the screen dark and nobody on Bluetooth: the whole Bluetooth
       stack stopped (it keeps ~47 KB of internal RAM even with no link: the two do not fit together), Wi-Fi up, SNTP,
       Wi-Fi down with everything it took, Bluetooth again; if it does not come back, a restart (the clock survives it).
   The zone is the one saved (NVS "tz"); the main loop sees the clock pass 2025 as it does for the phone's
   (shell_clock_known, pip_time_synced). Networks with a login page (cafés, hotels) give no time: "no answer".
   The update check (the panel's "Проверка обновлений", NVS "updchk", on by default): with the time in, while Wi-Fi is still
   up, the panel's firmware/version.js is read (UPD_MS at most; any failure is simply no news) and a newer version than
   this one is handed to main.c (wifi_update_new), which shows it once on the next lit screen. Off, nothing is fetched. */
#include "board.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_pm.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_app_desc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "esp_attr.h"
#include "esp_system.h"
#include "nvs.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static const char *TAG = "wifi";

#define WIFI_DAY_H 24        /* nobody told the time for this long: Wi-Fi asks */
#define WIFI_RETRY_H 3       /* after a failed try */
#define WIFI_JOIN_MS 15000   /* scan, join, DHCP */
#define WIFI_NTP_MS 10000    /* SNTP's answer */
#define WIFI_BLE_BACK_MS 5000 /* Bluetooth back up (on_sync) or a restart */
#define H_US (3600LL * 1000000LL)
#define UPD_URL "https://ibuzy.github.io/pip/firmware/version.js" /* the panel's: {"version": "1.8.6", ...} */
#define UPD_MS 6000          /* each step of the fetch (connect, the TLS handshake, a read); never an error, just no news */

static char ssid[33], pass[65];
static char prev_ssid[33], prev_pass[65]; /* the network before the panel's new one, until the new one's first try:
                                             failed, it comes back (a typo never loses a network that worked) */
static int64_t last_ok;     /* unix s of the last good sync, NVS "wlast" */
static int last_res = -1;   /* WIFI_* of the last try (-1 none since power-on) */
static int least_kb = -1;   /* the least internal RAM free during the last try, KB */
static int internal_kb(void) { return (int)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024); }
static void low_mark(void)
{
    int k = internal_kb();
    if (least_kb < 0 || k < least_kb) least_kb = k;
}
static volatile bool busy;
static volatile int rounds; /* a try finished: debug.c reports it */
static int64_t told_us;     /* esp_timer: the last real time from anyone (0: none since power-on) */
static int64_t tried_us;    /* esp_timer: the last try */
static bool tried;
static esp_pm_lock_handle_t awake;
/* set before a restart for Bluetooth that did not come back: the next boot makes no Wi-Fi try of its own (no loop) */
static RTC_NOINIT_ATTR uint32_t ble_failed;
#define BLE_FAILED 0x57494649

void wifi_time_told(void) { told_us = esp_timer_get_time(); }
static volatile bool upd_on = true, upd_due; /* the check is on; a newer version is waiting to be shown */
static char upd_ver[16];
void wifi_update_check(bool on) { upd_on = on; if (!on) upd_due = false; }
bool wifi_update_check_on(void) { return upd_on; }
const char *wifi_update_new(void) { return upd_due ? upd_ver : NULL; }
void wifi_update_shown(void) { upd_due = false; }
static long ver_num(const char *s) /* "1.8.6" -> 1008006; -1 unreadable */
{
    int a = 0, b = 0, c = 0;
    return sscanf(s, "%d.%d.%d", &a, &b, &c) >= 2 ? a * 1000000L + b * 1000L + c : -1;
}
/* version.js over HTTPS (the common CAs' bundle); a few hundred bytes. Its "version" newer than ours: upd_due */
static void update_check(void)
{
    char url[96], body[512];
    snprintf(url, sizeof url, UPD_URL "?t=%lld", (long long)time(NULL)); /* past GitHub Pages' 10 min cache */
    esp_http_client_config_t c = {.url = url, .timeout_ms = UPD_MS, .crt_bundle_attach = esp_crt_bundle_attach,
                                  .buffer_size = 1024, .buffer_size_tx = 512, .keep_alive_enable = false};
    esp_http_client_handle_t h = esp_http_client_init(&c);
    if (!h) return;
    int n = 0, status = -1;
    if (esp_http_client_open(h, 0) == ESP_OK) {
        esp_http_client_fetch_headers(h);
        status = esp_http_client_get_status_code(h);
        for (int r; status == 200 && n < (int)sizeof body - 1 && (r = esp_http_client_read(h, body + n, sizeof body - 1 - n)) > 0;) n += r;
    }
    body[n] = 0;
    esp_http_client_close(h);
    esp_http_client_cleanup(h);
    low_mark();
    const char *v = strstr(body, "\"version\"");
    char got[16] = "";
    if (v && (v = strchr(v + 9, '"'))) sscanf(v + 1, "%15[0-9.]", got);
    const char *mine = esp_app_get_description()->version;
    bool newer = got[0] && ver_num(got) > ver_num(mine);
    ESP_LOGI(TAG, "update check: HTTP %d, %d bytes, panel %s, here %s%s", status, n, got[0] ? got : "?", mine, newer ? ": newer" : "");
    if (newer) snprintf(upd_ver, sizeof upd_ver, "%s", got), upd_due = true;
}
bool wifi_saved(void) { return ssid[0] != 0; }
const char *wifi_ssid(void) { return ssid; }
int wifi_result(void) { return last_res; }
int64_t wifi_last_ok(void) { return last_ok; }
bool wifi_busy(void) { return busy; }
int wifi_rounds(void) { return rounds; }
int wifi_least_kb(void) { return least_kb; }

static void load(void)
{
    nvs_handle_t h;
    if (nvs_open("keypet", NVS_READONLY, &h) != ESP_OK) return;
    size_t n = sizeof ssid;
    if (nvs_get_str(h, "wssid", ssid, &n) != ESP_OK) ssid[0] = 0;
    n = sizeof pass;
    if (nvs_get_str(h, "wpass", pass, &n) != ESP_OK) pass[0] = 0;
    nvs_get_i64(h, "wlast", &last_ok);
    nvs_close(h);
}

static void keep(void)
{
    nvs_handle_t h;
    if (nvs_open("keypet", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_str(h, "wssid", ssid), nvs_set_str(h, "wpass", pass);
    nvs_commit(h);
    nvs_close(h);
}

void wifi_set(const char *s, const char *p) /* the panel's network ("" forgets it) */
{
    if (s && s[0] && ssid[0] && !prev_ssid[0]) memcpy(prev_ssid, ssid, sizeof ssid), memcpy(prev_pass, pass, sizeof pass);
    if (!s || !s[0]) prev_ssid[0] = 0, memset(prev_pass, 0, sizeof prev_pass);
    snprintf(ssid, sizeof ssid, "%s", s ? s : "");
    snprintf(pass, sizeof pass, "%s", ssid[0] && p ? p : "");
    nvs_handle_t h;
    if (nvs_open("keypet", NVS_READWRITE, &h) != ESP_OK) return;
    if (ssid[0]) nvs_set_str(h, "wssid", ssid), nvs_set_str(h, "wpass", pass);
    else nvs_erase_key(h, "wssid"), nvs_erase_key(h, "wpass"), nvs_erase_key(h, "wlast"), last_ok = 0, last_res = -1;
    nvs_commit(h);
    nvs_close(h);
    tried = false, last_res = -1; /* a new network: the next due moment tries it; the old one's result is not its own */
    ESP_LOGI(TAG, "%s", ssid[0] ? "network saved" : "network forgotten");
}

static EventGroupHandle_t ev;
#define EV_IP 1
#define EV_FAIL 2
static int reason, retries;
/* what a disconnect's reason says: the network is not there, the password is wrong, or something else (WT_JOIN) */
static int why(int r)
{
    if (r == WIFI_REASON_NO_AP_FOUND || r == WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY ||
        r == WIFI_REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD || r == WIFI_REASON_NO_AP_FOUND_IN_RSSI_THRESHOLD)
        return WT_NOT_FOUND;
    if (r == WIFI_REASON_AUTH_FAIL || r == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT || r == WIFI_REASON_HANDSHAKE_TIMEOUT ||
        r == WIFI_REASON_MIC_FAILURE || r == WIFI_REASON_802_1X_AUTH_FAILED)
        return WT_PASSWORD;
    return WT_JOIN;
}
static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) { xEventGroupSetBits(ev, EV_IP); return; }
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        reason = ((wifi_event_sta_disconnected_t *)data)->reason;
        /* a lost beacon, a busy AP: again; a wrong password or no such network is said at once (a wrong password's
           handshake timing out three times ran past WIFI_JOIN_MS: "no address" after a long wait) */
        if (retries++ < 2 && why(reason) == WT_JOIN) esp_wifi_connect();
        else xEventGroupSetBits(ev, EV_FAIL);
    }
}


/* The networks round us (the panel's "Найти сети"): "@L [[ssid, rssi, open], ...]" strongest first, one entry a name,
   2.4 GHz only (all this chip hears); kept for "wifi list" (over Bluetooth the panel asks again once it is back) */
#define SCAN_MAX 20
static char *scan_json; /* PSRAM */
static volatile int scans;
const char *wifi_scan_json(void) { return scan_json ? scan_json : "[]"; }
int wifi_scans(void) { return scans; }
static void scan_now(void)
{
    if (!scan_json && !(scan_json = heap_caps_malloc(SCAN_MAX * 80 + 8, MALLOC_CAP_SPIRAM))) return;
    strcpy(scan_json, "[]");
    if (esp_wifi_scan_start(NULL, true) != ESP_OK) return; /* blocking: every channel, ~2-3 s */
    uint16_t n = SCAN_MAX;
    wifi_ap_record_t *ap = heap_caps_calloc(SCAN_MAX, sizeof *ap, MALLOC_CAP_SPIRAM);
    if (!ap) { esp_wifi_clear_ap_list(); return; }
    esp_wifi_scan_get_ap_records(&n, ap); /* by signal, strongest first */
    int k = 0;
    scan_json[k++] = '[';
    for (int i = 0; i < n; i++) {
        const char *name = (const char *)ap[i].ssid;
        if (!name[0]) continue; /* hidden */
        bool seen = false;
        for (int j = 0; j < i && !seen; j++) seen = !strcmp(name, (const char *)ap[j].ssid);
        if (seen) continue; /* a network's other points: the strongest only */
        if (k > 1) scan_json[k++] = ',';
        scan_json[k++] = '[', scan_json[k++] = '"';
        for (const char *c = name; *c; c++) {
            if ((unsigned char)*c < 0x20) continue;
            if (*c == '"' || *c == '\\') scan_json[k++] = '\\';
            scan_json[k++] = *c;
        }
        k += sprintf(scan_json + k, "\",%d,%d]", ap[i].rssi, ap[i].authmode == WIFI_AUTH_OPEN);
    }
    scan_json[k++] = ']', scan_json[k] = 0;
    free(ap);
    ESP_LOGI(TAG, "scan: %d points heard", n);
}

/* One try: Wi-Fi up, the time (or a look round: scan), Wi-Fi down with everything it made. Bluetooth must be stopped. */
static int sync_once(bool scan)
{
    if (!scan && !ssid[0]) return WT_NONE;
    static bool netif_up; /* lwIP's tcpip task stays once made (esp_netif has no deinit): ~3 KB */
    if (!netif_up) {
        if (esp_netif_init() != ESP_OK) return WT_NOMEM;
        netif_up = true;
    }
    if (!ev && !(ev = xEventGroupCreate())) return WT_NOMEM;
    xEventGroupClearBits(ev, EV_IP | EV_FAIL);
    reason = 0, retries = 0;
    bool own_loop = esp_event_loop_create_default() == ESP_OK; /* ESP_ERR_INVALID_STATE: someone else's, left alone */
    esp_netif_t *nif = esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    cfg.nvs_enable = 0; /* our network is ours (NVS "wssid"), not the driver's */
    int res = WT_NOMEM;
    bool inited = nif && esp_wifi_init(&cfg) == ESP_OK;
    low_mark();
    if (inited) {
        esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, on_event, NULL);
        esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event, NULL);
        wifi_config_t wc = {0};
        memcpy(wc.sta.ssid, ssid, strlen(ssid));
        memcpy(wc.sta.password, pass, strlen(pass));
        wc.sta.threshold.authmode = pass[0] ? WIFI_AUTH_WEP : WIFI_AUTH_OPEN;
        wc.sta.scan_method = WIFI_ALL_CHANNEL_SCAN; /* the strongest of a network's points, not the first heard */
        wc.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
        wc.sta.pmf_cfg.capable = true;
        esp_wifi_set_storage(WIFI_STORAGE_RAM);
        esp_wifi_set_mode(WIFI_MODE_STA);
        if (!scan) esp_wifi_set_config(WIFI_IF_STA, &wc);
        res = WT_JOIN;
        if (scan) {
            if (esp_wifi_start() == ESP_OK) scan_now(), res = WT_OK;
            low_mark();
        } else if (esp_wifi_start() == ESP_OK && esp_wifi_connect() == ESP_OK) {
            EventBits_t got = xEventGroupWaitBits(ev, EV_IP | EV_FAIL, pdFALSE, pdFALSE, pdMS_TO_TICKS(WIFI_JOIN_MS));
            low_mark();
            if (got & EV_IP) {
                esp_sntp_config_t sc = ESP_NETIF_SNTP_DEFAULT_CONFIG_MULTIPLE(2, ESP_SNTP_SERVER_LIST("pool.ntp.org", "time.google.com"));
                res = WT_NTP;
                if (esp_netif_sntp_init(&sc) == ESP_OK) {
                    if (esp_netif_sntp_sync_wait(pdMS_TO_TICKS(WIFI_NTP_MS)) == ESP_OK && time(NULL) > 1735689600) res = WT_OK;
                    low_mark();
                    esp_netif_sntp_deinit();
                }
                if (res == WT_OK && upd_on) update_check(); /* the time is in: the panel's version while still online */
            } else if (got & EV_FAIL)
                res = why(reason);
            else res = reason ? why(reason) : WT_NO_IP; /* out of time: dropped on the way (its reason), or joined and no address */
        }
        esp_event_handler_unregister(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, on_event);
        esp_event_handler_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event);
        esp_wifi_disconnect();
        esp_wifi_stop();
        esp_wifi_deinit();
    }
    if (nif) esp_netif_destroy_default_wifi(nif);
    if (own_loop) esp_event_loop_delete_default();
    ESP_LOGI(TAG, "%s: %d (reason %d), internal RAM least %d KB, now %d KB", scan ? "scan" : "sync", res, reason, least_kb, internal_kb());
    return res;
}

static void sync_done(int res)
{
    last_res = res, tried = true, tried_us = esp_timer_get_time();
    if (prev_ssid[0] && res != WT_OK) { /* the new network failed its first try: the one before it again */
        memcpy(ssid, prev_ssid, sizeof ssid), memcpy(pass, prev_pass, sizeof pass);
        keep();
        ESP_LOGI(TAG, "new network failed (%d): the previous one kept", res);
    }
    prev_ssid[0] = 0, memset(prev_pass, 0, sizeof prev_pass);
    if (res != WT_OK) return;
    wifi_time_told();
    last_ok = time(NULL);
    nvs_handle_t h;
    if (nvs_open("keypet", NVS_READWRITE, &h) == ESP_OK) nvs_set_i64(h, "wlast", last_ok), nvs_commit(h), nvs_close(h);
    ESP_LOGI(TAG, "time over Wi-Fi: %lld, UTC%+d min", (long long)last_ok, tz_min);
}

enum { RUN_BOOT, RUN_DAILY, RUN_NOW, RUN_SCAN };
static void sync_task(void *arg)
{
    int how = (int)(intptr_t)arg;
    esp_pm_lock_acquire(awake); /* no light sleep under Wi-Fi */
    least_kb = -1;
    low_mark();
    if (how != RUN_BOOT) {
        if (how >= RUN_NOW) vTaskDelay(pdMS_TO_TICKS(600)); /* the panel's answer out first: over Bluetooth the link goes */
        ble_stop();
        vTaskDelay(pdMS_TO_TICKS(50));
    }
    low_mark();
    if (how == RUN_SCAN) sync_once(true), scans++;
    else sync_done(sync_once(false));
    low_mark();
    bool ok = ble_start();
    for (int t = 0; ok && !ble_ready() && t < WIFI_BLE_BACK_MS; t += 50) vTaskDelay(pdMS_TO_TICKS(50));
    low_mark();
    esp_pm_lock_release(awake);
    if (!ok || !ble_ready()) {
        ESP_LOGE(TAG, "Bluetooth did not come back after Wi-Fi: restarting");
        ble_failed = BLE_FAILED;
        board_reboot();
    }
    ESP_LOGI(TAG, "Bluetooth back; internal RAM least %d KB over the sync", least_kb);
    busy = false;
    if (how != RUN_SCAN) rounds++;
    vTaskDelete(NULL);
}

static bool run(int how)
{
    if (busy) return false;
    busy = true;
    /* the stack is internal and goes with the task; made while Bluetooth still holds its RAM (or before it starts) */
    /* TLS for the update check wants a bigger stack (the handshake, the certificate bundle) */
    int stack = how != RUN_SCAN && upd_on ? 8192 : 4096;
    if (xTaskCreatePinnedToCore(sync_task, "wifi", stack, (void *)(intptr_t)how, 5, NULL, 1) != pdPASS) {
        busy = false;
        return false;
    }
    return true;
}

void wifi_boot(void) /* app_main, instead of ble_start */
{
    esp_pm_lock_create(ESP_PM_NO_LIGHT_SLEEP, 0, "wifi", &awake);
    load();
    bool after_fail = ble_failed == BLE_FAILED && esp_reset_reason() == ESP_RST_SW;
    ble_failed = 0;
    if (after_fail) ESP_LOGW(TAG, "restarted for Bluetooth: no Wi-Fi at power-on this time");
    /* no network, a reset that kept the clock, or the restart for Bluetooth */
    if (!ssid[0] || settings_clock_known() || after_fail || !run(RUN_BOOT)) ble_start();
}

bool wifi_sync_now(void) { return ssid[0] && run(RUN_NOW); } /* the panel's "Проверить" */
bool wifi_scan(void) { return run(RUN_SCAN); }                 /* the panel's "Найти сети": @L when done */

void wifi_tick(bool dark) /* the sensors' task, every round: cheap */
{
    if (!ssid[0] || busy || !dark) return;
    int64_t now = esp_timer_get_time();
    if (told_us && now - told_us < WIFI_DAY_H * H_US) return; /* the phone, the panel or Wi-Fi told it lately */
    if (!told_us && settings_clock_known() && now < WIFI_DAY_H * H_US) return; /* kept over a reset: a day from power-on */
    if (tried && now - tried_us < WIFI_RETRY_H * H_US) return;
    if (!ble_idle()) return; /* someone on Bluetooth: later */
    ESP_LOGI(TAG, "no time told for a day: Bluetooth down for a sync");
    run(RUN_DAILY);
}
