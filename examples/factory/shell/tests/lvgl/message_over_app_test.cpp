#if defined(LVGL_HOST_TEST)
/**
 * @file  message_over_app_test.cpp
 * @brief A message of the shell stays, with the encoder and the keys, while the app below opens a page, asks something
 *        itself and is closed, in every order and with a finger or a key down.
 */
#include "nosy_app.h"
#include "ui_kit/sub_page.h"
#include "ui_kit/tests/lvgl/message_over_app.h"

enum class ShellTells { BeforeTheApp, OverTheApp };
enum class AppAsks { Never, InBuild, Later };
enum class ClosedBy { Shell, App, AnswerToTheApp };

struct Order {
    ShellTells shell;
    AppAsks asks;
    bool has_page;
    ScriptedInput ScriptedScreen::*held;        /* nullptr: nothing */
    ClosedBy closed_by;

    bool is_shell_on_top() const { return shell == ShellTells::OverTheApp || asks == AppAsks::Never; }
};

class AskingApp;
static AskingApp *s_asking = nullptr;
static bool s_asks_in_build = false;

class AskingApp final : public AppScreen {
public:
    explicit AskingApp(AppCloser &closer) : closer(closer) { s_asking = this; }
    ~AskingApp() override { s_asking = nullptr; }

    void build(lv_obj_t *content) override
    {
        button = lv_button_create(content);
        if (s_asks_in_build) ask();
    }
    void ask() { box.open("Question", "Close it?", { "Close the app", "Cancel" }); }
    void open_page() { page.open(button, "Page", [](lv_obj_t *content) { lv_button_create(content); }); }

    AppCloser &closer;
    lv_obj_t *button = nullptr;
    SubPage page;
    MessageBox box{ [this](size_t number) { if (number == 0) closer.close(); } };
};

static AppDescription asking_app()
{
    AppDescription app = fixture_app("asking");
    app.create = [](const AppContext &context) {
        AppInstance instance;
        instance.screen = std::make_unique<AskingApp>(context.closer);
        return instance;
    };
    return app;
}

/* The answer to the app's question, which may lie under the message of the shell. */
static void close_with_the_answer()
{
    lv_obj_t *const word = find_text(lv_layer_top(), "Close the app");
    lv_obj_send_event(lv_obj_get_parent(word), LV_EVENT_CLICKED, nullptr);
}

struct ShellWithMessage {
    LvglStage stage;
    FakeHeap heap;
    AppHost host{ stage, heap, NO_APPS };
    AppDescription app = asking_app();
    Question message;

    ShellWithMessage() { ui_set_default_group(stage.launcher_group); }

    void open_app(const Order &order)
    {
        if (order.shell == ShellTells::BeforeTheApp) message.tell();
        s_asks_in_build = order.asks == AppAsks::InBuild;
        EXPECT_TRUE(host.open(app));
        stage.screen.run(50);
        if (order.has_page) s_asking->open_page();
        if (order.asks == AppAsks::Later) s_asking->ask();
        if (order.shell == ShellTells::OverTheApp) message.tell();
        stage.screen.run(400);
    }

    void close_app(ClosedBy by)
    {
        if (by == ClosedBy::Shell) host.close_old_app();
        if (by == ClosedBy::App) s_asking->closer.close();
        if (by == ClosedBy::AnswerToTheApp) close_with_the_answer();
        stage.screen.run(300);
        EXPECT_TRUE(s_asking == nullptr);
        EXPECT_TRUE(host.current_app() == nullptr);
    }

    bool have_keys(lv_group_t *group)
    {
        return lv_indev_get_group(stage.screen.encoder.device) == group
               && lv_indev_get_group(stage.screen.keyboard.device) == group;
    }

    void expect_only_the_message()
    {
        EXPECT_EQ(messages_open(), 1u);
        EXPECT_EQ(message.heard, "");
        EXPECT_TRUE(lv_group_get_default() == stage.launcher_group);
        EXPECT_TRUE(have_keys(KeyHolder::group_with_keys()));
        EXPECT_TRUE(focused_by_keys() == button_with("OK"));
    }

    void answer()
    {
        if (message.box.is_open()) {
            stage.screen.press(stage.screen.encoder);
            stage.screen.lift(stage.screen.encoder);
        }
        stage.screen.run(300);
        EXPECT_EQ(message.heard, " 0");
        EXPECT_TRUE(have_keys(stage.launcher_group));
        EXPECT_TRUE(focused_by_keys() == stage.launcher_icon);
        EXPECT_EQ(stage.icon_taps, 0);
    }
};

static void go_through(const Order &order)
{
    ShellWithMessage shell;
    ScriptedScreen &screen = shell.stage.screen;
    shell.open_app(order);
    if (order.held) screen.press(screen.*order.held, 200, 5);
    shell.close_app(order.closed_by);
    shell.expect_only_the_message();
    if (order.held) screen.lift(screen.*order.held);
    screen.run(300);
    /* A key that went down on the app's message is not for the one that shows then. */
    if (!order.is_shell_on_top()) EXPECT_EQ(shell.message.heard, "");
    shell.answer();
}

TEST(message_of_the_shell_stays_whatever_the_app_below_does)
{
    ScriptedInput ScriptedScreen::*const nothing = nullptr;
    for (ShellTells shell : { ShellTells::BeforeTheApp, ShellTells::OverTheApp })
    for (AppAsks asks : { AppAsks::Never, AppAsks::InBuild, AppAsks::Later })
    for (bool has_page : { false, true })
    for (auto held : { nothing, &ScriptedScreen::finger, &ScriptedScreen::encoder, &ScriptedScreen::keyboard })
    for (ClosedBy by : { ClosedBy::Shell, ClosedBy::App, ClosedBy::AnswerToTheApp }) {
        if (by == ClosedBy::AnswerToTheApp && asks == AppAsks::Never) continue;
        go_through({ shell, asks, has_page, held, by });
    }
}
#endif /* LVGL_HOST_TEST */
