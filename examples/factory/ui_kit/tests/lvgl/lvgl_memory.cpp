#if defined(LVGL_HOST_TEST)
/* What LVGL asks for with LV_STDLIB_CUSTOM. The C library is behind it, so the address sanitizer sees every use
 * after free. */
#include "ui_kit/tests/lvgl/lvgl_memory.h"

#include "ui_kit/hold_to_confirm.h"     /* brings LVGL, which tests may not include themselves */

#include <cstdlib>

extern "C" size_t __sanitizer_get_allocated_size(const volatile void *block);

static bool s_is_short = false;
static int s_refused = 0;

LvglShortage::LvglShortage()
{
    s_is_short = true;
    s_refused = 0;
}
LvglShortage::~LvglShortage() { s_is_short = false; }
int LvglShortage::refused() const { return s_refused; }

static void *refuse()
{
    s_refused++;
    return nullptr;
}

extern "C" {

void lv_mem_init(void) {}
void lv_mem_deinit(void) {}
lv_mem_pool_t lv_mem_add_pool(void *, size_t) { return nullptr; }
void lv_mem_remove_pool(lv_mem_pool_t) {}
void lv_mem_monitor_core(lv_mem_monitor_t *) {}
lv_result_t lv_mem_test_core(void) { return LV_RESULT_OK; }

void *lv_malloc_core(size_t size) { return s_is_short ? refuse() : malloc(size); }
void lv_free_core(void *block) { free(block); }

void *lv_realloc_core(void *block, size_t size)
{
    if (s_is_short && size > (block ? __sanitizer_get_allocated_size(block) : 0)) return refuse();
    return realloc(block, size);
}

}   // extern "C"
#endif /* LVGL_HOST_TEST */
