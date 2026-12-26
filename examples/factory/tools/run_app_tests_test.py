#!/usr/bin/env python3
"""Tests of run_app_tests.sh in a small firmware folder of its own: it runs the tests of one app, with what that app
needs, and nothing of the other app, which does not even compile."""
import os
import subprocess
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
USED = ("run_app_tests.sh", "test_folder.sh", "lvgl_program.sh", "build_host_program.py", "host_object.py",
        "cpp_text.py", "host_type_clash.py", "lifecycle_host_test.cpp", "host_test.h")
TEST = '#include "tools/host_test.h"\nint total();\nTEST(the_total) {{ EXPECT_EQ({}, total()); }}\n'
RESOURCES = "extern const app_resource_t *const radio_resources[];\n"
FILES = {
    "core/sums/add.cpp": "int add(int a, int b) { return a + b; }\n",
    "core/sums/unused.cpp": "int nowhere();\nint unused() { return nowhere(); }\n",
    "core/sums/tests/fake_price.cpp": "int price() { return 3; }\n",
    "core/sums/tests/add_test.cpp": '#include "tools/host_test.h"\nTEST(not_of_the_app) { this is no C++ }\n',
    "ui_kit/label.cpp": "int label() { return 1; }\n",
    "apps/shop/domain/total.cpp": "int add(int, int);\nint price();\nint total() { return add(price(), 1); }\n",
    "apps/shop/tests/total_test.cpp": TEST.format(4),
    "apps/broken/domain/a.cpp": "this is no C++\n",
    "apps/untested/domain/a.cpp": "",
}


class RunAppTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name) / "LilyGoLib/examples/factory"
        for name, text in FILES.items():
            self.write(name, text)
        (self.root / "tools").mkdir()
        for name in USED:
            (self.root / "tools" / name).symlink_to(TOOLS / name)

    def write(self, name, text):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def run_app(self, *arguments):
        settings = {**os.environ, "HOST_TEST_BUILD": str(self.root / "build")}
        run = subprocess.run([self.root / "tools/run_app_tests.sh", *arguments], env=settings,
                             capture_output=True, text=True)
        return run.returncode, run.stdout + run.stderr

    def test_one_app_with_what_it_needs(self):
        status, said = self.run_app("shop")
        self.assertEqual(status, 0, said)
        self.assertIn("ok   the_total", said)

    def test_an_app_whose_description_names_a_list_of_resources(self):
        self.describe_the_shop(RESOURCES + "bool radio() { return radio_resources[0] == nullptr; }\n")
        status, said = self.run_app("shop")
        self.assertEqual(status, 0, said)
        self.assertIn("ok   the_radio", said)

    def test_an_app_that_asks_whether_the_board_has_a_part(self):
        asked = "bool board_has_lora_radio();\n"
        self.write("shell/tests/fake_board.cpp", asked + "bool board_has_lora_radio() { return true; }\n")
        self.describe_the_shop(asked + "bool (*const IS_AVAILABLE)() = board_has_lora_radio;\n"
                               "bool radio() { return IS_AVAILABLE(); }\n")
        status, said = self.run_app("shop")
        self.assertEqual(status, 0, said)
        self.assertIn("ok   the_radio", said)

    def describe_the_shop(self, description):
        """With radio() in it, and beside it an old app, as old_app_stubs.sh needs one."""
        (self.root / "tools/old_app_stubs.sh").symlink_to(TOOLS / "old_app_stubs.sh")
        self.write("shell/old_app_adapter.h", "typedef struct app_resource app_resource_t;\nstruct lv_obj_t;\n"
                   "struct app_t { void (*open)(lv_obj_t *); void *close, *data; };\n")
        self.write("shell/old_apps/radio.cpp", "extern app_t radio_main;\n" + RESOURCES)
        self.write("apps/shop/tests/no_screens.cpp", "")
        self.write("apps/shop/shop_app.cpp", "typedef struct app_resource app_resource_t;\nbool radio();\n" + description)
        self.write("apps/shop/tests/total_test.cpp",
                   TEST.format(4) + "bool radio();\nTEST(the_radio) { EXPECT_TRUE(radio()); }\n")

    def test_a_failing_test_and_one_with_lvgl(self):
        self.write("apps/shop/tests/lvgl/screen_test.cpp", TEST.format(4))
        status, said = self.run_app("shop")
        self.assertEqual(status, 0, said)
        self.assertIn("not run: tests/lvgl/", said)
        self.write("apps/shop/tests/total_test.cpp", TEST.format(5))
        status, said = self.run_app("shop")
        self.assertEqual(status, 1)
        self.assertIn("FAIL the_total", said)

    def test_nothing_tested_is_no_success(self):
        self.write("apps/screens/tests/lvgl/screen_test.cpp", TEST.format(4))
        self.assertEqual(self.run_app("screens"), (1, "not run: tests/lvgl/ needs an LVGL folder\n"))
        self.write("apps/untested/tests/later_test.cpp", "// TEST(later)\n")
        self.assertEqual(self.run_app("untested"), (1, "apps/untested has no tests\n"))
        self.write("no_lvgl/library.json", '{"version": "9.6.0"}')
        self.write("apps/shop/tests/lvgl/screen_test.cpp", TEST.format(4))
        for app in ("screens", "shop"):
            status, said = self.run_app(app, self.root / "no_lvgl")
            self.assertEqual(status, 1, said)
            self.assertIn("no_lvgl/src", said)

    def test_a_type_of_the_app_that_core_has_too(self):
        shelf = "struct Shelf {{ {} a; }};\nShelf {};\n"
        self.write("core/sums/add.cpp", FILES["core/sums/add.cpp"] + shelf.format("int", "one"))
        self.write("apps/shop/tests/total_test.cpp", TEST.format(4) + shelf.format("long", "two"))
        status, said = self.run_app("shop")
        self.assertEqual(status, 1, said)
        self.assertRegex(said, r"Shelf: \S+/total_test.cpp:4, \S+/add.cpp:2")

    def test_an_app_that_is_not_there_or_has_no_tests(self):
        for arguments in ((), ("",), ("nothing",)):
            status, said = self.run_app(*arguments)
            self.assertEqual(status, 2)
            self.assertIn("shop/", said)
        self.assertEqual(self.run_app("untested"), (1, "apps/untested has no tests\n"))


if __name__ == "__main__":
    unittest.main()
