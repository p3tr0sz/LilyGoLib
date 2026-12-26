#!/usr/bin/env python3
"""A test script that dies never looks passed: each run_*_test.sh and run_app_tests.sh is broken on purpose, once it has
its folder and its trap, and must fail. Nothing is compiled. Also tests what they share for that, test_folder.sh."""
import os
import re
import subprocess
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
SCRIPTS = sorted(TOOLS.glob("run_*_test.sh")) + [TOOLS / "run_app_tests.sh"]
ARGUMENTS = {"run_app_tests.sh": ["sample"], "run_lvgl_host_test.sh": ["."]}      # the others look at none
FAULTS = {"a variable that is not set": ('echo "$NOT_SET_ANYWHERE"', "NOT_SET_ANYWHERE: unbound variable"),
          "a syntax error": ("if true; then fi", "syntax error near unexpected token"),
          "a command that fails": ("ls /not/there", "/not/there: No such file")}
STARTS_A_PROGRAM = re.compile(r'^\s*(?:\w+=\S+ )*"\$(?:OUT|\{?BUILD)[^"]*"\s*$', re.M)
OWN_TEST_RUNNER = {"run_fido2_host_test.sh"}           # has no TEST() to compare
SETS_A_TRAP = re.compile(r"^(?:trap |\. .*/test_folder\.sh).*\n", re.M)


class RunScripts(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.left = Path(temporary.name) / "left"
        self.left.mkdir()
        # The firmware folder with every file as it is, but for the script a test writes.
        self.tools = Path(temporary.name) / "factory/tools"
        self.tools.mkdir(parents=True)
        for folder, linked in ((TOOLS.parent, self.tools.parent), (TOOLS, self.tools)):
            for entry in folder.iterdir():
                if entry != TOOLS and entry not in SCRIPTS:
                    (linked / entry.name).symlink_to(entry)

    def run_script(self, name, text, arguments=None):
        (self.tools / name).write_text(text)
        run = subprocess.run(["/bin/bash", self.tools / name, *(arguments or ARGUMENTS.get(name, []))], capture_output=True, text=True,
                             env={**os.environ, "TMPDIR": str(self.left)})
        return run.returncode, run.stdout + run.stderr

    def test_a_script_that_dies_fails(self):
        for script in SCRIPTS:
            text = script.read_text()
            traps = list(SETS_A_TRAP.finditer(text))
            self.assertTrue(traps, f"{script.name} has no folder from test_folder.sh")
            place = traps[-1].end()
            for fault, (line, message) in FAULTS.items():
                with self.subTest(script=script.name, fault=fault):
                    status, said = self.run_script(script.name, f"{text[:place]}{line}\n{text[place:]}")
                    self.assertIn(message, said)
                    self.assertNotEqual(status, 0, said)
                    self.assertEqual(list(self.left.iterdir()), [])

    def test_each_asks_whether_all_its_tests_ran(self):
        for script in [*SCRIPTS, TOOLS / "lvgl_program.sh"]:
            with self.subTest(script=script.name):
                started = STARTS_A_PROGRAM.findall(script.read_text())
                self.assertEqual(bool(started), script.name in OWN_TEST_RUNNER, "start it with run_tests")

    def test_a_fault_in_what_two_of_them_share(self):
        shared = self.tools / "lvgl_program.sh"
        for line, message in (("if true; then fi", "syntax error"), ('echo "$NOT_SET_ANYWHERE"', "unbound variable")):
            shared.unlink()
            shared.write_text(f"{line}\n{(TOOLS / shared.name).read_text()}")
            for name in ARGUMENTS:
                status, said = self.run_script(name, (TOOLS / name).read_text())
                self.assertIn(message, said)
                self.assertNotEqual(status, 0, said)

    def test_an_lvgl_folder_without_sources(self):
        (self.left.parent / "library.json").write_text('{"version": "9.6.0"}')
        name = "run_lvgl_host_test.sh"
        status, said = self.run_script(name, (TOOLS / name).read_text(), [self.left.parent])
        self.assertIn("/src: No such file", said)
        self.assertNotEqual(status, 0, said)

    def assert_ends(self, body, status, says=""):
        text = f'set -euo pipefail\n. "$(dirname "$0")/test_folder.sh"\ntouch "$BUILD/file"\n{body}\n'
        self.assertEqual(self.run_script("run_it.sh", text), (status, says))
        self.assertEqual(list(self.left.iterdir()), [])

    def test_the_end_of_a_script(self):
        self.assert_ends("echo done\nREACHED_THE_END=yes", 0, "done\n")
        self.assert_ends("exit 3", 3)
        self.assert_ends("false\nREACHED_THE_END=yes", 1)
        self.assert_ends("exit 0\nREACHED_THE_END=yes", 1, "run_it.sh stopped before its last line\n")
        self.assert_ends("echo done", 1, "done\nrun_it.sh stopped before its last line\n")


if __name__ == "__main__":
    unittest.main()
