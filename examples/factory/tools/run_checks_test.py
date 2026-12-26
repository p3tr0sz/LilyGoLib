#!/usr/bin/env python3
"""Tests of run_checks.sh: it finds each kind of test by itself, and one that fails makes it fail."""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().parent / "run_checks.sh"
SAYS = {".py": 'print("{0}\\nRan 1 test")\n', ".sh": '#!/bin/sh\necho "{0}"\n', ".mjs": 'console.log("  ok   {0}");\n'}
FAILS = {".py": "raise SystemExit(1)\n", ".sh": "#!/bin/sh\nexit 1\n", ".mjs": "process.exit(1);\n"}
NODE_TEST = "import {{ test }} from 'node:test';\ntest('{}', () => {{ {} }});\n"
KINDS = ("a_test.py", "run_a_test.sh", "a_test.mjs")


class RunChecks(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="with space ")
        self.addCleanup(temporary.cleanup)
        self.tools = Path(temporary.name) / "tools"
        self.tools.mkdir()
        for name in (SCRIPT, SCRIPT.parent / "test_folder.sh"):
            shutil.copy(name, self.tools)
        self.write("check_architecture.py", 'import sys\nprint("structure", *sys.argv[1:])\n')
        for name in KINDS:
            self.write(name, SAYS[Path(name).suffix].format(f"ran {name}"))

    def write(self, name, text):
        path = self.tools / name
        path.write_text(text)
        path.chmod(0o755)

    def run_checks(self, *arguments):
        run = subprocess.run([self.tools / "run_checks.sh", *arguments], capture_output=True, text=True)
        return run.returncode, run.stdout + run.stderr

    def test_every_kind_is_found(self):
        self.write("b_test.mjs", NODE_TEST.format("ran b_test.mjs", ""))
        status, said = self.run_checks("some-ref")
        self.assertEqual(status, 0, said)
        for text in (*(f"ran {name}" for name in KINDS), "ran b_test.mjs", "structure --against some-ref"):
            self.assertIn(text, said)

    def test_a_test_beside_an_app_is_found(self):
        tests = self.tools.parent / "apps/shop/tests"
        tests.mkdir(parents=True)
        (tests / "shop_test.mjs").write_text(FAILS[".mjs"])
        self.assertNotEqual(self.run_checks()[0], 0)

    def test_each_kind_can_fail(self):
        for name in KINDS:
            suffix = Path(name).suffix
            self.write(name, FAILS[suffix])
            self.assertNotEqual(self.run_checks()[0], 0, name)
            self.write(name, SAYS[suffix].format("fine again"))
        self.assertEqual(self.run_checks()[0], 0)
        self.write("b_test.mjs", NODE_TEST.format("wrong", "throw new Error('wrong');"))
        self.assertNotEqual(self.run_checks()[0], 0)

    def test_one_that_tests_nothing_fails(self):
        self.write("b_test.mjs", NODE_TEST.format("fine", ""))
        in_app = "../apps/shop/tests/shop_test.mjs"
        (self.tools / in_app).parent.mkdir(parents=True)
        self.write(in_app, NODE_TEST.format("fine", ""))
        case = "import unittest\nclass Case(unittest.TestCase):\n    def test_it(self): pass\n"
        for name, text in (("a_test.py", ""), ("a_test.py", case),
                           ("a_test.py", "import unittest\nunittest.main(exit=False)\n"),
                           ("a_test.mjs", ""), ("a_test.mjs", "const forgotten = () => {};\n"),
                           ("b_test.mjs", "import { test } from 'node:test';\n"),
                           (in_app, "import { test } from 'node:test';\n")):
            before = (self.tools / name).read_text()
            self.write(name, text)
            status, said = self.run_checks()
            self.assertEqual(status, 1, f"{name}: {text}{said}")
            self.assertIn(f"{Path(name).name} tests nothing", said)
            self.write(name, before)
        self.write("a_test.py", case + "unittest.main()\n")
        status, said = self.run_checks()
        self.assertEqual(status, 0, said)
        self.assertNotIn("tests nothing", said)

    def test_a_script_that_dies_makes_it_fail(self):
        script = 'set -euo pipefail\n. "$(dirname "$0")/test_folder.sh"\n{}\nREACHED_THE_END=yes\n'
        self.write("run_a_test.sh", "#!/bin/bash\n" + script.format("echo fine"))
        self.assertEqual(self.run_checks()[0], 0)
        for line in ('echo "$NOT_SET_ANYWHERE"', "if true; then fi", "if true; then"):
            self.write("run_a_test.sh", "#!/bin/bash\n" + script.format(line))
            self.assertNotEqual(self.run_checks()[0], 0, line)

    def test_the_structure_check_can_fail(self):
        self.write("check_architecture.py", FAILS[".py"])
        self.assertNotEqual(self.run_checks()[0], 0)

    def test_one_that_needs_more_is_listed_and_not_run(self):
        for name, comment in zip(KINDS, ("#", "#", "//")):
            suffix = Path(name).suffix
            self.write(f"{name[:-len(suffix)].replace('a_test', 'far_test')}{suffix}",
                       FAILS[suffix] + f"{comment} Not in run_checks.sh: needs a watch: a real one.\n")
        status, said = self.run_checks()
        self.assertEqual(status, 0, said)
        self.assertEqual(said.split("not run here:\n")[1].splitlines(),
                         [f"  {name} needs a watch: a real one."
                          for name in ("far_test.py", "run_far_test.sh", "far_test.mjs")])

    def test_words_about_the_line_do_not_count(self):
        self.write("a_test.py", FAILS[".py"] + 'line = "# Not in run_checks.sh: needs a watch."\n')
        self.assertNotEqual(self.run_checks()[0], 0)


if __name__ == "__main__":
    unittest.main()
