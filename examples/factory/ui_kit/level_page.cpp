#include "level_page.h"

bool LevelPage::open(lv_obj_t *from, const char *title, const LevelScale &scale, int32_t value)
{
    return page_.open(from, title, [&](lv_obj_t *content) {
        if (controls_) controls_->forget();         /* a page before it in an app that closes: nobody calls left() */
        LevelControls::build(content, scale, value, listener_, controls_);
    });
}

void LevelPage::show(int32_t value)
{
    if (controls_) controls_->show(value);
}

/* Last: the listener may destroy this. */
void LevelPage::left()
{
    if (controls_) controls_->leave();
}
