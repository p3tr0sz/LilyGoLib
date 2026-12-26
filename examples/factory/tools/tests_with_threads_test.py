#!/usr/bin/env python3
"""Tests of tests_with_threads.sh: a test that starts threads is found without being named anywhere, so that
run_lifecycle_host_test.sh runs it under the thread sanitizer."""
import subprocess
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
THREAD = "  # include  <thread>\n"


def found(root):
    run = subprocess.run([TOOLS / "tests_with_threads.sh", root], capture_output=True, text=True, check=True)
    return [Path(line).relative_to(root).as_posix() for line in run.stdout.splitlines()]


class TestsWithThreads(unittest.TestCase):
    def test_a_new_test_is_found(self):
        with tempfile.TemporaryDirectory() as folder:
            def write(name, text):
                path = Path(folder) / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(text)

            self.assertEqual(found(folder), [])
            write("core/time/tests/clock_test.cpp", "// #include <thread>\n")
            write("core/time/tests/fake_clock.cpp", THREAD)
            write("apps/radio/tests/radio_test.cpp", THREAD)
            self.assertEqual(found(folder), [])
            write("core/time/tests/wait_test.cpp", "#include <string>\n" + THREAD)
            write("services/radio/tests/radio_threads_test.cpp", "")
            write("tools/lifecycle_test_web_stop.cpp", THREAD)
            self.assertEqual(found(folder), ["core/time/tests/wait_test.cpp", "services/radio/tests/radio_threads_test.cpp",
                                             "tools/lifecycle_test_web_stop.cpp"])

    def test_the_tests_of_this_repository(self):
        tests = found(TOOLS.parent)
        self.assertIn("core/time/tests/steady_wait_test.cpp", tests)
        self.assertIn("services/background_task/tests/background_task_test.cpp", tests)

    def test_the_thread_sanitizer_run_asks_and_names_none_itself(self):
        script = (TOOLS / "run_lifecycle_host_test.sh").read_text()
        self.assertIn("/tools/tests_with_threads.sh", script)
        for test in found(TOOLS.parent):
            self.assertNotIn(Path(test).name, script)


if __name__ == "__main__":
    unittest.main()
