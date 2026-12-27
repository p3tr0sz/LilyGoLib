#if defined(LVGL_HOST_TEST)
/* What LVGL asks for with LV_STDLIB_CUSTOM. The C library is behind it, so the address sanitizer sees every use
 * after free. */
#include "ui_kit/tests/lvgl/lvgl_memory.h"

#include "core/memory/memory_room.h"
#include "ui_kit/hold_to_confirm.h"     /* brings LVGL, which tests may not include themselves */

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <unordered_map>

extern "C" size_t __sanitizer_get_allocated_size(const volatile void *block);

/* What LVGL took since the shortage began. */
static struct {
    bool is_on = false;
    int refused = 0;
    size_t allowed = 0, held = 0, most_held = 0;
    std::unordered_map<void *, size_t> blocks;
    size_t unlucky_size = 0;
    int before_unlucky = 0;
} s_new;

static size_t s_blocks = 0;

size_t lvgl_blocks() { return s_blocks; }

LvglShortage::LvglShortage()
{
    s_new = {};
    s_new.is_on = true;
}
LvglShortage::~LvglShortage() { s_new = {}; }
int LvglShortage::refused() const { return s_new.refused; }
void LvglShortage::allow(size_t bytes) { s_new.allowed = bytes; }
size_t LvglShortage::most_held() const { return s_new.most_held; }
void LvglShortage::refuse_one_like(const void *block, int before)
{
    s_new.unlucky_size = __sanitizer_get_allocated_size(block);
    s_new.before_unlucky = before;
}

static bool is_unlucky(size_t size)
{
    if (!s_new.is_on || !size || size != s_new.unlucky_size || s_new.before_unlucky-- > 0) return false;
    s_new.unlucky_size = 0;
    return true;
}

static bool is_refused(size_t size)
{
    if (!is_unlucky(size) && (!s_new.is_on || s_new.held + size <= s_new.allowed)) return false;
    s_new.refused++;
    return true;
}

static void *hold(void *block, size_t size)
{
    if (!s_new.is_on) return block;
    s_new.blocks[block] = size;
    s_new.held += size;
    s_new.most_held = std::max(s_new.most_held, s_new.held);
    return block;
}

static bool let_go(void *block)
{
    const auto known = s_new.blocks.find(block);
    if (known == s_new.blocks.end()) return false;
    s_new.held -= known->second;
    s_new.blocks.erase(known);
    return true;
}

/* The old block is there until the new one is filled, so both count for a moment. */
static void *grow(void *block, size_t size)
{
    void *const grown = lv_malloc_core(size);
    if (!grown || !block) return grown;
    memcpy(grown, block, __sanitizer_get_allocated_size(block));
    lv_free_core(block);
    return grown;
}

static void *shrink(void *block, size_t size)
{
    const bool is_new = let_go(block);
    void *const shrunk = realloc(block, size);
    return is_new ? hold(shrunk, size) : shrunk;
}

/* The question before the work. Not a refused request: LVGL did not ask. */
void *memory_trial_block(HeapToAsk, size_t bytes)
{
    const bool has_room = !s_new.is_on || s_new.held + bytes <= s_new.allowed;
    return has_room ? malloc(bytes) : nullptr;
}

extern "C" {

void lv_mem_init(void) {}
void lv_mem_deinit(void) {}
lv_mem_pool_t lv_mem_add_pool(void *, size_t) { return nullptr; }
void lv_mem_remove_pool(lv_mem_pool_t) {}
void lv_mem_monitor_core(lv_mem_monitor_t *) {}
lv_result_t lv_mem_test_core(void) { return LV_RESULT_OK; }

void *lv_malloc_core(size_t size)
{
    if (is_refused(size)) return nullptr;
    s_blocks++;
    return hold(malloc(size), size);
}

void lv_free_core(void *block)
{
    if (block) s_blocks--;
    let_go(block);
    free(block);
}

void *lv_realloc_core(void *block, size_t size)
{
    const bool is_larger = !block || size > __sanitizer_get_allocated_size(block);
    return is_larger ? grow(block, size) : shrink(block, size);
}

}   // extern "C"
#endif /* LVGL_HOST_TEST */
