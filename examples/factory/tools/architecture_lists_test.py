#!/usr/bin/env python3
"""Tests of architecture_known.py and architecture_root.py with whole runs of check_architecture.py, in a small repository:
what old code may keep, how that gets less, and what the old root folder takes."""
import contextlib
import io
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import check_architecture as checker

EXCEPTIONS = "tools/architecture_exceptions.txt"
ROOT_FILES = "tools/architecture_root_files.txt"
LONG = 500
TASK = "own-task ui_nes.cpp"


class WholeRun(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name).resolve()
        for name, value in {"ROOT": self.root, "EXCEPTIONS": self.root / EXCEPTIONS, "ROOT_FILES": self.root / ROOT_FILES}.items():
            patch = mock.patch.object(checker, name, value)
            patch.start()
            self.addCleanup(patch.stop)
        self.write("ui_main.cpp", "\n" * LONG)
        self.write("ui_nes.cpp", "void start() { std::thread(play).detach(); }\n")
        self.write(ROOT_FILES, "# why\nui_main.cpp\nui_nes.cpp\n")
        self.write(EXCEPTIONS, f"# sizes\nfile-too-long ui_main.cpp {LONG}\n\n# tasks\n{TASK}\n")
        self.git("init", "-q", "-b", "trunk")
        self.commit()

    def write(self, name, text):
        (self.root / name).parent.mkdir(parents=True, exist_ok=True)
        (self.root / name).write_text(text)

    def git(self, *words):
        subprocess.run(["git", "-c", "user.name=a", "-c", "user.email=a@b", *words], cwd=self.root, check=True, capture_output=True)

    def commit(self):
        self.git("add", "-A")
        self.git("commit", "-q", "-m", "a")

    def check(self, *options):
        """(whether it passed, what it said)"""
        said = io.StringIO()
        with mock.patch("sys.argv", ["check_architecture.py", *options]), contextlib.redirect_stdout(said):
            failed = checker.main()
        return not failed, said.getvalue()

    def refused(self, *options):
        passed, said = self.check(*options)
        self.assertFalse(passed, said)
        return said

    def passes(self, *options):
        passed, said = self.check(*options)
        self.assertTrue(passed, said)
        return said


class LongFiles(WholeRun):
    def test_one_stays_as_long_as_it_was(self):
        self.assertNotIn("lines less", self.passes())

    def test_one_that_grows_is_refused(self):
        self.write("ui_main.cpp", "\n" * (LONG + 1))
        said = self.refused()
        self.assertIn(f"file-too-long ui_main.cpp: {LONG + 1} lines, may have {LONG}", said)
        self.assertIn("or take out as many lines as you add", said)

    def test_one_that_gets_shorter_passes_and_is_told(self):
        for lines in (LONG - 30, 10):
            self.write("ui_main.cpp", "\n" * lines)
            self.assertIn(f"1 long files have {LONG - lines} lines less", self.passes())

    def test_a_new_long_file_is_refused(self):
        self.write("web/js/files.js", "\n" * 401)
        said = self.refused()
        self.assertIn("file-too-long web/js/files.js: 401 lines, may have 400; split it, also if it was moved here", said)
        self.write("web/js/files.js", "\n" * 400)
        self.passes()

    def test_the_line_of_one_that_moved_away_is_dead(self):
        (self.root / "ui_main.cpp").unlink()
        said = self.refused()
        self.assertIn(f"  file-too-long ui_main.cpp {LONG}\n", said)
        self.assertNotIn("lines less", said)
        self.assertIn(f"remove from {Path(ROOT_FILES).name}:\n  ui_main.cpp\n", said)

    def test_of_two_sizes_the_smaller_one_counts(self):
        for sizes in ((LONG, LONG - 1), (LONG - 1, LONG)):
            self.write(EXCEPTIONS, "".join(f"file-too-long ui_main.cpp {size}\n" for size in sizes) + f"{TASK}\n")
            self.assertIn(f"may have {LONG - 1}", self.refused())

    def test_a_line_without_a_size_is_not_understood(self):
        self.write(EXCEPTIONS, f"file-too-long ui_main.cpp over 400 lines\n{TASK}\n")
        self.assertIn("may have 400", self.refused())


class WritingExceptions(WholeRun):
    def written(self):
        self.check("--write-exceptions")
        return (self.root / EXCEPTIONS).read_text()

    def test_a_size_only_comes_down(self):
        self.write("ui_main.cpp", "\n" * (LONG + 1))
        self.assertIn(f"file-too-long ui_main.cpp {LONG}\n", self.written())
        self.refused("--write-exceptions")
        self.write("ui_main.cpp", "\n" * (LONG - 30))
        self.assertIn(f"file-too-long ui_main.cpp {LONG - 30}\n", self.written())

    def test_what_is_not_needed_goes_and_the_reasons_stay(self):
        self.write("ui_main.cpp", "\n" * 400)
        self.write("ui_nes.cpp", "")
        self.assertEqual(self.written(), "# sizes\n\n# tasks\n")

    def test_of_two_sizes_one_stays_and_none_of_a_file_that_is_gone(self):
        self.write(EXCEPTIONS, f"file-too-long ui_main.cpp {LONG}\nfile-too-long ui_main.cpp {LONG + 9}\n{TASK}\n")
        self.assertEqual(self.written(), f"file-too-long ui_main.cpp {LONG}\n{TASK}\n")
        self.write(EXCEPTIONS, f"file-too-long ui_main.cpp {LONG}\nfile-too-long ui_main.cpp {LONG + 9}\n{TASK}\n")
        (self.root / "ui_main.cpp").unlink()
        self.assertEqual(self.written(), f"{TASK}\n")

    def test_nothing_is_added(self):
        self.write("ui_main.cpp", "\n" * LONG + "std::thread a(b);")
        before = (self.root / EXCEPTIONS).read_text()
        self.assertEqual(self.written(), before)
        self.assertIn("own-task ui_main.cpp", self.refused())


class Against(WholeRun):
    def test_the_same_passes(self):
        self.passes("--against", "trunk")

    def test_a_branch_that_does_not_exist_fails(self):
        for ref in ("trunc", "", "--all"):
            with self.assertRaises(SystemExit) as end:
                self.check(f"--against={ref}")
            self.assertIn("no branch or commit", str(end.exception.code), ref)

    def test_a_commit_without_the_list_fails(self):
        self.git("rm", "-q", "--cached", EXCEPTIONS)
        self.git("commit", "-q", "-m", "b")
        with self.assertRaises(SystemExit) as end:
            self.check("--against", "trunk")
        self.assertIn("to compare with", str(end.exception.code))

    def test_a_new_or_larger_entry_is_refused(self):
        self.write("ui_main.cpp", "\n" * (LONG + 5) + "std::thread a(b);")
        self.write(EXCEPTIONS, f"file-too-long ui_main.cpp {LONG + 5}\n{TASK}\nown-task ui_main.cpp\n")
        self.passes()
        said = self.refused("--against", "trunk")
        self.assertIn(f"file-too-long ui_main.cpp {LONG + 5}: was {LONG}", said)
        self.assertIn("  own-task ui_main.cpp\n", said)

    def test_a_smaller_one_passes(self):
        self.write("ui_main.cpp", "\n" * (LONG - 5))
        self.write(EXCEPTIONS, f"file-too-long ui_main.cpp {LONG - 5}\n{TASK}\n")
        self.passes("--against", "trunk")

    def test_a_root_file_is_added_with_a_reason(self):
        self.write("boot_screen.cpp", "")
        self.write(ROOT_FILES, "boot_screen.cpp\nui_main.cpp\nui_nes.cpp\n")
        self.assertIn("say behind the name why it has to be there:\n  boot_screen.cpp\n", self.refused("--against", "trunk"))
        self.write(ROOT_FILES, "boot_screen.cpp   the build looks for it here\nui_main.cpp\nui_nes.cpp\n")
        self.passes("--against", "trunk")

    def test_a_reason_stays(self):
        self.write("boot_screen.cpp", "")
        self.write(ROOT_FILES, "boot_screen.cpp   the build looks for it here\nui_main.cpp\nui_nes.cpp\n")
        self.commit()
        self.passes("--against", "trunk")
        self.write(ROOT_FILES, "boot_screen.cpp\nui_main.cpp\nui_nes.cpp\n")
        self.assertIn("why it has to be there:\n  boot_screen.cpp\n", self.refused("--against", "trunk"))

    def test_a_branch_that_is_behind_has_not_changed_what_the_other_did(self):
        self.git("branch", "unit")
        self.write("ui_main.cpp", "\n" * (LONG - 5))
        self.write("ui_nes.cpp", "")
        self.write(EXCEPTIONS, f"file-too-long ui_main.cpp {LONG - 5}\n")
        self.commit()
        self.git("checkout", "-q", "unit")
        self.passes("--against", "trunk")
        self.write("ui_main.cpp", "\n" * LONG + "std::thread a(b);")
        self.write(EXCEPTIONS, f"file-too-long ui_main.cpp {LONG}\n{TASK}\nown-task ui_main.cpp\n")
        said = self.refused("--against", "trunk")
        self.assertIn("since this branch left trunk:\n  own-task ui_main.cpp\n", said)
        self.assertNotIn("file-too-long", said)

    def test_a_branch_with_another_beginning_fails(self):
        self.git("checkout", "-q", "--orphan", "other")
        self.write("ui_main.cpp", "")            # or it would be the very same commit
        self.commit()
        with self.assertRaises(SystemExit) as end:
            self.check("--against", "trunk")
        self.assertIn("no commit in common", str(end.exception.code))

    def test_a_commit_from_before_the_root_list_is_told(self):
        self.assertNotIn("not compared", self.passes("--against", "trunk"))
        self.git("rm", "-q", "--cached", ROOT_FILES)
        self.git("commit", "-q", "-m", "b")
        self.assertIn(f"{Path(ROOT_FILES).name} is not compared", self.passes("--against", "trunk"))


class OldRootFolder(WholeRun):
    LONG_FUNCTION = "void f()\n{\n" + "    a();\n" * 80 + "}\n"

    def rules(self, name):
        """The rules that the file at `name` breaks."""
        return sorted(line.split()[0] for line in self.check()[1].splitlines() if f" {name}" in line and line.startswith("  "))

    def test_a_new_file_follows_the_rules_of_new_code(self):
        self.write("ui_utils.cpp", self.LONG_FUNCTION + "static int s_count;\n")
        self.assertEqual(self.rules("ui_utils.cpp"), ["changeable-static", "function-too-long", "new-root-file", "vague-name"])
        said = self.refused()
        self.assertIn("apps/<id>/ui/", said)
        self.assertIn("at the start to wiring/", said)

    def test_a_file_that_connects_is_new_in_wiring_and_not_here(self):
        self.write("wiring/lamp_wiring.cpp", "static Lamp s_lamp;\nvoid lamp_start() { s_lamp.start(); }\n")
        self.passes()
        self.write("wiring/lamp_wiring.cpp", "void lamp_start() { lv_label_create(page); }\n" + self.LONG_FUNCTION)
        self.assertEqual(self.rules("wiring/lamp_wiring.cpp"), ["draws-in-wiring", "function-too-long"])

    def test_a_header_and_a_file_in_a_new_folder_are_new_too(self):
        for name in ("ui_new.h", "drivers/lamp.cpp"):
            self.write(name, "")
            self.assertEqual(self.rules(name), ["new-root-file"])

    def test_one_with_a_reason_may_be_there_with_static_objects(self):
        self.write("boot_screen.cpp", "static Screen s_screen;\n")
        self.write(ROOT_FILES, "boot_screen.cpp   the build looks for it here\nui_main.cpp\nui_nes.cpp\n")
        self.passes()
        self.write("boot_screen.cpp", self.LONG_FUNCTION)
        self.assertEqual(self.rules("boot_screen.cpp"), ["function-too-long"])

    def test_a_file_has_one_line(self):
        self.write("boot_screen.cpp", "")
        self.write(ROOT_FILES, "boot_screen.cpp   the build looks for it here\nboot_screen.cpp\nui_main.cpp\nui_nes.cpp\n")
        self.assertIn("keep one line:\n  boot_screen.cpp\n", self.refused())

    def test_one_from_before_is_left_as_it_is(self):
        self.write("ui_nes.cpp", self.LONG_FUNCTION + "static int s_count; std::thread a(b);\n")
        self.passes()

    def test_tools_and_new_folders_are_not_in_the_list(self):
        self.write("tools/clock_host_test.cpp", self.LONG_FUNCTION)
        self.write("ui_kit/card.cpp", "")
        self.passes()


class NewFolders(WholeRun):
    def test_the_rules_of_code_are_asked_there(self):
        self.write("ui_kit/card.cpp", "void menu_show();\n")
        self.write("services/radio/hal/radio.cpp", "std::thread a(b);\n")
        self.write("services/radio/last_call.h", "inline int age() { return millis(); }\n")
        self.write("core/app/tests/order_test.cpp", "TEST(nothing) {}\n")
        said = self.refused()
        for finding in ("declared-by-hand ui_kit/card.cpp menu_show()", "own-task services/radio/hal/radio.cpp",
                        "reads-a-clock services/radio/last_call.h", "checks-nothing core/app/tests/order_test.cpp"):
            self.assertIn(f"  {finding}: ", said)


if __name__ == "__main__":
    unittest.main()
