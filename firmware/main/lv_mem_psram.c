/* LVGL's heap on the board: PSRAM first, internal RAM only when PSRAM is out.
   With the C library's malloc every LVGL object, style and label under 2 KB (CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL)
   went to the scarce internal RAM: the clock's dial (60 tick lines and the rest, ~70 objects) took the last of it and
   the Bluetooth controller, waking from modem sleep, failed its esp_timer_create (abort in phy_track_pll_init).
   Everything LVGL allocates is read through the cache; the hot buffers (grid rows, menu row masks) were PSRAM already. */
#include "lvgl.h"
#if LV_USE_STDLIB_MALLOC == LV_STDLIB_CUSTOM
#include "esp_heap_caps.h"

#define LV_CAPS_PSRAM (MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
#define LV_CAPS_INT (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)

void lv_mem_init(void) {}
void lv_mem_deinit(void) {}
lv_mem_pool_t lv_mem_add_pool(void *mem, size_t bytes) { (void)mem; (void)bytes; return NULL; }
void lv_mem_remove_pool(lv_mem_pool_t pool) { (void)pool; }

void *lv_malloc_core(size_t size) { return heap_caps_malloc_prefer(size, 2, LV_CAPS_PSRAM, LV_CAPS_INT); }
void *lv_realloc_core(void *p, size_t new_size) { return heap_caps_realloc_prefer(p, new_size, 2, LV_CAPS_PSRAM, LV_CAPS_INT); }
void lv_free_core(void *p) { heap_caps_free(p); }

void lv_mem_monitor_core(lv_mem_monitor_t *mon_p) { (void)mon_p; }
lv_result_t lv_mem_test_core(void) { return LV_RESULT_OK; }
#endif
