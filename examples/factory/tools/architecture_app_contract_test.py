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


class PartsMadeForIt(unittest.TestCase):
    def test_a_changeable_static_is_named(self):
        self.assertEqual([finding.split()[:3] for finding in contract.check_app_file("apps/qr/ui/a.cpp", "static int count;")],
                         [["changeable-static", "apps/qr/ui/a.cpp", "count:"]])

    def test_a_timer_of_its_own(self):
        self.assertEqual(app_file("void f() { timer_ = lv_timer_create(cb, 50, this); }"), ["own-timer"])
        self.assertEqual(app_file("void f() { lv_timer_delete(timer); }"), [])

    def test_a_resource_list_from_nowhere(self):
        for code in ("extern const app_resource_t *const parts[];", "extern app_resource_t const *const parts[];",
                     "extern app_resource_t part;"):
            self.assertEqual(app_file(code), ["resource-list"], code)
        self.assertEqual(app_file("AppDescription f(const app_resource_t *const *resources);"), [])

    def test_logic_reads_no_clock(self):
        clocks = ("time(nullptr)", "std::time(0)", "millis()", "lv_tick_get()", "std::chrono::steady_clock::now()", "esp_timer_get_time()",
                  "milliseconds_since_start()", "clock()", "std::clock()", "xTaskGetTickCount()", "a > time(&now)", "else_ ? 0 : ::time(nullptr)",
                  "time(static_cast<time_t *>(nullptr))")
        for clock in clocks:
            for folder in ("domain", "application"):
                self.assertEqual(app_file(f"int f() {{ return {clock}; }}", f"apps/qr/{folder}/a.cpp"), ["reads-a-clock"], clock)
            self.assertEqual(app_file(f"int f() {{ return {clock}; }}"), [], clock)
        for good in ("now_()", "plan.time(3)", "run_time(3)", "plan->time()", "wait_time()", "time(rtc, clock)", "clock(milliseconds)"):
            self.assertEqual(app_file(f"int f() {{ return {good}; }}", "apps/qr/domain/a.cpp"), [], good)

    def test_the_clock_that_is_handed_in_may_be_named_clock(self):
        code = "bool is_over(uint32_t end, Clock clock) { return clock() - end < LIMIT; }"
        for handed_in in ("Clock clock", "const Clock &clock", "Clock& clock"):
            self.assertEqual(app_file(code.replace("Clock clock", handed_in), "apps/qr/domain/a.cpp"), [], handed_in)
        self.assertEqual(app_file(code + " int f() { return millis(); }", "apps/qr/domain/a.cpp"), ["reads-a-clock"])

    def test_a_method_named_as_a_clock_is_none(self):
        for code in ("struct Lap { uint32_t time() const; };", "uint32_t Lap::time() const { return end_ - start_; }",
                     "struct Lap { virtual int time() = 0; };", "struct Laps { uint32_t time(int lap) const; };",
                     "uint32_t Laps::time(int lap) const { return laps_[lap]; }", "struct Lap { uint32_t millis() const; };"):
            self.assertEqual(app_file(code, "apps/stopwatch/domain/lap.h"), [], code)

    def test_a_wait_that_follows_the_time_of_day(self):
        waits = lambda name, code: rules(contract.check_timed_wait(name, code))
        for code in ("changed_.wait_for(lock, limit, done);", "changed->wait_until(lock, end);", "changed.wait_for(*lock, limit, done);",
                     "changed.wait_for(guard.lock, limit);", "changed.wait_for(guard.lock(), limit);",
                     "pthread_cond_timedwait(&changed, &mutex, &end);"):
            self.assertEqual(waits("services/radio/radio.cpp", code), ["wait-follows-the-time-of-day"])
            self.assertEqual(waits("web_requests.cpp", code), ["wait-follows-the-time-of-day"])
            self.assertEqual(waits("core/time/steady_wait.h", code), [])
            self.assertEqual(waits("core/time/tests/steady_wait_test.cpp", code), [])
            self.assertEqual(waits("tools/audio_player_host/fake_freertos.cpp", code), [])
        for code in ("steady_wait(changed_, lock, limit, done);", "stop.wait_for(milliseconds(5));", "changed_.wait(lock, done);",
                     "stop.wait_for(std::min(a, b));", "stop.wait_for(duration<int, std::milli>(5));",
                     "bool Run::wait_for(milliseconds time) {}"):
            self.assertEqual(waits("services/radio/radio.cpp", code), [], code)


class WholeApp(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.write("qr_code_app.cpp", '// Shows a text as a code.\nconstexpr AppDescription app = { "qr-code", "QR Code" };')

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

    def test_an_id_that_is_a_function_of_the_c_library_has_another_namespace(self):
        in_alarm, in_alarms = "namespace alarm {\nint f();\n}", "namespace alarms {\nint f();\n}"
        for app in ("alarm", "alarms"):
            self.write(f"{app}_app.cpp", "", app=app)
        self.assertEqual(self.namespace("domain/a.cpp", in_alarms, app="alarm"), [])
        self.assertEqual(self.namespace("domain/a.cpp", in_alarm, app="alarm"), ["app-namespace"])
        self.assertEqual(self.namespace("domain/a.cpp", in_alarms), ["app-namespace"])
        self.assertEqual(self.namespace("domain/a.cpp", in_alarms, app="alarms"), ["app-namespace"])

    def test_a_namespace_inside_it_has_any_name(self):
        self.assertEqual(self.namespace("domain/a.h", "namespace qr_code {\nnamespace detail {\nint f();\n}\n}"), [])

    def test_nothing_is_beside_it(self):
        right = "namespace qr_code {\nint f() { return 1; }\n}\n"
        for bad in ("int g();", "int g() { return 2; }", "namespace {\nint g();\n}", "struct Card { int a; };", "enum class Kind { a };",
                    "namespace qr_codes {\n}"):
            for code in (right + bad, bad + "\n" + right, right + bad + "\n" + right):
                self.assertEqual(self.namespace("domain/a.cpp", code), ["app-namespace"], code)
        for good in ("#include <a.h>\n#define A(b) \\\n    b\n#if A\n", "struct lv_obj_t;", "class Clock;", "using core::Clock;",
                     "LV_IMG_DECLARE(img_qrcode);", "extern const app_resource_t *const parts[];", "static_assert(sizeof(int) == 4);"):
            self.assertEqual(self.namespace("ui/a.cpp", good + "\n" + right + good), [], good)

    def test_what_others_use_may_be_outside(self):
        self.assertEqual(self.namespace("qr_code_app.cpp", "extern const AppDescription app;"), [])
        self.assertEqual(self.namespace("web/routes.h", "extern const web_tool_t web_tool_qr;"), [])
        handed_over = "const web_tool_t web_tool_qr = { qr_code::CAPS, NULL };"
        self.assertEqual(self.namespace("web/routes.cpp", "namespace qr_code {\n}" + handed_over), [])
        self.assertEqual(self.namespace("web/routes.cpp", "bool handle();" + handed_over), ["app-namespace"])
        self.assertEqual(self.namespace("qr_code_app.cpp", "namespace other {\n}"), ["app-namespace"])

    def test_the_folder_is_named_as_the_id(self):
        self.assertEqual(self.folder(), [])
        self.write("qr_code_app.cpp", '// Shows a text as a code.\nconstexpr AppDescription app = { "qr", "QR Code" };')
        self.assertEqual(self.folder(), ["app-id"])
        self.write("application/app_id.h", '/* not "qr-code" yet */ constexpr char APP_ID[] = "qr";')
        self.assertEqual(self.folder(), ["app-id"])
        self.write("application/app_id.h", 'constexpr char APP_ID[] = "qr-code";')
        self.assertEqual(self.folder(), [])

    def test_the_description_opens_with_what_the_app_is_for(self):
        code = '#include "a.h"\nconstexpr AppDescription app = { "qr-code" };  // a code\n'
        for opening in ("/**\n * @brief Shows a text as a code.\n */\n", "\n// Shows a text.\n", "//\n// Shows a text.\n"):
            self.write("qr_code_app.cpp", opening + code)
            self.assertEqual(self.folder(), [], opening)
        for opening in ("", "/* */\n", "//\n", "#pragma once\n// Shows a text.\n"):
            self.write("qr_code_app.cpp", opening + code)
            self.assertEqual(self.folder(), ["no-opening-comment"], opening)

    def test_an_app_with_a_screen_is_closed_in_a_test(self):
        self.write("ui/screen.cpp", "")
        self.assertEqual(self.folder(), ["never-closed-in-a-test"])
        self.write("tests/screen_test.cpp", "closes_properly<Screen>();")
        self.assertEqual(self.folder(), ["never-closed-in-a-test"])
        self.write("tests/lvgl/open_screen.h", "// closes_properly<Screen>();\n/* closes_properly */ say(\"closes_properly\");")
        self.assertEqual(self.folder(), ["never-closed-in-a-test"])
        self.write("tests/lvgl/open_screen.h", "closes_properly<Screen>();")
        self.assertEqual(self.folder(), [])

    def test_an_old_app_of_which_only_parts_are_here_is_left_alone(self):
        self.write("ui/screen.cpp", "", app="monitor")
        self.assertEqual(self.folder("monitor"), [])
        self.assertEqual(self.namespace("ui/screen.cpp", "int f();", app="monitor"), [])


if __name__ == "__main__":
    unittest.main()
