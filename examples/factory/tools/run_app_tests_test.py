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
        "host_type_clash.py", "lifecycle_host_test.cpp", "host_test.h")
TEST = '#include "tools/host_test.h"\nint total();\nTEST(the_total) {{ EXPECT_EQ({}, total()); }}\n'
FILES = {
    "core/sums/add.cpp": "int add(int a, int b) { return a + b; }\n",
    "core/sums/unused.cpp": "int nowhere();\nint unused() { return nowhere(); }\n",
    "core/sums/tests/fake_price.cpp": "int price() { return 3; }\n",
    "core/sums/tests/add_test.cpp": '#include "tools/host_test.h"\nTEST(not_of_the_app) {}\n',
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
        self.assertNotIn("not_of_the_app", said)

    def test_a_failing_test_and_one_with_lvgl(self):
        self.write("apps/shop/tests/lvgl/screen_test.cpp", "")
        self.assertIn("not run: tests/lvgl/", self.run_app("shop")[1])
        self.write("apps/shop/tests/total_test.cpp", TEST.format(5))
        status, said = self.run_app("shop")
        self.assertEqual(status, 1)
        self.assertIn("FAIL the_total", said)

    def test_an_app_that_is_not_there_or_has_no_tests(self):
        for arguments in ((), ("",), ("nothing",)):
            status, said = self.run_app(*arguments)
            self.assertEqual(status, 2)
            self.assertIn("shop/", said)
        self.assertEqual(self.run_app("untested"), (1, "apps/untested has no tests\n"))


if __name__ == "__main__":
    unittest.main()
