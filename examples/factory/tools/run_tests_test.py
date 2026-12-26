#!/usr/bin/env python3
"""Tests of run_tests in test_folder.sh, which starts the programs of the test scripts: a failing test makes the script
fail, and so does one that is in the sources and did not run."""
import os
import subprocess
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
SCRIPT = """set -euo pipefail
. "{tools}/test_folder.sh"
"{tools}/build_host_program.py" --out "{folder}/program" -- -DLIFECYCLE_HOST_TEST -I"{tools}" -- \\
    "{tools}/lifecycle_host_test.cpp" "{folder}/sum_test.cpp"
run_tests "{folder}/program"
REACHED_THE_END=yes
"""


class RunTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.folder = Path(temporary.name)

    def run_script(self, tests):
        """Runs a test script with these tests; (exit status, what it said)"""
        (self.folder / "sum_test.cpp").write_text(f'#include "host_test.h"\n{tests}\n')
        script = self.folder / "run_sum_test.sh"
        script.write_text(SCRIPT.format(tools=TOOLS, folder=self.folder))
        run = subprocess.run(["bash", script], env={**os.environ, "HOST_TEST_BUILD": str(self.folder / "build")},
                             capture_output=True, text=True)
        return run.returncode, run.stdout + run.stderr

    def test_a_script_fails_as_soon_as_a_test_does(self):
        for expected, failed in ((2, 0), (3, 1), (2, 0)):
            status, said = self.run_script(f"TEST(sum) {{ EXPECT_EQ({expected}, 1 + 1); }}")
            self.assertEqual(status, failed, said)
            self.assertIn(f"2 tests, {failed} failed", said)

    def test_a_script_fails_when_a_test_is_left_out(self):
        two = "TEST(first) {}\n%s\n  TEST( second )\n{}\n#endif\n// TEST(third)\n/*\nTEST(fourth)\n*/"
        status, said = self.run_script(two % "#if defined(LIFECYCLE_HOST_TEST)")
        self.assertEqual(status, 0, said)
        self.assertIn("3 tests, 0 failed", said)
        for condition in ("#if defined(NEVER_SET)", "#if 0"):
            status, said = self.run_script(two % condition)
            self.assertEqual(status, 1, said)
            self.assertIn("2 tests, 0 failed", said)
            self.assertRegex(said, r"did not run \(.*\n  second\n$")

    def test_a_test_of_which_another_file_has_the_name_too(self):
        test = "#ifdef {}\nTEST(passing_checks_do_not_fail) {{}}\n#endif"        # lifecycle_host_test.cpp has one
        self.assertEqual(self.run_script(test.format("LIFECYCLE_HOST_TEST"))[0], 0)
        status, said = self.run_script(test.format("NEVER_SET"))
        self.assertEqual(status, 1, said)
        self.assertIn("did not run", said)

    def test_the_tests_before_a_crash_are_named(self):
        status, said = self.run_script("TEST(crashes) { __builtin_trap(); }")
        self.assertNotEqual(status, 0)
        self.assertIn("ok   passing_checks_do_not_fail", said)


if __name__ == "__main__":
    unittest.main()
