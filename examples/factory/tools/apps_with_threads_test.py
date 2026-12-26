#!/usr/bin/env python3
"""Tests of apps_with_threads.sh: an app whose tests start tasks is found without being named anywhere, so that
run_lifecycle_host_test.sh runs it under the thread sanitizer."""
import subprocess
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
THREAD = "#include <thread>\n"


class AppsWithThreads(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.apps = Path(temporary.name)

    def write(self, name, text):
        path = self.apps / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def found(self):
        run = subprocess.run([TOOLS / "apps_with_threads.sh", self.apps], capture_output=True, text=True, check=True)
        return [Path(line).relative_to(self.apps).as_posix() for line in run.stdout.splitlines()]

    def test_a_new_app_is_found(self):
        self.write("app_list.cpp", THREAD)
        self.write("clock/tests/clock_test.cpp", "#include <string>\n// not #include <thread>\n")
        self.write("untested/domain/a.cpp", THREAD)
        self.assertEqual(self.found(), [])
        self.write("radio/tests/a_test.cpp", "")
        self.write("radio/tests/radio_test.cpp", "#include <string>\n" + THREAD)
        self.assertEqual(self.found(), ["radio"])
        self.write("clock/tests/fake_task.h", THREAD)
        self.assertEqual(self.found(), ["clock", "radio"])
        self.write("sample/application/work.cpp", '#include "../domain/a.h"\n#include "services/background_task/background_task.h"\n')
        self.assertEqual(self.found(), ["clock", "radio", "sample"])

    def test_the_apps_of_this_repository(self):
        run = subprocess.run([TOOLS / "apps_with_threads.sh"], capture_output=True, text=True, check=True)
        self.assertIn(str(TOOLS.parent / "apps/ble-scan"), run.stdout.splitlines())

    def test_the_thread_sanitizer_run_asks_and_names_no_app_itself(self):
        script = (TOOLS / "run_lifecycle_host_test.sh").read_text()
        self.assertIn("/tools/apps_with_threads.sh", script)
        for app in (TOOLS.parent / "apps").iterdir():
            self.assertNotIn(f"apps/{app.name}/", script)


if __name__ == "__main__":
    unittest.main()
