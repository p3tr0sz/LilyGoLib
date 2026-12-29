#!/usr/bin/env python3
"""Tests of check_architecture.py: each rule finds what it should and leaves good code alone."""
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import check_architecture as checker
from architecture_known import Known
from architecture_layers import NOT_PUBLIC_YET

FILES = {
    "core/app/app_description.h": "",
    "core/memory/ram_ledger.h": "",
    "core/time/clock.h": "",
    "ui_kit/card.h": "",
    "services/radio/radio.h": "",
    "services/radio/channels.h": "",
    "services/radio/esp/driver.h": "",
    "services/radio/hal/driver.h": "",
    "services/radio/sim/driver.h": "",
    "services/radio/tests/fake_radio.h": "",
    "wiring/radio_wiring.h": "",
    "apps/qr/domain/code.h": "",
    "apps/qr/ui/screen.h": "",
    "apps/qr/infrastructure/file.h": "",
    "apps/qr/web/routes.h": "",
    "apps/other/domain/thing.h": "",
    "apps/other/ui/screen.h": "",
    "apps/scan/application/scanner.h": "",
    "ui_kit/tests/lvgl/scripted_screen.h": "",
    "shell/app_host.h": "",
    "web_tools.h": "",
    "web_server.h": "",
    "hal_interface.h": "",
}


class ArchitectureRules(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.root, checker.ROOT = checker.ROOT, Path(self.folder.name)
        for name, text in FILES.items():
            path = checker.ROOT / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)

    def tearDown(self):
        checker.ROOT = self.root
        self.folder.cleanup()

    def refused(self, name, *headers):
        """The headers a file at `name` may not include."""
        text = "".join(f"#include {header}\n" for header in headers)
        return [finding.split(": ")[0].split()[2] for finding in checker.check_includes(name, text)]

    def test_domain_is_plain_cpp(self):
        self.assertEqual(self.refused("apps/qr/domain/code.cpp", '"code.h"', "<string>"), [])
        self.assertEqual(self.refused("apps/qr/domain/code.cpp", "<lvgl.h>", "<SD.h>", "<sys/stat.h>",
                                      '"../../../core/app/app_description.h"', '"../ui/screen.h"'),
                         ["lvgl.h", "SD.h", "sys/stat.h", "../../../core/app/app_description.h", "../ui/screen.h"])

    def test_app_never_includes_another_app(self):
        for folder in ("domain", "application", "infrastructure", "ui", "web"):
            self.assertEqual(len(self.refused(f"apps/qr/{folder}/a.cpp", '"../../other/domain/thing.h"')), 1, folder)
        self.assertEqual(len(self.refused("apps/qr/qr_app.cpp", '"../other/domain/thing.h"')), 1)

    def test_application_reaches_hardware_only_through_services(self):
        self.assertEqual(self.refused("apps/qr/application/a.cpp", '"../domain/code.h"', '"core/time/clock.h"'), [])
        self.assertEqual(self.refused("apps/qr/application/a.cpp", '"hal_interface.h"', "<WiFi.h>", "<lvgl.h>",
                                      '"../infrastructure/file.h"', '"../ui/screen.h"', '"../web/routes.h"'),
                         ["hal_interface.h", "WiFi.h", "lvgl.h", "../infrastructure/file.h", "../ui/screen.h", "../web/routes.h"])

    def test_infrastructure_has_hardware_but_no_screen(self):
        self.assertEqual(self.refused("apps/qr/infrastructure/file.cpp", '"file.h"', '"../domain/code.h"', "<SD.h>",
                                      '"hal_interface.h"', '"services/radio/radio.h"'), [])
        self.assertEqual(self.refused("apps/qr/infrastructure/file.cpp", "<lvgl.h>", '"../ui/screen.h"', '"../web/routes.h"',
                                      '"ui_kit/card.h"'),
                         ["lvgl.h", "../ui/screen.h", "../web/routes.h", "ui_kit/card.h"])

    def test_only_the_public_header_of_a_service(self):
        self.assertEqual(self.refused("apps/qr/application/a.cpp", '"../../../services/radio/radio.h"',
                                      '"../../../services/radio/esp/driver.h"'),
                         ["../../../services/radio/esp/driver.h"])

    def test_ui_has_no_hardware_or_web(self):
        self.assertEqual(self.refused("apps/qr/ui/screen.cpp", "<lvgl.h>", '"../../../ui_kit/card.h"', "<WiFi.h>",
                                      '"../../../hal_interface.h"', '"../../../web_tools.h"'),
                         ["WiFi.h", "../../../hal_interface.h", "../../../web_tools.h"])

    def test_ui_does_not_reach_around_the_application(self):
        for name in ("apps/qr/ui/screen.cpp", "apps/scan/ui/screen.cpp"):
            with self.subTest(name):
                app = name.rsplit("/", 2)[0]
                for folder in ("infrastructure", "web"):
                    header = checker.ROOT / app / folder / "part.h"
                    header.parent.mkdir(parents=True, exist_ok=True)
                    header.write_text("")
                self.assertEqual(self.refused(name, '"../infrastructure/part.h"', '"../web/part.h"'),
                                 ["../infrastructure/part.h", "../web/part.h"])

    def test_ui_uses_a_service_itself_only_in_an_app_without_application(self):
        headers = ('"services/radio/radio.h"', '"services/radio/esp/driver.h"')
        self.assertEqual(self.refused("apps/qr/ui/screen.cpp", *headers), ["services/radio/esp/driver.h"])
        self.assertEqual(self.refused("apps/scan/ui/screen.cpp", '"../application/scanner.h"', *headers),
                         ["services/radio/radio.h", "services/radio/esp/driver.h"])

    def test_ui_has_the_contract_and_the_clock_of_core(self):
        for name in ("apps/qr/ui/screen.cpp", "apps/scan/ui/screen.cpp"):
            with self.subTest(name):
                self.assertEqual(self.refused(name, '"core/app/app_description.h"', '"core/time/clock.h"',
                                              '"core/memory/ram_ledger.h"'), ["core/memory/ram_ledger.h"])

    def test_web_is_a_client_of_services_without_a_screen_or_hardware(self):
        self.assertEqual(self.refused("apps/qr/web/routes.cpp", '"web_tools.h"', '"web_server.h"', '"../domain/code.h"',
                                      '"core/time/clock.h"', '"services/radio/radio.h"'), [])
        self.assertEqual(self.refused("apps/qr/web/routes.cpp", '"services/radio/esp/driver.h"', "<lvgl.h>", "<WiFi.h>",
                                      '"hal_interface.h"', '"../ui/screen.h"', '"../infrastructure/file.h"'),
                         ["services/radio/esp/driver.h", "lvgl.h", "WiFi.h", "hal_interface.h", "../ui/screen.h",
                          "../infrastructure/file.h"])

    def test_only_tests_with_lvgl_operate_the_screens_of_their_app(self):
        headers = ('"apps/qr/ui/screen.h"', '"ui_kit/card.h"', '"ui_kit/tests/lvgl/scripted_screen.h"')
        self.assertEqual(self.refused("apps/qr/tests/lvgl/screen_test.cpp", *headers, '"apps/qr/domain/code.h"',
                                      '"core/app/app_description.h"'), [])
        self.assertEqual(self.refused("apps/qr/tests/lvgl/screen_test.cpp", '"apps/other/ui/screen.h"',
                                      '"shell/app_host.h"', '"hal_interface.h"'),
                         ["apps/other/ui/screen.h", "shell/app_host.h", "hal_interface.h"])
        self.assertEqual(len(self.refused("apps/qr/tests/code_test.cpp", *headers)), 3)

    def test_tests_of_an_app_run_without_hardware(self):
        for name in ("apps/qr/tests/code_test.cpp", "apps/qr/tests/lvgl/screen_test.cpp"):
            with self.subTest(name):
                self.assertEqual(self.refused(name, '"apps/qr/domain/code.h"', "<unistd.h>", "<WiFi.h>", '"hal_interface.h"',
                                              "<LilyGoLog.h>", "<lvgl.h>", '"apps/qr/infrastructure/file.h"', '"apps/qr/web/routes.h"'),
                                 ["WiFi.h", "hal_interface.h", "LilyGoLog.h", "lvgl.h", "apps/qr/infrastructure/file.h",
                                  "apps/qr/web/routes.h"])

    def test_tests_of_an_app_may_play_a_service(self):
        for name in ("apps/qr/tests/code_test.cpp", "apps/qr/tests/no_screens.cpp", "apps/qr/tests/lvgl/screen_test.cpp"):
            with self.subTest(name):
                self.assertEqual(self.refused(name, '"services/radio/radio.h"', '"services/radio/esp/driver.h"'),
                                 ["services/radio/esp/driver.h"])

    def test_core_knows_nothing_else(self):
        self.assertEqual(self.refused("core/app/registry.cpp", '"app_description.h"', "<lvgl.h>", "<esp_log.h>",
                                      '"../../services/radio/radio.h"'),
                         ["lvgl.h", "esp_log.h", "../../services/radio/radio.h"])

    def test_services_have_hardware_but_no_screen(self):
        self.assertEqual(self.refused("services/radio/esp/driver.cpp", "<WiFi.h>", '"../../../hal_interface.h"',
                                      "<lvgl.h>", '"../../../apps/qr/domain/code.h"', '"ui_kit/card.h"', '"shell/app_host.h"'),
                         ["lvgl.h", "../../../apps/qr/domain/code.h", "ui_kit/card.h", "shell/app_host.h"])

    def test_a_service_uses_only_the_public_header_of_another(self):
        headers = ('"services/radio/radio.h"', '"services/radio/esp/driver.h"', '"core/time/clock.h"')
        self.assertEqual(self.refused("services/scan/scan.cpp", *headers), ["services/radio/esp/driver.h"])
        for name in ("services/radio/radio.cpp", "services/radio/esp/driver.cpp", "services/scan/tests/scan_test.cpp"):
            self.assertEqual(self.refused(name, *headers), [], name)

    def test_the_old_folder_has_only_the_doors_of_an_app(self):
        inside = ('"apps/qr/ui/screen.h"', '"apps/qr/domain/code.h"', '"apps/scan/application/scanner.h"', '"apps/qr/qr_app.h"')
        for header in ("apps/app_list.h", "apps/qr/qr_app.h"):
            (checker.ROOT / header).write_text("")
        self.assertEqual(self.refused("web_tools.cpp", '"apps/app_list.h"', '"apps/qr/web/routes.h"', *inside),
                         [header.strip('"') for header in inside])

    def test_the_old_folder_has_the_public_headers_of_services_and_four_more(self):
        for header in NOT_PUBLIC_YET:
            (checker.ROOT / header).parent.mkdir(parents=True, exist_ok=True)
            (checker.ROOT / header).write_text("")
            self.assertEqual(self.refused("web_core.cpp", f'"{header}"'), [])
            self.assertTrue((Path(checker.__file__).parent.parent / header).is_file(), f"{header} is gone, so it is no exception")
        self.assertEqual(self.refused("web_core.cpp", '"services/radio/radio.h"', '"services/radio/esp/driver.h"', '"core/time/clock.h"',
                                      '"shell/app_host.h"', '"ui_kit/card.h"', '"hal_interface.h"', "<lvgl.h>"),
                         ["services/radio/esp/driver.h"])
        self.assertEqual(self.refused("tools/radio_host/radio_host_test.cpp", '"services/radio/esp/driver.h"'), [])

    def test_wiring_reaches_the_parts_the_old_root_and_the_inside_of_services(self):
        self.assertEqual(self.refused("wiring/radio_wiring.cpp", '"radio_wiring.h"', "<optional>", "<lvgl.h>", "<LilyGoLog.h>",
                                      '"core/time/clock.h"', '"ui_kit/card.h"', '"shell/app_host.h"', '"services/radio/radio.h"',
                                      '"services/radio/channels.h"', '"web_tools.h"', '"hal_interface.h"'), [])

    def test_wiring_reaches_no_driver_no_app_and_no_hardware(self):
        refused = ("services/radio/esp/driver.h", "services/radio/hal/driver.h", "services/radio/sim/driver.h",
                   "services/radio/tests/fake_radio.h", "apps/qr/domain/code.h", "apps/qr/ui/screen.h", "WiFi.h", "sys/stat.h")
        self.assertEqual(self.refused("wiring/radio_wiring.cpp", *(f'"{header}"' for header in refused)), list(refused))

    def test_the_inside_of_a_service_is_open_to_wiring_alone(self):
        header = "services/radio/channels.h"
        for name in ("ui_radio.cpp", "shell/app_host.cpp", "ui_kit/card.cpp", "core/app/order.cpp", "services/scan/scan.cpp",
                     "apps/qr/qr_app.cpp", "apps/qr/ui/screen.cpp", "apps/scan/application/scanner.cpp",
                     "apps/qr/infrastructure/file.cpp", "apps/qr/web/routes.cpp"):
            self.assertEqual(self.refused(name, f'"{header}"'), [header], name)

    def test_only_the_old_root_starts_what_is_in_wiring(self):
        header = "wiring/radio_wiring.h"
        for name in ("ui_main.cpp", "factory.ino", "web_tools.cpp"):
            self.assertEqual(self.refused(name, f'"{header}"'), [], name)
        for name in ("core/app/order.cpp", "services/radio/radio.cpp", "ui_kit/card.cpp", "shell/app_host.cpp",
                     "shell/tests/app_host_test.cpp", "apps/app_list.cpp", "apps/qr/qr_app.cpp", "apps/qr/domain/code.cpp",
                     "apps/scan/application/scanner.cpp", "apps/qr/infrastructure/file.cpp", "apps/qr/ui/screen.cpp",
                     "apps/qr/web/routes.cpp", "apps/qr/tests/code_test.cpp", "apps/qr/tests/lvgl/screen_test.cpp"):
            self.assertEqual(self.refused(name, f'"{header}"'), [header], name)

    def test_only_tests_include_what_is_in_a_tests_folder(self):
        header = "ui_kit/tests/lvgl/scripted_screen.h"
        for name in ("ui_kit/card.cpp", "shell/app_host.cpp", "ui_radio.cpp", "apps/qr/ui/screen.cpp", "services/radio/radio.cpp"):
            self.assertEqual(self.refused(name, f'"{header}"'), [header], name)
        for name in ("ui_kit/tests/lvgl/card_test.cpp", "tools/card_host/card_host_test.cpp", "apps/qr/tests/lvgl/screen_test.cpp"):
            self.assertEqual(self.refused(name, f'"{header}"'), [], name)

    def test_a_refused_include_says_where_the_door_is(self):
        said = lambda header: next(checker.check_includes("web_core.cpp", f'#include "{header}"\n'))
        self.assertIn("services/radio/radio.h", said("services/radio/esp/driver.h"))
        self.assertIn("web/ headers", said("apps/qr/ui/screen.h"))
        self.assertIn("handed to it", next(checker.check_includes("shell/app_host.cpp", '#include "wiring/radio_wiring.h"\n')))

    def test_our_headers_are_ours_in_angle_brackets_too(self):
        self.assertEqual(self.refused("apps/qr/application/a.cpp", "<core/time/clock.h>", "<services/radio/radio.h>"), [])
        self.assertEqual(self.refused("apps/qr/application/a.cpp", "<hal_interface.h>", "<services/radio/esp/driver.h>"),
                         ["hal_interface.h", "services/radio/esp/driver.h"])
        self.assertEqual(self.refused("core/app/a.cpp", "<shell/app_host.h>"), ["shell/app_host.h"])

    def test_function_length_ignores_classes_and_nesting(self):
        long_body = "    a();\n" * checker.MAX_FUNCTION_LINES
        code = f"namespace n {{\nclass C {{\n  void f() {{\n    if (x) {{\n{long_body}    }}\n  }}\n  void g() {{ }}\n}};\n}}\n"
        self.assertEqual(len(list(checker.check_functions("core/a.cpp", code))), 1)
        lines = "    int a;\n" * 100
        self.assertEqual(list(checker.check_functions("core/a.cpp", f"struct S {{\n{lines}}};\n")), [])

    def test_app_code_words(self):
        findings = lambda code: len(list(checker.check_app_code("apps/qr/ui/a.cpp", code)))
        self.assertEqual(findings("auto *a = new Thing();"), 1)
        self.assertEqual(findings("menu_show();"), 1)
        self.assertEqual(findings("auto a = std::make_unique<Thing>(); A(const A &) = delete;"), 0)

    def test_app_is_not_called_after_its_end(self):
        findings = lambda code: [finding.split()[2] for finding in checker.check_app_code("apps/qr/ui/a.cpp", code)]
        self.assertEqual(findings("lv_obj_add_event_cb(field, field_cb, LV_EVENT_ALL, this);"), ["LV_EVENT_ALL:"])
        self.assertEqual(findings("lv_obj_add_event_cb(page, gone_cb, LV_EVENT_DELETE, this);"), ["LV_EVENT_DELETE:"])
        self.assertEqual(findings("lv_obj_null_on_delete(&field_); lv_anim_set_deleted_cb(&a, gone_cb);"),
                         ["lv_anim_set_deleted_cb:", "lv_obj_null_on_delete:"])
        self.assertEqual(findings("lv_obj_add_event_cb(field, field_cb, LV_EVENT_DEFOCUSED, this);"), [])

    def test_app_does_not_listen_to_every_event_without_saying_so(self):
        for everything in ("LV_EVENT_PREPROCESS", "(lv_event_code_t)0", "lv_event_code_t(0)", "lv_event_code_t{}", "{}",
                           "static_cast<lv_event_code_t>(0 | LV_EVENT_PREPROCESS)", "(lv_event_code_t)0x0"):
            code = f"lv_obj_add_event_cb(field, [](lv_event_t *e) {{ show(e, 1); }}, {everything}, this);"
            with self.subTest(everything):
                self.assertEqual(len(list(checker.check_app_code("apps/qr/ui/a.cpp", code))), 1)
        for single in ("LV_EVENT_CLICKED", "(lv_event_code_t)(LV_EVENT_CLICKED | LV_EVENT_PREPROCESS)", "code_"):
            code = f"lv_obj_add_event_cb(field, [](lv_event_t *e) {{ show(e, 0); }}, {single}, this);"
            with self.subTest(single):
                self.assertEqual(list(checker.check_app_code("apps/qr/ui/a.cpp", code)), [])

    def test_comments_do_not_count(self):
        code = checker.without_comments_and_strings('/* new Thing */ // malloc(\nf("new Thing");')
        self.assertEqual(list(checker.check_app_code("apps/qr/ui/a.cpp", code)), [])

    def test_logic_needs_a_test_of_its_name(self):
        def needs(name, test=None, text="TEST(it_works) {}\n"):
            if test:
                path = checker.ROOT / test
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(text)
            return [finding.split()[3] for finding in checker.check_has_test(name)]

        self.assertEqual(needs("core/app/order.cpp"), ["core/app/tests/order_test.cpp"])
        self.assertEqual(needs("core/app/order.cpp", "core/app/tests/order_test.cpp", "// TEST(later)\n"),
                         ["core/app/tests/order_test.cpp"])
        for text in ("/*\nTEST(later) {}\n*/\n", "#if 0\nTEST(later) {}\n#endif\n",
                     "#if 0\n#if A\n#else\nTEST(later) {}\n#endif\nTEST(later) {}\n#endif\n"):
            self.assertEqual(needs("core/app/order.cpp", "core/app/tests/order_test.cpp", text),
                             ["core/app/tests/order_test.cpp"], text)
        for text in ("#if 0\n#else\nTEST(now) {}\n#endif\n", "#if 0\n#endif\nTEST(now) {}\n",
                     "#if A\nTEST(now) {}\n#endif\n", "TEST(it_works) {}\n"):
            self.assertEqual(needs("core/app/order.cpp", "core/app/tests/order_test.cpp", text), [], text)
        self.assertEqual(needs("services/radio/radio.cpp"), ["services/radio/tests/radio_test.cpp"])
        for folder in ("domain", "application"):
            self.assertEqual(needs(f"apps/qr/{folder}/{folder}.cpp"), [f"apps/qr/tests/{folder}_test.cpp"])
        for name in ("core/app/order.h", "core/app/tests/fakes.cpp", "services/radio/esp/driver.cpp",
                     "services/radio/sim/driver.cpp", "services/radio/hal/driver.cpp", "apps/qr/ui/screen.cpp",
                     "apps/qr/infrastructure/file.cpp", "apps/qr/qr_app.cpp", "shell/app_host.cpp", "ui_radio.cpp"):
            self.assertEqual(needs(name), [], name)

    def test_code_between_two_digit_separators_counts(self):
        code = "wait(1'000); listen(LV_EVENT_DELETE); wait(0xFF'FF);"
        self.assertEqual(checker.without_comments_and_strings(code), code)
        self.assertEqual(checker.without_comments_and_strings("f(u8'a', '\\'', 1'0, 'b');"), "f(u8   ,     , 1'0,    );")

    def test_nothing_asks_lvgl_about_a_deleted_widget(self):
        for word in ("lv_obj_is_valid", "lv_obj_is_in_widget_tree"):
            for name in ("ui_gnss.cpp", "ui_kit/widget_life.cpp", "ui_kit/tests/lvgl/widget_life_test.cpp"):
                with self.subTest(word, name=name):
                    self.assertEqual([finding.split()[:3] for finding in checker.check_lvgl(name, f"if ({word}(row)) return;")],
                                     [["reads-a-deleted-widget", name, f"{word}:"]])
        self.assertEqual(list(checker.check_lvgl("ui_gnss.cpp", "if (ui_exists(row) && is_valid(row)) return;")), [])

    def test_old_files_are_not_excused_from_that(self):
        files = [("ui_gnss.cpp", "/* lv_obj_is_valid() */ bool gone = !lv_obj_is_valid(row);\n"), ("ui_radio.cpp", "// lv_obj_is_valid()\n")]
        with mock.patch.object(checker, "source_files", return_value=files):
            self.assertEqual([finding.split()[1] for finding in checker.findings(Known(""), dict.fromkeys(["ui_gnss.cpp", "ui_radio.cpp"], ""))], ["ui_gnss.cpp"])

    def test_nobody_asks_the_sensor(self):
        files = [("hal_interface.cpp", "int a = bhy2_get_fifo_ctrl(b, c);\n"), ("services/steps/esp/part.cpp", "int a = bhy2_get_fifo_ctrl(b, c);\n")]
        with mock.patch.object(checker, "source_files", return_value=files):
            asked = [finding for finding in checker.findings(Known(""), {"hal_interface.cpp": ""}) if finding.startswith("asks-the-sensor")]
        self.assertEqual([finding.split()[1] for finding in asked], [name for name, _ in files])

    def test_vague_names(self):
        self.assertEqual(len(list(checker.check_name("core/app/app_utils.h"))), 1)
        self.assertEqual(list(checker.check_name("core/app/app_registry.h")), [])


if __name__ == "__main__":
    unittest.main()
