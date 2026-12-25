/**
 * @file  editor_screen.h
 * @brief The screen of boards with keys or a small touch screen: a template fills the text field, and
 *        what is in the field becomes the code.
 */
#pragma once

#include "apps/qr-code/domain/qr_template.h"
#include "code_card.h"
#include "core/app/app_instance.h"
#include "listener.h"

class EditorScreen final : public AppScreen {
public:
    explicit EditorScreen(const WatchInfo &watch) : watch_(watch) {}
    ~EditorScreen() override;

    void build(lv_obj_t *root) override;

private:
    struct ObjectDeleter {
        void operator()(lv_obj_t *object) const { lv_obj_delete(object); }
    };

    static void picked_cb(lv_event_t *event);
    static void update_cb(lv_event_t *event);
    static void field_cb(lv_event_t *event);

    void build_code_card(lv_obj_t *root);
    void build_content_card(lv_obj_t *root);
    lv_obj_t *build_field(lv_obj_t *card);
    void build_touch_keyboard();
    void load(QrTemplate kind);
    void take_over_field();
    void show_field();
    void field_clicked();
    void typing_ended();

    const WatchInfo &watch_;
    QrText content_;
    CodeCard card_;
    lv_obj_t *field_ = nullptr;
    std::unique_ptr<lv_obj_t, ObjectDeleter> touch_keyboard_;   /* on the screen, not on the page */
    Listener picked_;
    Listener update_;
    Listener field_events_;     /* these three last, so they end before what they use */
};
