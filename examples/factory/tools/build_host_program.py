#!/usr/bin/env python3
"""Compiles the changed files of a host test, several at once, and links the program. Used by the run_*.sh.

    tools/build_host_program.py [--out FILE] [--stdin-as NAME.cpp] -- <flags> -- <sources> [-- <more to link>]

--out        the program, or a library when it ends in .a; without it the sources are only compiled
--stdin-as   one more source, read from the standard input: for one that a script writes

Objects are kept in build/host_tests/ of the worktree, which git ignores (HOST_TEST_BUILD: another folder);
host_object.py says when one is used again. The program is linked anew each time, from the sources named here and
nothing else, unless two of them have a type of the same name, also one in a library built by this script
(host_type_clash.py says what is not found). HOST_TEST_JOBS: how many files at once, 4 unless set, as others work on the
same computer.

Beside the program, FILE.tests names every TEST() in its sources and libraries, one a line, for run_tests in
test_folder.sh: one that a macro leaves out would not be missed otherwise.
"""
import argparse
import fcntl
import json
import os
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import host_type_clash
from cpp_text import test_names
from host_object import Compiler, FileContents, HostObject, IncludeFolders

WORKTREE = Path(__file__).resolve().parents[3]
UNUSED_DAYS = 1


def split_arguments(arguments):
    """The options, and the lists after each "--"."""
    lists = [[]]
    for argument in arguments:
        if argument == "--":
            lists.append([])
        else:
            lists[-1].append(argument)
    if not 3 <= len(lists) <= 4:
        raise SystemExit(__doc__)
    options, flags, sources, *more = lists
    parser = argparse.ArgumentParser(usage=__doc__)
    parser.add_argument("--out")
    parser.add_argument("--stdin-as", metavar="NAME")
    return parser.parse_args(options), flags, sources, more[0] if more else []


def lock(folder):
    """One run at a time in this worktree. The system unlocks it when the program ends, however it ends."""
    file = open(folder / "lock", "w")
    try:
        fcntl.flock(file, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except BlockingIOError:
        print("waiting for another run that builds host tests in this worktree", file=sys.stderr, flush=True)
        fcntl.flock(file, fcntl.LOCK_EX)
    return file


def remove_unused(objects):
    """Objects of deleted files and old flags, and what a stopped run left behind.

    When only the builder was killed its compilers may still run, so a file can be gone by the time it is looked at.
    """
    long_ago = time.time() - UNUSED_DAYS * 24 * 3600
    for path in objects.iterdir():
        if path.suffix in (".tmp", ".uses"):
            path.unlink(missing_ok=True)
        elif path.suffix == ".o":
            record = path.with_suffix(".json")
            if last_used(record if record.exists() else path) < long_ago:
                path.unlink(missing_ok=True)
                record.unlink(missing_ok=True)


def last_used(path):
    try:
        return path.stat().st_mtime
    except FileNotFoundError:
        return time.time()


def keep_generated(folder, name, text):
    """The source from the standard input as a file, touched only when it is a different one."""
    path = folder / name
    if not path.exists() or path.read_text() != text:
        path.write_text(text)
    return str(path)


def compile_changed(objects, contents, folders):
    """False when a file does not compile. Files not started by then are left out."""
    changed = [each for each in objects if not each.up_to_date(contents, folders)]
    failed = []

    def compile_one(each):
        if not failed and not each.compile(contents, folders):
            failed.append(each)

    with ThreadPoolExecutor(int(os.environ.get("HOST_TEST_JOBS") or 4)) as pool:
        list(pool.map(compile_one, changed))
    for each in failed or objects:
        sys.stderr.write(each.said)
    return not failed


def types_file(library):
    return Path(f"{library}.types")


def tests_file(out):
    return Path(f"{out}.tests")


def name_tests(out, sources, more):
    names = [name for source in sources if not source.endswith(".c")
             for name in test_names(Path(source).read_text(errors="replace"))]
    in_libraries = [tests_file(library).read_text() for library in more if tests_file(library).exists()]
    tests_file(out).write_text("".join([*(f"{name}\n" for name in names), *in_libraries]))


def types_are_unique(objects, more):
    """Also compared with those of the libraries, of which nobody knows yet what the linker takes."""
    if not host_type_clash.DUMP:
        print("no llvm-dwarfdump, so types of the same name are not found", file=sys.stderr)
    in_libraries = [types for library in more if types_file(library).exists()
                    for types in json.loads(types_file(library).read_text())]
    found = list(host_type_clash.clashes([each.types for each in objects] + in_libraries))
    if found:
        print("Types of the same name in one program, which the linker mixes up. Rename one, or put it in an unnamed "
              "namespace:", *found, sep="\n", file=sys.stderr)
    return not found


def link(out, compiler, flags, objects, more):
    files = [str(each.path) for each in objects]
    if out.endswith(".a"):
        types_file(out).write_text(json.dumps([each.types for each in objects]))
        command = ["ar", "-rcs", out, *files]
    else:
        command = [compiler, *flags, *files, *more, "-o", out]
    return subprocess.run(command).returncode == 0


def build(options, flags, sources, more, folder):
    objects_folder, generated = folder / "objects", folder / "generated"
    for each in (objects_folder, generated):
        each.mkdir(exist_ok=True)
    remove_unused(objects_folder)
    if options.stdin_as:
        sources = [*sources, keep_generated(generated, options.stdin_as, sys.stdin.read())]

    programs = {"c": os.environ.get("CC") or "cc", "c++": os.environ.get("CXX") or "c++"}
    language_of = {source: "c" if source.endswith(".c") else "c++" for source in sources}
    compilers = {language: Compiler(programs[language], language, flags, folder)
                 for language in set(language_of.values())}
    objects = [HostObject(objects_folder, compilers[language_of[source]], os.path.abspath(source))
               for source in sources]
    if not compile_changed(objects, FileContents(), IncludeFolders(flags, folder, sources)):
        return False
    if not options.out:
        return True
    name_tests(options.out, sources, more)
    return types_are_unique(objects, more) and link(options.out, programs["c++"], flags, objects, more)


def main():
    options, flags, sources, more = split_arguments(sys.argv[1:])
    if not sources and not options.stdin_as:
        raise SystemExit("no sources")
    folder = Path(os.environ.get("HOST_TEST_BUILD") or WORKTREE / "build" / "host_tests").resolve()
    folder.mkdir(parents=True, exist_ok=True)
    if options.out:
        options.out = os.path.abspath(options.out)
        Path(options.out).unlink(missing_ok=True)      # a failure leaves no program of an earlier run
    with lock(folder):
        return 0 if build(options, flags, sources, more, folder) else 1


if __name__ == "__main__":
    sys.exit(main())
