#!/usr/bin/env python3
"""run_wifi_station_host_test.sh compiles the files of its own worktree, also when another worktree runs it at the same
time and both keep their objects in one folder (HOST_TEST_BUILD). Nothing is compiled: a stand-in for the builder says
where the links of its run lead to, after it let the other worktree run."""
import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
SCRIPT = "run_wifi_station_host_test.sh"
COPIED = [TOOLS / SCRIPT, TOOLS / "test_folder.sh", *sorted((TOOLS / "wifi_station_host").iterdir()),
          *sorted((TOOLS.parent / "core/lifecycle").glob("*.*")), *sorted((TOOLS.parent / "services/wifi").glob("*.*")),
          *sorted((TOOLS.parent / "services/wifi").glob("*/wifi_*")),
          TOOLS.parent / "services/web_desktop/web_link_gate.h", TOOLS.parent / "web_link_gate.cpp"]
BUILDER = """#!/usr/bin/env python3
import os, subprocess, sys
from pathlib import Path
other = os.environ.pop("RUNS_MEANWHILE", None)
if other:
    subprocess.run([other], check=True, stdout=subprocess.DEVNULL)
for argument in sys.argv[1:]:
    folder = Path(argument.removeprefix("-I"))
    for path in [folder, *folder.rglob("*")] if folder.is_absolute() else []:
        if path.is_file():
            print("uses", path.resolve())
program = Path(sys.argv[sys.argv.index("--out") + 1])
program.write_text("#!/bin/sh\\necho '  ok   a_test'\\n")
program.chmod(0o755)
Path(f"{program}.tests").write_text("a_test\\n")
"""


class WifiStationLinks(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.folder = Path(temporary.name).resolve()

    def worktree(self, name):
        root = self.folder / name / "examples/factory"
        for path in COPIED:
            copy = root / path.relative_to(TOOLS.parent)
            copy.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy(path, copy)
        builder = root / "tools/build_host_program.py"
        builder.write_text(BUILDER)
        builder.chmod(0o755)
        return root

    def test_two_worktrees_with_one_folder_for_objects(self):
        one, other = self.worktree("one"), self.worktree("other")
        settings = {**os.environ, "HOST_TEST_BUILD": str(self.folder / "shared"),
                    "RUNS_MEANWHILE": str(other / "tools" / SCRIPT)}
        run = subprocess.run([one / "tools" / SCRIPT], env=settings, capture_output=True, text=True)
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        used = {line.removeprefix("uses ") for line in run.stdout.splitlines() if line.startswith("uses ")}
        self.assertIn(str(one / "services/wifi/esp/wifi_resource_esp.cpp"), used)
        self.assertEqual([path for path in used if not path.startswith(f"{one}/")], [])


if __name__ == "__main__":
    unittest.main()
