/* The keychain's data as a file (the panel's «Редактирование NVS»): the "keypet" NVS namespace - the pet, his New Year marks,
   the menu, every setting - out to the panel and back. Never the Wi-Fi network and its password (wssid, wpass, wlast),
   the Bluetooth bonds (NimBLE's own namespace) or the one-shot marks (drained, gatt).

   Out:  "nvs dump" -> @V begin <firmware version>
                       @V <key> <type> <hex>          a line a key, the value's bytes as NVS keeps them (little-endian ints,
                                                      a string without its 0)
                       @V end <count> <crc32 hex>     over the stream below, so the panel knows nothing was lost on the way
   In:   "nvs begin", then for each key "nvs key <key> <type> <len>" and "nvs data <hex>" lines (≤ 140 hex digits: a BLE line
         is 160 bytes) until it is whole, then "nvs end <count> <crc32 hex>". Only damage is refused: every key one of ours
         with its own type and size, the count and crc matching. The values are the owner's (the advanced tab: whatever is
         poured in, the board lives by it; a pet save of another PET_VERSION is simply not read at boot, a new one born). Then the stream is kept as one blob ("piprest" "restore") and the board restarts:
         backup_boot() puts it into "keypet" before anything reads it, so no task saving the pet or a setting meanwhile
         can write over it. Answers: @V ok (restarting), @V err <word>.
   The file may be edited by hand: the crc is the link's (the panel makes it as it sends).
   The stream (what the crc covers, the blob kept): for each key its name, a 0, the NVS type byte, the length (2 bytes,
   little-endian) and the bytes. The panel's file keeps the same keys in the same order. */
#include "board.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "pet.h"
#include "shell.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *TAG = "backup";

typedef struct { const char *key; nvs_type_t type; uint16_t max; } bk_key_t;
/* the keys a copy carries, their type and the most bytes they may hold (ints: exactly their size) */
static const bk_key_t keys[] = {
    {"pet", NVS_TYPE_BLOB, sizeof(pet_t)}, {"ny", NVS_TYPE_BLOB, 64}, {"ach", NVS_TYPE_BLOB, 32}, {"stats", NVS_TYPE_BLOB, 96}, {"menu", NVS_TYPE_STR, MENU_TEXT_MAX - 1},
    {"dead", NVS_TYPE_I16, 2}, {"power", NVS_TYPE_I16, 2}, {"tz", NVS_TYPE_I16, 2},
    {"privacy", NVS_TYPE_I8, 1}, {"theme", NVS_TYPE_I8, 1},
    {"bday", NVS_TYPE_U16, 2}, {"featoff", NVS_TYPE_U32, 4}, {"eyeown", NVS_TYPE_U64, 8},
    {"abright", NVS_TYPE_U8, 1}, {"bright", NVS_TYPE_U8, 1}, {"btlock", NVS_TYPE_U8, 1}, {"calls", NVS_TYPE_U8, 1}, {"pclink", NVS_TYPE_U8, 1},
    {"care", NVS_TYPE_U8, 1}, {"chat", NVS_TYPE_U8, 1}, {"eco", NVS_TYPE_U8, 1}, {"eyes", NVS_TYPE_U8, 1},
    {"logs", NVS_TYPE_U8, 1}, {"mlock", NVS_TYPE_U8, 1}, {"sounds", NVS_TYPE_U16, 2}, {"updchk", NVS_TYPE_U8, 1},
};
#define NKEYS (int)(sizeof keys / sizeof keys[0])
/* kept as they are when a copy comes in: the Wi-Fi network and Bluetooth's layout mark */
static const char *const keep[] = {"wssid", "wpass", "wlast", "gatt"};

static const struct { const char *name; nvs_type_t type; } types[] = {
    {"u8", NVS_TYPE_U8}, {"i8", NVS_TYPE_I8}, {"u16", NVS_TYPE_U16}, {"i16", NVS_TYPE_I16}, {"u32", NVS_TYPE_U32},
    {"i32", NVS_TYPE_I32}, {"u64", NVS_TYPE_U64}, {"i64", NVS_TYPE_I64}, {"str", NVS_TYPE_STR}, {"blob", NVS_TYPE_BLOB},
};
static const char *type_name(nvs_type_t t)
{
    for (int i = 0; i < (int)(sizeof types / sizeof types[0]); i++) if (types[i].type == t) return types[i].name;
    return NULL;
}
static int type_of(const char *s)
{
    for (int i = 0; i < (int)(sizeof types / sizeof types[0]); i++) if (!strcmp(types[i].name, s)) return types[i].type;
    return -1;
}
static int int_size(nvs_type_t t) { return t == NVS_TYPE_STR || t == NVS_TYPE_BLOB ? 0 : t & 0x0f; } /* NVS: the low nibble is the bytes */
static const bk_key_t *find_key(const char *k)
{
    for (int i = 0; i < NKEYS; i++) if (!strcmp(keys[i].key, k)) return &keys[i];
    return NULL;
}

/* CRC-32 (zlib's: reflected 0xEDB88320, ~0 in and out), a bit at a time: a few KB once in a while */
static uint32_t crc_add(uint32_t c, const uint8_t *p, size_t n)
{
    c = ~c;
    while (n--) {
        c ^= *p++;
        for (int k = 0; k < 8; k++) c = c >> 1 ^ (0xEDB88320u & -(c & 1));
    }
    return ~c;
}

/* one key's whole value (ints as their bytes): into buf, its length back, -1 when it cannot be read */
static int read_value(nvs_handle_t h, const bk_key_t *k, uint8_t *buf, size_t cap)
{
    size_t n = cap;
    switch (k->type) {
    case NVS_TYPE_U8: return nvs_get_u8(h, k->key, buf) == ESP_OK ? 1 : -1;
    case NVS_TYPE_I8: return nvs_get_i8(h, k->key, (int8_t *)buf) == ESP_OK ? 1 : -1;
    case NVS_TYPE_U16: return nvs_get_u16(h, k->key, (uint16_t *)buf) == ESP_OK ? 2 : -1;
    case NVS_TYPE_I16: return nvs_get_i16(h, k->key, (int16_t *)buf) == ESP_OK ? 2 : -1;
    case NVS_TYPE_U64: return nvs_get_u64(h, k->key, (uint64_t *)buf) == ESP_OK ? 8 : -1;
    case NVS_TYPE_STR: return nvs_get_str(h, k->key, (char *)buf, &n) == ESP_OK && n > 0 ? (int)n - 1 : -1; /* without its 0 */
    case NVS_TYPE_BLOB: return nvs_get_blob(h, k->key, buf, &n) == ESP_OK ? (int)n : -1;
    default: return -1;
    }
}

void backup_dump(void (*out)(const char *))
{
    char *line = heap_caps_malloc(2 * MENU_TEXT_MAX + 64, MALLOC_CAP_SPIRAM);
    uint8_t *val = heap_caps_malloc(MENU_TEXT_MAX + 8, MALLOC_CAP_SPIRAM); /* the menu's text is the biggest */
    if (!line || !val) { free(line), free(val), out("@V err memory\n"); return; }
    snprintf(line, 64, "@V begin %s\n", esp_app_get_description()->version);
    out(line);
    nvs_handle_t h;
    uint32_t crc = 0;
    int count = 0;
    if (nvs_open("keypet", NVS_READONLY, &h) == ESP_OK) {
        for (int i = 0; i < NKEYS; i++) {
            const bk_key_t *k = &keys[i];
            int n = read_value(h, k, val, MENU_TEXT_MAX + 8);
            if (n < 0 || n > k->max) continue; /* not there (never set, or a dormant board), or not ours */
            int m = snprintf(line, 64, "@V %s %s ", k->key, type_name(k->type));
            for (int j = 0; j < n; j++) m += sprintf(line + m, "%02x", val[j]);
            memcpy(line + m, "\n", 2);
            out(line);
            uint8_t head[3] = {(uint8_t)k->type, (uint8_t)n, (uint8_t)(n >> 8)};
            crc = crc_add(crc, (const uint8_t *)k->key, strlen(k->key) + 1);
            crc = crc_add(crc, head, 3);
            crc = crc_add(crc, val, n);
            count++;
            vTaskDelay(1); /* let the link drain */
        }
        nvs_close(h);
    }
    snprintf(line, 64, "@V end %d %08lx\n", count, (unsigned long)crc);
    out(line);
    free(line), free(val);
}

/* ---------- a copy coming in ---------- */
#define STAGE_MAX 8192
static struct {
    uint8_t *buf;
    int len;        /* bytes of the stream so far */
    int count;      /* keys begun */
    int want;       /* bytes the current key still needs */
    bool bad;       /* something did not fit: the end refuses it */
    char why[16];
} st;

static void fail_(const char *why)
{
    if (!st.bad) snprintf(st.why, sizeof st.why, "%s", why);
    st.bad = true;
}

static int hexval(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }

/* checks the whole stream for damage: every key ours, once, of its type and size; the values are not judged */
static const char *stream_ok(const uint8_t *b, int len, int *count)
{
    bool seen[NKEYS] = {0};
    int n = 0;
    for (int at = 0; at < len;) {
        const char *key = (const char *)b + at;
        size_t kl = strnlen(key, (size_t)(len - at));
        if (kl == (size_t)(len - at) || kl > 15) return "format";
        const bk_key_t *k = find_key(key);
        if (!k) return "key";
        if (seen[k - keys]) return "twice";
        seen[k - keys] = true;
        at += (int)kl + 1;
        if (at + 3 > len) return "format";
        int type = b[at], vl = b[at + 1] | b[at + 2] << 8;
        at += 3;
        if (type != (int)k->type) return "type";
        if (at + vl > len) return "format";
        if (int_size(k->type) ? vl != int_size(k->type) : vl > k->max) return "size";
        if (k->type == NVS_TYPE_STR && memchr(b + at, 0, (size_t)vl)) return "format";
        at += vl, n++;
    }
    *count = n;
    return NULL;
}

void backup_cmd(int n, char **arg, void (*out)(const char *))
{
    char o[48];
    if (n < 2) return;
    if (!strcmp(arg[1], "dump")) { backup_dump(out); return; }
    if (!strcmp(arg[1], "begin")) {
        if (!st.buf && !(st.buf = heap_caps_malloc(STAGE_MAX, MALLOC_CAP_SPIRAM))) { out("@V err memory\n"); return; }
        st.len = st.count = st.want = 0, st.bad = false, st.why[0] = 0;
        return;
    }
    if (!st.buf) return; /* no "nvs begin": nothing to add to */
    if (!strcmp(arg[1], "key") && n > 4) {
        int type = type_of(arg[3]), vl = atoi(arg[4]);
        size_t kl = strlen(arg[2]);
        if (st.want) fail_("short"); /* the last key never got all its bytes */
        if (type < 0 || kl > 15 || vl < 0 || vl > STAGE_MAX) { fail_("format"); return; }
        if (st.len + (int)kl + 4 + vl > STAGE_MAX) { fail_("big"); return; }
        memcpy(st.buf + st.len, arg[2], kl + 1);
        st.len += (int)kl + 1;
        st.buf[st.len++] = (uint8_t)type, st.buf[st.len++] = (uint8_t)vl, st.buf[st.len++] = (uint8_t)(vl >> 8);
        st.want = vl, st.count++;
        return;
    }
    if (!strcmp(arg[1], "data") && n > 2) {
        const char *h = arg[2];
        for (; h[0] && h[1]; h += 2) {
            int a = hexval(h[0]), b = hexval(h[1]);
            if (a < 0 || b < 0 || st.want <= 0) { fail_("data"); return; }
            st.buf[st.len++] = (uint8_t)(a << 4 | b), st.want--;
        }
        if (h[0]) fail_("data"); /* an odd digit */
        return;
    }
    if (!strcmp(arg[1], "end") && n > 3) {
        int count = 0;
        const char *bad = st.bad ? st.why : st.want ? "short" : stream_ok(st.buf, st.len, &count);
        if (!bad && (count != atoi(arg[2]) || count != st.count)) bad = "count";
        if (!bad && crc_add(0, st.buf, (size_t)st.len) != (uint32_t)strtoul(arg[3], NULL, 16)) bad = "crc";
        nvs_handle_t h;
        if (!bad && nvs_open("piprest", NVS_READWRITE, &h) == ESP_OK) {
            if (nvs_set_blob(h, "restore", st.buf, (size_t)st.len) != ESP_OK || nvs_commit(h) != ESP_OK) bad = "write";
            nvs_close(h);
        } else if (!bad) bad = "write";
        st.len = st.count = st.want = 0, st.bad = false;
        if (bad) { snprintf(o, sizeof o, "@V err %s\n", bad); out(o); return; }
        out("@V ok\n");
        ESP_LOGI(TAG, "a copy in (%d keys): restarting to put it in", count);
        vTaskDelay(pdMS_TO_TICKS(400)); /* the answer out, over Bluetooth too */
        esp_restart();
    }
}

/* At power-on, before anything reads "keypet": a copy kept by "nvs end" replaces it (all but the keys in keep[]) */
void backup_boot(void)
{
    nvs_handle_t r, h;
    size_t len = 0;
    if (nvs_open("piprest", NVS_READWRITE, &r) != ESP_OK) return;
    if (nvs_get_blob(r, "restore", NULL, &len) != ESP_OK || !len) { nvs_close(r); return; }
    uint8_t *b = heap_caps_malloc(len, MALLOC_CAP_SPIRAM);
    int count = 0;
    const char *bad = !b ? "memory" : nvs_get_blob(r, "restore", b, &len) != ESP_OK ? "read" : stream_ok(b, (int)len, &count);
    if (!bad && nvs_open("keypet", NVS_READWRITE, &h) == ESP_OK) {
        /* everything that is there now goes, but the kept ones: names first, the iterator does not survive erasing */
        static char names[64][16]; /* not on app_main's stack */
        int nn = 0;
        nvs_iterator_t it = NULL;
        for (esp_err_t e = nvs_entry_find(NVS_DEFAULT_PART_NAME, "keypet", NVS_TYPE_ANY, &it); e == ESP_OK && nn < 64; e = nvs_entry_next(&it)) {
            nvs_entry_info_t in;
            nvs_entry_info(it, &in);
            bool kept = false;
            for (int i = 0; i < (int)(sizeof keep / sizeof keep[0]); i++) kept |= !strcmp(in.key, keep[i]);
            if (!kept) snprintf(names[nn++], 16, "%s", in.key);
        }
        nvs_release_iterator(it);
        for (int i = 0; i < nn; i++) nvs_erase_key(h, names[i]);
        for (size_t at = 0; at < len;) {
            const char *key = (const char *)b + at;
            at += strlen(key) + 1;
            nvs_type_t t = b[at];
            int vl = b[at + 1] | b[at + 2] << 8;
            const uint8_t *v = b + at + 3;
            at += 3 + (size_t)vl;
            uint64_t x = 0;
            memcpy(&x, v, vl <= 8 ? (size_t)vl : 8);
            switch (t) {
            case NVS_TYPE_U8: nvs_set_u8(h, key, (uint8_t)x); break;
            case NVS_TYPE_I8: nvs_set_i8(h, key, (int8_t)x); break;
            case NVS_TYPE_U16: nvs_set_u16(h, key, (uint16_t)x); break;
            case NVS_TYPE_I16: nvs_set_i16(h, key, (int16_t)x); break;
            case NVS_TYPE_U64: nvs_set_u64(h, key, x); break;
            case NVS_TYPE_STR: {
                char *s = heap_caps_malloc((size_t)vl + 1, MALLOC_CAP_SPIRAM);
                if (s) memcpy(s, v, (size_t)vl), s[vl] = 0, nvs_set_str(h, key, s), free(s);
                break;
            }
            case NVS_TYPE_BLOB: nvs_set_blob(h, key, v, (size_t)vl); break;
            default: break;
            }
        }
        nvs_commit(h);
        nvs_close(h);
        ESP_LOGI(TAG, "the copy is in: %d keys (%d before)", count, nn);
    } else if (bad) ESP_LOGW(TAG, "the copy kept was not put in: %s", bad);
    nvs_erase_key(r, "restore"), nvs_commit(r), nvs_close(r); /* once, good or not */
    free(b);
}
