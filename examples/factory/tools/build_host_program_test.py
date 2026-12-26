#!/usr/bin/env python3
"""Tests of build_host_program.py: whatever changes is in the next program, and nothing else is compiled again.

Each test builds a small program in a folder of its own. The compiler is a script that notes what it compiles.
What went into the program is read from its file, as macOS takes most of a second to start a new program. The
tests mostly wait for compilers, so several run at once.
"""
import os
import signal
import subprocess
import sys
import tempfile
import time
import unittest
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from unittest import mock

import build_host_program

TOOLS = Path(__file__).resolve().parent
BUILDER = TOOLS / "build_host_program.py"
COMPILER = """#!/bin/sh
# {version}
for word; do case "$word" in -###) plan=1;; *.cpp|*.c) source="$word";; esac; done
if [ -n "$plan" ]; then {plan}; elif [ -n "$source" ]; then echo "$(basename "$source")" >> "{log}"; {meanwhile}; fi
exec c++ "$@"
"""
SCRIPT = """set -euo pipefail
. "{tools}/test_folder.sh"
"{tools}/build_host_program.py" --out "{folder}/program" -- -DLIFECYCLE_HOST_TEST -I"{tools}" -- \\
    "{tools}/lifecycle_host_test.cpp" "{folder}/src/sum_test.cpp"
run_tests "{folder}/program"
REACHED_THE_END=yes
"""
FILES = {
    "main.cpp": '#include "value.h"\nint other();\nchar value[] = "value " VALUE;\nint main() { return other(); }\n',
    "other.cpp": 'char text[] = "other 0";\nint other() { return 0; }\n',
    "value.h": '#define VALUE "0"\n',
}
ALL = ["main.cpp", "other.cpp"]


class BuildHostProgram(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.folder = Path(temporary.name)
        self.log, self.program = self.folder / "compiled", self.folder / "program"
        for name, text in FILES.items():
            self.write(name, text)
        self.use_compiler()

    def write(self, name, text):
        path = self.folder / "src" / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
        return path

    def use_compiler(self, version="1", meanwhile=":", plan=":"):
        compiler = self.folder / "compiler"
        compiler.write_text(COMPILER.format(version=version, log=self.log, meanwhile=meanwhile, plan=plan))
        compiler.chmod(0o755)

    def start(self, *flags, sources=ALL, more=(), options=(), environment=()):
        source_folder = self.folder / "src"
        command = [BUILDER, "--out", self.program, *options, "--", f"-I{source_folder}", *flags, "--",
                   *(source_folder / name for name in sources), "--", *more]
        settings = {"CXX": str(self.folder / "compiler"), "CC": str(self.folder / "compiler"),
                    "HOST_TEST_BUILD": str(self.folder / "build")}
        return subprocess.Popen(command, env={**os.environ, **settings, **dict(environment)}, stdin=subprocess.PIPE,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, start_new_session=True)

    def build(self, *flags, stdin="", **how):
        """(files compiled, exit status of the builder, what it said)"""
        self.log.write_text("")
        run = self.start(*flags, **how)
        said, _ = run.communicate(stdin)
        return sorted(self.log.read_text().split()), run.returncode, said

    def assert_builds(self, compiled, *flags, holds="", **how):
        self.assertEqual(self.build(*flags, **how), (compiled, 0, ""))
        self.assertIn(holds.encode(), self.program.read_bytes())

    def write_other(self, text, before=""):
        self.write("other.cpp", f"{before}char text[] = {text};\nint other() {{ return 0; }}\n")

    def test_nothing_is_compiled_twice(self):
        self.assert_builds(ALL)
        self.assert_builds([])

    def test_a_changed_source(self):
        self.assert_builds(ALL)
        self.write_other('"other 5"')
        self.assert_builds(["other.cpp"], holds="other 5")

    def test_a_changed_header_also_with_its_old_size_and_time(self):
        self.assert_builds(ALL)
        header = self.folder / "src/value.h"
        before = header.stat()
        header.write_text('#define VALUE "7"\n')
        os.utime(header, ns=(before.st_atime_ns, before.st_mtime_ns))
        self.assert_builds(["main.cpp"], holds="value 7")

    def test_a_header_put_back(self):
        self.assert_builds(ALL)
        self.write("value.h", '#define VALUE "7"\n')
        self.assert_builds(["main.cpp"], holds="value 7")
        self.write("value.h", FILES["value.h"])
        self.assert_builds(["main.cpp"], holds="value 0")

    def test_a_changed_flag(self):
        self.write_other("OTHER")
        self.assert_builds(ALL, '-DOTHER="flag 1"', holds="flag 1")
        self.assert_builds(ALL, '-DOTHER="flag 2"', holds="flag 2")
        self.assert_builds([], '-DOTHER="flag 1"', holds="flag 1")

    def test_a_changed_compiler(self):
        self.assert_builds(ALL)
        self.use_compiler(version="2, longer")
        self.assert_builds(ALL)

    def test_a_deleted_source_is_not_in_the_program(self):
        self.assert_builds(ALL)
        (self.folder / "src/other.cpp").unlink()
        compiled, status, said = self.build(sources=["main.cpp"])
        self.assertEqual((compiled, status), ([], 1))
        self.assertIn("other()", said)
        self.assertFalse(self.program.exists())

    def test_a_source_named_but_not_there(self):
        self.assert_builds(ALL)
        (self.folder / "src/other.cpp").unlink()
        self.assertEqual(self.build()[1], 1)

    def test_a_deleted_header(self):
        self.assert_builds(ALL)
        (self.folder / "src/value.h").unlink()
        compiled, status, said = self.build()
        self.assertEqual((compiled, status), (["main.cpp"], 1))
        self.assertIn("value.h", said)

    def test_a_renamed_and_an_added_source(self):
        self.assert_builds(ALL)
        (self.folder / "src/other.cpp").rename(self.folder / "src/renamed.cpp")
        self.write("added.cpp", "int added = 0;\n")
        self.assert_builds(["added.cpp", "renamed.cpp"], sources=["main.cpp", "renamed.cpp", "added.cpp"])

    def test_a_new_header_in_front_of_another_of_its_name(self):
        first, second = self.folder / "src/first", self.folder / "src/second"
        first.mkdir()
        self.write("second/size.h", '#define SIZE "second"\n')
        self.write_other("SIZE", before="#include <size.h>\n")
        flags = (f"-I{first}", f"-I{second}")
        self.assert_builds(ALL, *flags, holds="second")
        self.write("first/size.h", '#define SIZE "first"\n')
        self.assert_builds(["other.cpp"], *flags, holds="first")

    def assert_new_header_is_seen(self, new, *flags, environment=(), **how):
        """`new` comes before the size.h at the end of the search."""
        self.write_other("SIZE", before='#include "size.h"\n')
        last = self.write("last/size.h", '#define SIZE "last"\n').parent
        settings = {"CPATH": "", "CPLUS_INCLUDE_PATH": "", **dict(environment)}
        settings["CPLUS_INCLUDE_PATH"] += f":{last}"
        self.build(*flags, environment=settings, **how)
        self.assertIn(b"last", self.program.read_bytes())
        new.write_text('#define SIZE "first"\n')
        self.assert_builds(["other.cpp"], *flags, holds="first", environment=settings, **how)

    def test_a_new_header_in_each_kind_of_include_folder(self):
        for number, (flags, environment) in enumerate((
                (["-I{}"], {}), (["-I", "{}"], {}), (["-isystem{}"], {}), (["-isystem", "{}"], {}), (["-iquote{}"], {}),
                (["-iquote", "{}"], {}), ([], {"CPATH": "{}"}), ([], {"CPLUS_INCLUDE_PATH": "/not/there:{}"}))):
            folder = self.folder / f"outside {number}"
            folder.mkdir()
            self.assert_new_header_is_seen(
                folder / "size.h", *(flag.format(folder) for flag in flags),
                environment={name: value.format(folder) for name, value in environment.items()})

    def test_a_new_header_behind_a_link(self):
        (self.folder / "outside").mkdir()
        (self.folder / "src/linked").symlink_to(self.folder / "outside")
        (self.folder / "outside/back").symlink_to(self.folder / "src")
        self.write_other("SIZE", before='#if __has_include("linked/size.h")\n#include "linked/size.h"\n#else\n'
                                        '#define SIZE "without"\n#endif\n')
        self.assert_builds(ALL, holds="without")
        (self.folder / "outside/size.h").write_text('#define SIZE "linked"\n')
        self.assert_builds(["other.cpp"], holds="linked")

    def test_a_new_header_beside_a_source_outside_the_include_folders(self):
        apart = self.folder / "apart"
        apart.mkdir()
        (apart / "other.cpp").symlink_to(self.folder / "src/other.cpp")
        self.assert_new_header_is_seen(apart / "size.h", sources=["main.cpp", apart / "other.cpp"])

    def test_other_ways_to_name_headers_are_refused(self):
        for flag in ("-idirafter/tmp", "-include", "-F/tmp", "-Wp,-I/tmp", "@flags"):
            _, status, said = self.build(flag)
            self.assertEqual(status, 1)
            self.assertIn(f"{flag}: headers named in this way", said)

    def test_a_changed_include_path_in_the_environment(self):
        self.write_other("SIZE", before="#include <size.h>\n")
        self.use_compiler(plan="exit 0")               # one whose plan does not tell what it has from there
        folders = {name: self.write(f"{name}/size.h", f'#define SIZE "size {name}"\n').parent for name in "ab"}
        for name, compiled in (("a", ALL), ("b", ALL), ("a", [])):
            self.assert_builds(compiled, holds=f"size {name}", environment={"CPATH": str(folders[name])})

    def test_a_new_header_a_source_asked_for(self):
        self.write_other("EXTRA", before='#if __has_include("extra.h")\n#define EXTRA "with extra"\n'
                                         '#else\n#define EXTRA "without"\n#endif\n')
        self.assert_builds(ALL)
        self.write("extra.h", "")
        self.assert_builds(["other.cpp"], holds="with extra")

    def test_a_header_changed_while_it_is_compiled(self):
        header, once = self.folder / "src/value.h", self.folder / "once"
        # The first time main.cpp is compiled, the header changes as soon as the compiler has read it.
        self.use_compiler(meanwhile=f"""if [ ! -e "{once}" ] && [ "${{source##*/}}" = main.cpp ]; then
            c++ "$@"; status=$?; touch "{once}"; echo '#define VALUE "9"' > "{header}"; exit $status; fi""")
        self.assert_builds(ALL, holds="value 0")
        self.assert_builds(["main.cpp"], holds="value 9")
        self.assert_builds([], holds="value 9")

    def test_an_error_until_it_is_corrected(self):
        self.write("other.cpp", "int other() { return nothing; }\n")
        for _ in range(2):
            compiled, status, said = self.build()
            self.assertIn("other.cpp", compiled)
            self.assertEqual(status, 1)
            self.assertIn("nothing", said)
            self.assertFalse(self.program.exists())
        self.write("other.cpp", FILES["other.cpp"])
        self.assertEqual(self.build()[1], 0)

    def test_an_error_leaves_no_program_of_before(self):
        self.assert_builds(ALL)
        self.write("other.cpp", "int other() { return nothing; }\n")
        self.assertEqual(self.build()[1], 1)
        self.assertFalse(self.program.exists())
        self.assertEqual(self.build(sources=[])[1:], (1, "no sources\n"))

    def test_a_warning_is_repeated(self):
        self.write("other.cpp", "int other() { int unused; return 0; }\n")
        for compiled in (ALL, []):
            again, status, said = self.build("-Wall")
            self.assertEqual((again, status), (compiled, 0))
            self.assertIn("unused", said)

    def test_a_generated_source(self):
        how = {"sources": ["main.cpp"], "options": ["--stdin-as", "made.cpp"]}
        made = 'char text[] = "made %d"; int other() { return 0; }'
        self.assert_builds(["made.cpp", "main.cpp"], stdin=made % 1, holds="made 1", **how)
        self.assert_builds([], stdin=made % 1, holds="made 1", **how)
        self.assert_builds(["made.cpp"], stdin=made % 2, holds="made 2", **how)

    def test_a_library_of_c_files(self):
        self.write("part.c", "char part_text[] = PART;\nint part(void) { return 0; }\n")
        self.write("other.cpp", 'extern "C" int part(void);\nint other() { return part(); }\n')
        program, library = self.program, self.folder / "parts.a"
        for part in ("part 4", "part 6"):
            self.program = library
            self.assertEqual(self.build(f'-DPART="{part}"', sources=["part.c"]), (["part.c"], 0, ""))
            self.program = program
            self.assertEqual(self.build(more=[library])[1], 0)
            self.assertIn(part.encode(), program.read_bytes())

    def run_script(self, tests):
        """Runs a test script with these tests; (exit status, what it said)"""
        self.write("sum_test.cpp", f'#include "host_test.h"\n{tests}\n')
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

    def test_a_library_with_a_test_that_is_not_linked(self):
        for name in ("a", "b"):
            self.write(f"{name}_test.cpp", f'#include "host_test.h"\nTEST({name}) {{}}\n')
        program, self.program = self.program, self.folder / "parts.a"
        self.assertEqual(self.build(f"-I{TOOLS}", sources=["a_test.cpp"])[1], 0)
        library, self.program = self.program, program
        self.assertEqual(self.build(f"-I{TOOLS}", sources=[*ALL, "b_test.cpp"], more=[library])[1], 0)
        self.assertEqual(Path(f"{program}.tests").read_text().split(), ["b", "a"])

    def test_two_types_of_one_name_until_one_is_renamed(self):
        watch = "struct {} {{ int a; int tick() {{ return a++; }} }};\nint {}() {{ return {}{{}}.tick(); }}\n"
        self.write("other.cpp", watch.format("Watch", "other", "Watch"))
        self.write("third.cpp", "\n" + watch.format("Watch", "third", "Watch"))
        sources = [*ALL, "third.cpp"]
        for _ in range(2):
            _, status, said = self.build(sources=sources)
            self.assertEqual(status, 1)
            self.assertRegex(said, r"Watch: \S+/other.cpp:1, \S+/third.cpp:2")
            self.assertFalse(self.program.exists())
        self.write("third.cpp", watch.format("Clock", "third", "Clock"))
        self.assert_builds(["third.cpp"], sources=sources)

    def test_a_type_of_a_library_and_one_of_the_program(self):
        watch = "struct {} {{ int a; int tick() {{ return a++; }} }};\nint other() {{ return {}{{}}.tick(); }}\n"
        self.write("other.cpp", watch.format("Watch", "Watch"))
        program, library = self.program, self.folder / "parts.a"
        self.program = library
        self.assertEqual(self.build(sources=["other.cpp"])[1:], (0, ""))
        self.program = program
        main = "int other();\nstruct {} {{ long b; }};\nint main() {{ {} w{{}}; return other() + w.b; }}\n"
        self.write("main.cpp", main.format("Watch", "Watch"))
        _, status, said = self.build(sources=["main.cpp"], more=[library])
        self.assertEqual(status, 1)
        self.assertRegex(said, r"Watch: \S+/main.cpp:2, \S+/other.cpp:1")
        self.write("main.cpp", main.format("Clock", "Clock"))
        self.assertEqual(self.build(sources=["main.cpp"], more=[library])[1:], (0, ""))

    def test_two_runs_at_once(self):
        self.log.write_text("")
        runs = [self.start(f"-DRUN={run}") for run in (1, 1, 2)]
        for run in runs:
            run.communicate("")
        self.assertEqual([run.returncode for run in runs], [0, 0, 0])
        self.assertEqual(sorted(self.log.read_text().split()), sorted(ALL * 2))

    def start_and_wait_for_a_compiler(self):
        run = self.start()
        while not self.log.exists() or not self.log.read_text():
            self.assertIsNone(run.poll(), "ended before it compiled anything")
            time.sleep(0.01)
        return run

    def test_what_a_stopped_run_left(self):
        self.use_compiler(meanwhile="exec sleep 60")
        run = self.start_and_wait_for_a_compiler()
        os.killpg(run.pid, signal.SIGKILL)
        run.communicate()
        self.use_compiler()
        self.assert_builds(ALL)
        self.assertEqual({path.suffix for path in (self.folder / "build/objects").iterdir()}, {".o", ".json"})

    def test_compilers_that_go_on_when_only_the_builder_is_killed(self):
        busy = self.write("busy", "")
        self.use_compiler(meanwhile=f"""cd "{self.folder}/build/objects"
            while [ -e "{busy}" ]; do touch $$.{{1..300}}.tmp; rm -f $$.*.tmp; done; exit 1""")
        run = self.start_and_wait_for_a_compiler()
        os.kill(run.pid, signal.SIGKILL)
        run.wait()
        try:
            self.use_compiler()
            self.assert_builds(ALL)
            for _ in range(10):
                self.assert_builds([])
        finally:
            busy.unlink()
            run.communicate()                          # until those compilers have ended too

    def test_files_gone_before_they_are_looked_at(self):
        gone = [self.folder / name for name in ("a.1.tmp", "a.1.uses", "a.o")]
        old, new = self.write("old.o", ""), self.write("new.o", "")
        os.utime(old, (0, 0))
        with mock.patch.object(Path, "iterdir", return_value=[*gone, old, new]):
            build_host_program.remove_unused(self.folder)
        self.assertEqual((old.exists(), new.exists()), (False, True))


def run(test):
    result = unittest.TestResult()
    test.run(result)
    return [trace for _, trace in result.failures + result.errors]


def main():
    tests = list(unittest.defaultTestLoader.loadTestsFromTestCase(BuildHostProgram))
    with ThreadPoolExecutor(4) as pool:
        problems = sum(pool.map(run, tests), [])
    print(*problems, f"Ran {len(tests)} tests: {'FAILED' if problems else 'OK'}", sep="\n")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
