#include "help_screen.h"

#include "ui_kit/cards.h"
#include "ui_kit/fonts.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/theme.h"
#include "ui_kit/try_build.h"

namespace help {

static constexpr int32_t BELOW_NAME = 4;
static constexpr size_t ROOM_FOR_WORDS = 8 * 1024;      /* one label, and drawing it */

static void add_card(lv_obj_t *page, const AppDescription &app)
{
    lv_obj_t *const card = ui_made(ui_create_card(page, nullptr));
    lv_obj_set_style_pad_row(card, BELOW_NAME, 0);
    lv_obj_t *const name = ui_made(ui_create_note(card, app.name));
    lv_obj_set_style_text_font(name, ui_body_font(), 0);
    lv_obj_set_style_text_color(name, UI_COLOR_TEXT_PRIMARY, 0);
    ui_made(ui_create_note(card, app.summary));
}

namespace {

class HelpScreen final : public AppScreen {
public:
    explicit HelpScreen(const AppRegistry &apps) : apps_(apps) {}

    void build(lv_obj_t *root) override
    {
        /* Made first: when it is needed, there is no memory to make it. */
        lv_obj_t *cut_off = nullptr;
        if (!ui_build_or_undo(root, [&cut_off](lv_obj_t *page) {
            cut_off = ui_made(ui_create_note(page, "Not enough memory to show all apps."));
        }, ROOM_FOR_WORDS)) throw std::bad_alloc();
        if (add_cards(root)) lv_obj_delete(cut_off);
        else lv_obj_move_to_index(cut_off, -1);
    }

private:
    /* false: the last ones are missing. Each card asks for its room, so the watch has some left for drawing them. */
    bool add_cards(lv_obj_t *root)
    {
        for (size_t i = 0; i < apps_.count(); i++) {
            const AppDescription &app = *apps_.at(i);
            if (!ui_build_or_undo(root, [&app](lv_obj_t *page) { add_card(page, app); })) return false;
        }
        return true;
    }

    const AppRegistry &apps_;
};

}   // namespace

std::unique_ptr<AppScreen> create_help_screen(const AppRegistry &apps) { return std::make_unique<HelpScreen>(apps); }

}   // namespace help
