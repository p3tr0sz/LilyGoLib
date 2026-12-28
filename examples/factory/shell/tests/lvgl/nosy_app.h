/**
 * @file  nosy_app.h
 * @brief An app that listens to every event an app may listen to, on each of its widgets, and OpenApp, which
 *        opens it on real LVGL and checks after the close that it heard nothing once it was destroyed.
 */
#pragma once

#include "core/app/tests/app_fixture.h"
#include "core/app/tests/fake_heap.h"
#include "lvgl_stage.h"
#include "shell/app_host.h"
#include "tools/host_test.h"
#include "ui_kit/tests/lvgl/lvgl_memory.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

/* Kept outside the app, so that a call after its end is counted and not read from freed memory. */
struct Heard {
    bool is_alive = false;
    int destroyed = 0;
    std::vector<lv_event_code_t> alive, after_the_end;

    int while_alive(lv_event_code_t code) const
    {
        int times = 0;
        for (lv_event_code_t heard : alive) times += heard == code ? 1 : 0;
        return times;
    }
};
inline Heard s_heard;

struct NosyScript {
    std::function<void()> on_build = [] {};
    std::function<void()> on_end = [] {};               /* the app begins to go */
    std::function<void(lv_event_code_t)> on_field_event = [](lv_event_code_t) {};
};
inline NosyScript s_script;

class NosyApp;
inline NosyApp *s_app = nullptr;

class NosyApp final : public AppScreen {
public:
    explicit NosyApp(AppCloser &closer) : closer(closer)
    {
        s_app = this;
        s_heard.is_alive = true;
    }
    ~NosyApp() override
    {
        s_script.on_end();
        lv_label_set_text(label, "closing");        /* a destructor may still use its widgets */
        s_heard.is_alive = false;
        s_heard.destroyed++;
    }

    void build(lv_obj_t *content) override
    {
        root = content;
        lv_obj_set_layout(root, LV_LAYOUT_NONE);        /* the widgets have places of their own */
        label = lv_label_create(root);
        button = lv_button_create(root);
        lv_obj_set_size(button, 200, 150);
        lv_obj_align(button, LV_ALIGN_TOP_LEFT, 0, 0);
        make_field();
        tall = lv_obj_create(root);
        lv_obj_set_pos(tall, 0, 300);
        lv_obj_set_size(tall, 200, 2000);
        for (lv_obj_t *widget : { root, label, button, tall }) listen(widget, any_event_cb);
        s_script.on_build();
    }

    void make_field()
    {
        field = lv_textarea_create(root);
        lv_obj_set_size(field, 150, 100);
        lv_obj_align(field, LV_ALIGN_TOP_RIGHT, 0, 0);
        listen(field, field_event_cb);
    }

    void open_a_dropdown()
    {
        lv_obj_t *dropdown = lv_dropdown_create(root);
        dropdown_list = lv_dropdown_get_list(dropdown);
        listen(dropdown_list, any_event_cb);
        lv_dropdown_open(dropdown);
    }

    void listen_to(lv_obj_t *widget) { listen(widget, any_event_cb); }

    AppCloser &closer;
    lv_obj_t *root = nullptr, *label = nullptr, *button = nullptr, *field = nullptr, *tall = nullptr;
    lv_obj_t *dropdown_list = nullptr;

private:
    /* Everything check_architecture.py does not refuse, on the way up to the page too. */
    static void listen(lv_obj_t *widget, lv_event_cb_t callback)
    {
        lv_obj_add_flag(widget, LV_OBJ_FLAG_EVENT_BUBBLE);
        for (int code = LV_EVENT_ALL + 1; code < LV_EVENT_LAST; code++) {
            if (code != LV_EVENT_DELETE) lv_obj_add_event_cb(widget, callback, static_cast<lv_event_code_t>(code), nullptr);
        }
    }

    static void any_event_cb(lv_event_t *event)
    {
        (s_heard.is_alive ? s_heard.alive : s_heard.after_the_end).push_back(lv_event_get_code(event));
    }

    static void field_event_cb(lv_event_t *event)
    {
        any_event_cb(event);
        if (s_heard.is_alive && lv_event_get_target_obj(event) == s_app->field) s_script.on_field_event(lv_event_get_code(event));
    }
};

inline AppInstance create_nosy(const AppContext &context)
{
    AppInstance instance;
    instance.screen = std::make_unique<NosyApp>(context.closer);
    return instance;
}

/* LVGL gets no memory until the shell frees the reserve, and then no more than that. */
class ClosingWithoutMemory {
public:
    explicit ClosingWithoutMemory(FakeHeap &heap) : heap_(heap)
    {
        heap_.on_event = [this](const std::string &event) {
            if (event == "freed " + std::to_string(ClosingReserve::BYTES) + " large") shortage_.allow(ClosingReserve::BYTES);
        };
    }
    ~ClosingWithoutMemory() { heap_.on_event = [](const std::string &) {}; }

    /* A quarter: a later LVGL, or a look with more that changes, is noticed long before it is too little. */
    void expect_enough() const
    {
        EXPECT_EQ(shortage_.refused(), 0);
        EXPECT_TRUE(shortage_.most_held() > 0);
        EXPECT_TRUE(shortage_.most_held() < ClosingReserve::BYTES / 4);
    }

    size_t most_held() const { return shortage_.most_held(); }

private:
    FakeHeap &heap_;
    LvglShortage shortage_;
};

/* An open app that is closed by the test, which then checks what every close has to leave behind. */
class OpenApp {
public:
    explicit OpenApp(NosyScript script = NosyScript(), AppFrame frame = AppFrame::TitledPage)
    {
        s_script = script;
        s_heard = Heard();
        description.create = create_nosy;
        description.frame = frame;
        host.open(description);
        stage.screen.run(50);
        s_heard.alive.clear();
    }

    /* As the app asks for it. */
    void close()
    {
        close_by([] { s_app->closer.close(); });
    }

    /* Whatever is going on, and with LVGL's memory used up: it has the reserve, and that is far more than it takes. */
    void close_by(const std::function<void()> &way)
    {
        {
            ClosingWithoutMemory shortage(heap);
            way();
            stage.screen.run(20);
            shortage.expect_enough();
            lvgl_held = shortage.most_held();
        }
        expect_closed();
    }

    void expect_closed()
    {
        EXPECT_EQ(s_heard.destroyed, 1);
        EXPECT_TRUE(host.current_app() == nullptr);
        EXPECT_EQ(lv_obj_get_child_count(stage.tile), 0u);
        stage.screen.run(500);
        expect_silence();
    }

    void expect_silence()
    {
        std::string codes;
        for (lv_event_code_t code : s_heard.after_the_end) codes += std::to_string(code) + " ";
        EXPECT_STREQ(codes.c_str(), "");
    }

    LvglStage stage;
    FakeHeap heap;
    AppHost host{ stage, heap, NO_APPS };
    AppDescription description = fixture_app("nosy");
    size_t lvgl_held = 0;       /* the most at once, of what LVGL took anew to close it */
};
