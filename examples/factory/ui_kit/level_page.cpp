#include "level_page.h"

#include <utility>

bool LevelPage::open(lv_obj_t *from, const char *title, const LevelScale &scale, int32_t value)
{
    return page_.open(from, title, [&](lv_obj_t *content) {
        controls_ = LevelControls::build(content, scale, value, listener_);
    });
}

void LevelPage::show(int32_t value)
{
    if (controls_) controls_->show(value);
}

/* Last: the listener may destroy this. */
void LevelPage::left()
{
    if (LevelControls *const controls = std::exchange(controls_, nullptr)) controls->leave();
}
