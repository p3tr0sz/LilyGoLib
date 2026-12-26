#!/usr/bin/env python3
"""Tests of architecture_app_contract.py: each check finds what it should and leaves good code alone."""
import tempfile
import unittest
from pathlib import Path

import architecture_app_contract as contract


def rules(findings):
    return [finding.split()[0] for finding in findings]


def app_file(code, name="apps/qr/ui/a.cpp"):
    return rules(contract.check_app_file(name, code))


class ChangeableStatics(unittest.TestCase):
    def test_a_variable_at_file_level_or_in_a_namespace(self):
        for code in ("static int count;", "int count = 0;", "namespace {\nThing count;\n}", "Thing count{ 1 };",
                     "namespace qr {\nnamespace {\nstd::vector<int> count = { 1, 2 };\n}\n}", "inline int count = 3;",
                     "static const char *count = nullptr;", "std::atomic<int> count{ 0 };", "int count[4][2] = {};",
                     "static std::function<void()> count;", "static void (*count)(int) = nullptr;",
                     "void f() {}\nint count = 1;", "struct A { int a; };\nint count;", "#include <a.h>\nint count;",
                     "bool operator==(A a, A b) { return false; }\nint count;", "static Thing &count = thing();"):
            with self.subTest(code):
                self.assertEqual(contract.changeable_statics(code), ["count"])

    def test_one_in_a_function_or_a_class(self):
        self.assertEqual(contract.changeable_statics("int f()\n{\n    static int calls = 0;\n    return calls++;\n}"), ["calls"])
        self.assertEqual(contract.changeable_statics("class A {\n    static A *open_;\n    int b;\n};"), ["open_"])
        self.assertEqual(contract.changeable_statics("void f() { thread_local int depth; }"), ["depth"])
        self.assertEqual(contract.changeable_statics("void f() { static Thing s_thing(1, 2); }"), ["s_thing"])

    def test_constants_functions_and_members_are_fine(self):
        for code in ("static constexpr int COUNT = 3;", "static const char *const NAMES[] = { a, b };", "const int COUNT = 3;",
                     "constexpr AppDescription app = {\n    a, b,\n};", "extern const AppDescription app;",
                     "static constexpr const char *NAME = a;", "static AppInstance create(const AppContext &context)\n{\n    int a = 1;\n}",
                     "AppInstance create(const AppContext &);", "class A {\n    int count_ = 0;\n    static void back_cb(lv_event_t *event);\n};",
                     "using Names = std::vector<int>;", "enum class Kind { One, Two };", "LV_IMG_DECLARE(img_qrcode);",
                     "Screen::Screen(int a) : a_(a), b_{ a } { build(); }", "static void (*const DO[])(int) = { a };",
                     "void f() { static const Thing thing(1); int a; a = 3; }", "bool operator<(A a, A b) { return a.b < b.b; }",
                     "static std::string text(const std::map<int, int> &all) { return {}; }", "namespace qr {\n}"):
            with self.subTest(code):
                self.assertEqual(contract.changeable_statics(code), [])

    def test_the_finding_names_it(self):
        self.assertEqual([finding.split()[:3] for finding in contract.check_app_file("apps/qr/ui/a.cpp", "static int count;")],
                         [["changeable-static", "apps/qr/ui/a.cpp", "count:"]])


class PartsMadeForIt(unittest.TestCase):
    def test_a_task_of_its_own(self):
        for code in ("std::thread worker(work);", "xTaskCreate(a, b);", "xTaskCreatePinnedToCore(a, b);", "std::async(work);"):
            self.assertIn("own-task", app_file("void f() { " + code + " }"), code)
        self.assertEqual(app_file("void f() { std::this_thread::yield(); task_.start(work); }"), [])

    def test_a_timer_of_its_own(self):
        self.assertEqual(app_file("void f() { timer_ = lv_timer_create(cb, 50, this); }"), ["own-timer"])
        self.assertEqual(app_file("void f() { lv_timer_delete(timer); }"), [])

    def test_a_resource_list_from_nowhere(self):
        self.assertEqual(app_file("extern const app_resource_t *const bluetooth_app_resources[];"), ["resource-list"])
        self.assertEqual(app_file("AppDescription f(const app_resource_t *const *resources);"), [])

    def test_logic_reads_no_clock(self):
        clocks = ("time(nullptr)", "std::time(0)", "millis()", "lv_tick_get()", "std::chrono::steady_clock::now()", "esp_timer_get_time()")
        for clock in clocks:
            for folder in ("domain", "application"):
                self.assertEqual(app_file(f"int f() {{ return {clock}; }}", f"apps/qr/{folder}/a.cpp"), ["reads-a-clock"], clock)
            self.assertEqual(app_file(f"int f() {{ return {clock}; }}"), [], clock)
        for good in ("now_()", "plan.time(3)", "run_time(3)", "plan->time()", "wait_time()"):
            self.assertEqual(app_file(f"int f() {{ return {good}; }}", "apps/qr/domain/a.cpp"), [], good)

    def test_a_wait_that_follows_the_time_of_day(self):
        waits = lambda name, code: rules(contract.check_timed_wait(name, code))
        for code in ("changed_.wait_for(lock, limit, done);", "changed->wait_until(lock, end);"):
            self.assertEqual(waits("services/radio/radio.cpp", code), ["wait-follows-the-time-of-day"])
            self.assertEqual(waits("web_requests.cpp", code), ["wait-follows-the-time-of-day"])
            self.assertEqual(waits("core/time/steady_wait.h", code), [])
            self.assertEqual(waits("core/time/tests/steady_wait_test.cpp", code), [])
            self.assertEqual(waits("tools/audio_player_host/fake_freertos.cpp", code), [])
        for code in ("steady_wait(changed_, lock, limit, done);", "stop.wait_for(milliseconds(5));", "changed_.wait(lock, done);",
                     "bool Run::wait_for(milliseconds time) {}"):
            self.assertEqual(waits("services/radio/radio.cpp", code), [], code)


class WholeApp(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.write("qr_code_app.cpp", 'constexpr AppDescription app = { "qr-code", "QR Code" };')

    def write(self, name, text, app="qr-code"):
        path = self.root / "apps" / app / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def folder(self, app="qr-code"):
        return rules(contract.check_app_folder(self.root, app))

    def namespace(self, name, code, app="qr-code"):
        return rules(contract.check_namespace(self.root, f"apps/{app}/{name}", code))

    def test_everything_is_in_the_namespace_of_the_app(self):
        for good in ("namespace qr_code {\nint f();\n}", "namespace qr_code::text {\n}", "namespace qr_code {\nnamespace {\n}\n}"):
            self.assertEqual(self.namespace("domain/a.cpp", good), [], good)
        for bad in ("int f();", "namespace {\nint f();\n}", "namespace qr {\n}", "namespace qr_code {\n}\nnamespace other {\n}"):
            self.assertEqual(self.namespace("domain/a.cpp", bad), ["app-namespace"], bad)

    def test_what_others_use_may_be_outside(self):
        self.assertEqual(self.namespace("qr_code_app.cpp", "extern const AppDescription app;"), [])
        self.assertEqual(self.namespace("web/routes.h", "extern const web_tool_t web_tool_qr;"), [])
        self.assertEqual(self.namespace("web/routes.cpp", "const web_tool_t web_tool_qr = {};"), ["app-namespace"])
        self.assertEqual(self.namespace("qr_code_app.cpp", "namespace other {\n}"), ["app-namespace"])

    def test_the_folder_is_named_as_the_id(self):
        self.assertEqual(self.folder(), [])
        self.write("qr_code_app.cpp", 'constexpr AppDescription app = { "qr", "QR Code" };')
        self.assertEqual(self.folder(), ["app-id"])
        self.write("application/app_id.h", 'constexpr char APP_ID[] = "qr-code";')
        self.assertEqual(self.folder(), [])

    def test_an_app_with_a_screen_is_closed_in_a_test(self):
        self.write("ui/screen.cpp", "")
        self.assertEqual(self.folder(), ["never-closed-in-a-test"])
        self.write("tests/screen_test.cpp", "closes_properly<Screen>();")
        self.assertEqual(self.folder(), ["never-closed-in-a-test"])
        self.write("tests/lvgl/open_screen.h", "closes_properly<Screen>();")
        self.assertEqual(self.folder(), [])

    def test_an_old_app_of_which_only_parts_are_here_is_left_alone(self):
        self.write("ui/screen.cpp", "", app="monitor")
        self.assertEqual(self.folder("monitor"), [])
        self.assertEqual(self.namespace("ui/screen.cpp", "int f();", app="monitor"), [])


if __name__ == "__main__":
    unittest.main()
