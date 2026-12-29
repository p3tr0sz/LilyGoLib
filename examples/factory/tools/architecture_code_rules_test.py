#!/usr/bin/env python3
"""Tests of architecture_code_rules.py: each check finds what it should and leaves good code alone."""
import unittest

import architecture_code_rules as rules


def names(findings):
    return [finding.split()[0] for finding in findings]


class DeclaredByHand(unittest.TestCase):
    def declared(self, code):
        return [finding.split()[2] for finding in rules.check_declared_functions("ui_kit/toast.cpp", code)]

    def test_a_function_of_another_file(self):
        for code in ("void menu_show();", "extern void menu_show(void);", 'extern "C" void menu_show();',
                     "bool menu_show(int page);",
                     'extern "C" {\nvoid menu_show();\n}', "namespace {\nvoid menu_show(lv_obj_t *page);\n}",
                     "int menu_show(int);",
                     "[[noreturn]] void menu_show();", "const char *menu_show(const Page &page, int a = 1);",
                     "auto menu_show() -> int;",
                     "std::vector<int> menu_show(std::function<void(int)> done);", "void menu_show() noexcept;",
                     "lv_obj_t *menu_show(void (*done)(int));", "bool menu_show(unsigned int);",
                     "bool menu_show(int *page, long);", "#include <a.h>\n#define A(b) \\\n    b\nvoid menu_show();",
                     "void open() { extern void menu_show(); menu_show(); }",
                     "void menu_show();\nvoid f() { if (menu_show()) { f(); } }"):
            with self.subTest(code):
                self.assertEqual(self.declared(code), ["menu_show():"])

    def test_one_that_the_file_has_itself(self):
        for code in ("void show();\nvoid open() { show(); }\nvoid show() { }", "static void show();",
                     "namespace {\nint show(int a);\nint show(int a) { return a; }\n}",
                     "namespace page { void show(); }\nvoid page::show() { }",
                     "int show(int);\nint show(int a)\n{\n    return a;\n}",
                     "void show(); MACRO(x)\nvoid show() { }", "void show();\nMACRO(x)\nMACRO(y)\nvoid show()\n{\n}"):
            with self.subTest(code):
                self.assertEqual(self.declared(code), [])

    def test_what_declares_no_function(self):
        for code in ("Thing thing(other);", "const milliseconds LONG(20000);", "constexpr int AREA(WIDTH * HEIGHT);",
                     'Part part("speaker");',
                     "Thing thing(WIDTH * HEIGHT);", "Thing thing(&other, a + b);", "Thing thing(int(a));",
                     "Thing thing(new Other);",
                     "Thing thing(size(*other), (*other).b);", "extern const AppDescription app;", "extern void (*on_done)(int);",
                     "void (*on_done)(int);", "int count = size();",
                     "class A {\n    void show();\n    friend void hide();\n};", "using Show = void(int);",
                     "typedef void show_t(int);",
                     "LV_IMAGE_DECLARE(img_low);", "void A::show() { hide(); }", "// void show();\n/* void show(); */",
                     "#define SHOW void show();",
                     "template <class T> void show(T);", "A::A(int a) : a_(a), b_{ a } { show(); }",
                     'extern "C" void *__real_malloc(size_t bytes);',
                     "extern const lv_image_dsc_t img = one_pixel();", "bool operator==(const A &a, const A &b);"):
            with self.subTest(code):
                self.assertEqual(self.declared(code), [])

    def test_headers_and_tests_may(self):
        for name in ("ui_kit/toast.h", "ui_kit/tests/toast_test.cpp"):
            self.assertEqual(list(rules.check_declared_functions(name, "void menu_show();")), [], name)


class TasksAndClocks(unittest.TestCase):
    def test_a_task_of_its_own(self):
        tasks = lambda name, code: names(rules.check_tasks(name, "void f() { " + code + " }"))
        for name in ("apps/qr/ui/a.cpp", "services/radio/esp/driver.cpp", "core/memory/a.cpp", "ui_kit/a.cpp", "shell/a.cpp",
                     "ui_radio.cpp"):
            for code in ("std::thread worker(work);", "xTaskCreate(a, b);", "xTaskCreatePinnedToCore(a, b);", "std::async(work);",
                         "std::jthread worker(work);", "pthread_create(&a, 0, b, 0);"):
                self.assertEqual(tasks(name, code), ["own-task"], (name, code))
            for good in ("std::this_thread::yield();", "task_.start(work);", "std::thread::id caller;"):
                self.assertEqual(tasks(name, good), [], (name, good))
        for name in ("services/background_task/esp/start_task_esp.cpp", "services/radio/tests/radio_test.cpp",
                     "tools/fake_freertos.cpp"):
            self.assertEqual(tasks(name, "std::thread worker(work);"), [], name)

    def test_logic_reads_no_clock(self):
        clocks = lambda name, code="return millis();": names(rules.check_clock(name, "int f() { " + code + " }"))
        for name in ("services/radio/radio.cpp", "services/radio/last_call.h", "core/memory/uptime.cpp"):
            self.assertEqual(clocks(name), ["reads-a-clock"], name)
            self.assertEqual(clocks(name, "return clock_();"), [], name)
        for name in ("services/radio/esp/driver.cpp", "services/radio/sim/driver.cpp", "services/radio/hal/driver.cpp",
                     "core/time/clock.cpp",
                     "services/radio/tests/radio_test.cpp", "core/memory/tests/uptime_test.cpp", "ui_kit/hold.cpp",
                     "shell/dark.cpp"):
            self.assertEqual(clocks(name), [], name)

    def test_a_service_made_of_parts_named_after_clocks(self):
        code = "struct WholeClock { WholeClock() : clock(milliseconds), time(rtc, clock) {} };"
        self.assertEqual(list(rules.check_clock("services/clock/whole_clock.h", code)), [])


class QuestionsToTheSensor(unittest.TestCase):
    def asked(self, code, name="services/steps/esp/step_part_esp.cpp"):
        return [finding.split()[2] for finding in rules.check_sensor_driver(name, code)]

    def test_what_makes_the_sensor_answer(self):
        self.assertEqual(self.asked("return bhy2_get_fifo_ctrl(sizes, sensor.getDev()) == BHY2_OK;"), ["bhy2_get_fifo_ctrl:"])
        for function in ("bhy2_hif_get_parameter", "bhy2_get_sensor_info", "bhy2_set_fifo_wmark_wkup", "bhy2_klio_get_state",
                         "bhy2_perform_foc", "bhy2_hif_erase_flash", "bhi3_multi_tap_get_config", "bhi3_get_acc_foc"):
            for name in ("services/steps/esp/step_part_esp.cpp", "hal_interface.cpp", "apps/steps/ui/screen.cpp"):
                self.assertEqual(self.asked(f"void f() {{ {function} (a, b); }}", name), [f"{function}:"], name)

    def test_that_is_seen_however_it_is_written(self):
        for code in ("auto *ask = &bhy2_get_fifo_ctrl; ask(sizes, dev);", "(bhy2_get_fifo_ctrl)(sizes, dev);",
                     "#define ASK bhy2_get_fifo_ctrl\nASK(sizes, dev);", "Question ask{ bhy2_get_fifo_ctrl };"):
            self.assertEqual(self.asked(code), ["bhy2_get_fifo_ctrl:"], code)

    def test_what_leaves_nothing_behind(self):
        for code in ("bhy2_parse_step_counter(data);", "bhy2_parse_quaternion(data, &raw);",
                     "bhy2_hif_req_and_get_hw_timestamp(&now, hif);", "struct bhy2_data_xyz xyz; use(xyz);",
                     "bhy2_is_sensor_available(52, dev);", "bhy2_get_interrupt_status(&status, dev);", "struct bhy2_sensor_info info;",
                     "bhy2_register_fifo_parse_callback(52, f, this, dev);", "bhy2_set_virt_sensor_cfg(52, 1, 0, dev);",
                     "bhi3_multi_tap_parse_data(data, &taps);", "union bhy2_soft_passthrough_conf conf;"):
            self.assertEqual(self.asked(code), [], code)
        self.assertEqual(self.asked("bhy2_get_fifo_ctrl(a, b);", "services/steps/tests/a_test.cpp"), [])


class NothingIsDrawnInWiring(unittest.TestCase):
    def drawn(self, code, name="wiring/lamp_wiring.cpp"):
        return [finding.split()[2] for finding in rules.check_wiring(name, code)]

    def test_a_widget_or_a_style(self):
        self.assertEqual(self.drawn("lv_obj_t *a = lv_label_create(b); lv_obj_create(c);"), ["lv_label_create():", "lv_obj_create():"])
        self.assertEqual(self.drawn("lv_obj_set_style_bg_color(a, b, 0); lv_obj_add_style(a, &c, 0);"),
                         ["lv_obj_add_style():", "lv_obj_set_style_bg_color():"])
        self.assertEqual(self.drawn("static lv_style_t c; lv_style_init(&c); lv_style_set_bg_color(&c, b);"),
                         ["lv_style_init():", "lv_style_set_bg_color():"])
        self.assertEqual(self.drawn("ui_create_card(page);"), ["ui_create_card():"])

    def test_what_connects(self):
        self.assertEqual(self.drawn("lv_timer_create(poll_cb, 250, nullptr); lv_group_create(); LampParts parts{ ui_create_card };"), [])

    def test_the_folders_that_draw(self):
        for name in ("shell/lamp_page.cpp", "ui_kit/lamp.cpp", "ui_lamp.cpp", "apps/lamp/ui/screen.cpp"):
            self.assertEqual(self.drawn("lv_label_create(a);", name), [], name)


class TestsThatCheckNothing(unittest.TestCase):
    def test_one_without_a_check(self):
        for code in ("TEST(nothing) {}", "TEST(checks_a) { open(); }", "#include <cassert>\nTEST(nothing) {}",
                     "#if 0\nTEST(a) { EXPECT_TRUE(b); }\n#endif\nTEST(nothing) {}"):
            self.assertEqual(names(rules.check_test_file("core/app/tests/a_test.cpp", code)), ["checks-nothing"], code)

    def test_one_that_checks_or_calls_what_does(self):
        for code in ("TEST(a) { EXPECT_EQ(b, c); }", "TEST(a) { expect_text(b, c); }", "TEST(a) { closes_properly<Screen>(); }",
                     "TEST(a) { assert(b); }", "void fail(int row) {}\nTEST(a) { if (b) fail(1); }", "int no_test_here;"):
            self.assertEqual(list(rules.check_test_file("core/app/tests/a_test.cpp", code)), [], code)


if __name__ == "__main__":
    unittest.main()
