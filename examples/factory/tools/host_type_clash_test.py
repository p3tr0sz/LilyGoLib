#!/usr/bin/env python3
"""Tests of host_type_clash.py on what the compiler really writes: which types of one name are refused."""
import os
import subprocess
import tempfile
import unittest
from pathlib import Path

import host_type_clash

COUNTER = "struct Counter {{ int count = 0; int next() {{ return count += {}; }} }};\n"
USED = "int {}() {{ static Counter counter; return counter.next(); }}\n"
ONE = COUNTER.format(1) + USED.format("one")
TWO = COUNTER.format(2) + USED.format("two")


@unittest.skipUnless(host_type_clash.DUMP, "no llvm-dwarfdump")
class TypeClash(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.folder = Path(os.path.realpath(temporary.name))

    def clashes(self, *files):
        """What is found in a program of these files; "one.cpp" is the first."""
        types = []
        for name, text in zip(("one.cpp", "two.cpp"), files):
            (self.folder / name).write_text(text)
            made = self.folder / f"{name}.o"
            subprocess.run([os.environ.get("CXX") or "c++", "-std=c++17", "-g", "-O1", "-I.", "-c", name, "-o", made],
                           cwd=self.folder, check=True)
            types.append(host_type_clash.types_of(made))
        return [line.replace(f"{self.folder}/", "").strip() for line in host_type_clash.clashes(types)]

    def test_the_same_name_in_two_files(self):
        self.assertEqual(self.clashes(ONE, "\n" + TWO),
                         ["Counter: one.cpp:1, two.cpp:2"])

    def test_a_struct_and_a_class(self):
        self.assertEqual(self.clashes(ONE,
                                      "class Counter { public: int next() { return 1; } };\n" + USED.format("two")),
                         ["Counter: one.cpp:1, two.cpp:1"])

    def test_unions_and_enums(self):
        self.assertEqual(self.clashes("enum class Kind { a }; union Part { int a; };\nKind kind_1; Part part_1;",
                                      "enum class Kind { b }; union Part { char b; };\nKind kind_2; Part part_2;"),
                         ["Kind: one.cpp:1, two.cpp:1", "Part: one.cpp:1, two.cpp:1"])

    def test_the_same_namespace_and_the_same_outer_type(self):
        card = "namespace fake {{ struct Card {{ struct File {{ {} a; }}; File file; }}; Card {}; }}"
        self.assertEqual(self.clashes(card.format("int", "one"), card.format("char", "two")),
                         ["fake::Card: one.cpp:1, two.cpp:1", "fake::Card::File: one.cpp:1, two.cpp:1"])

    def test_other_namespaces(self):
        self.assertEqual(self.clashes("namespace a {" + ONE + "}", "namespace b {" + TWO + "}"), [])

    def test_an_unnamed_namespace(self):
        hidden = "namespace {{ namespace inner {{ {} }} using namespace inner; }}\n{}"
        self.assertEqual(self.clashes(hidden.format(COUNTER.format(1), USED.format("one")),
                                      hidden.format(COUNTER.format(2), USED.format("two"))), [])
        self.assertEqual(self.clashes(hidden.format(COUNTER.format(1), USED.format("one")), TWO), [])

    def test_types_in_functions(self):
        function = "int {}() {{ auto inside = [] {{ {} return Counter().next(); }}; return inside(); }}"
        self.assertEqual(self.clashes(function.format("one", COUNTER.format(1)),
                                      function.format("two", COUNTER.format(2))), [])

        # Kept by the optimizer, or its type is not in the debug information.
        function = ("static __attribute__((noinline)) int same() {{ {} static Counter counter; "
                    "return counter.next(); }}\nint {}() {{ return same(); }}")
        self.assertEqual(self.clashes(function.format(COUNTER.format(1), "one"),
                                      function.format(COUNTER.format(2), "two")), [])

    def test_a_name_from_a_container_is_none(self):
        for typedef in ("typedef struct {{ {0} a; }} {1};", "using {1} = struct {{ {0} a; }};"):
            text = "#include <deque>\n" + typedef + "\nstd::deque<{1}> {2};\nvoid {2}_add() {{ {2}.push_back({{ 1 }}); }}"
            with self.subTest(typedef):
                self.assertEqual(self.clashes(text.format("int", "Job", "jobs"), text.format("char", "Event", "events")), [])
                text += "\n{1} last_of_{2};"
                self.assertEqual(self.clashes(text.format("int", "Job", "jobs"), text.format("char", "Job", "others")),
                                 ["Job: one.cpp:2, two.cpp:2"])

    def test_an_unnamed_type_with_a_name_from_a_typedef(self):
        for text in ("typedef struct {{ {0} a; }} Fake;\nFake {1};", "using Fake = struct {{ {0} a; }};\nFake {1};"):
            self.assertEqual(self.clashes(text.format("int", "one"), text.format("char", "two")),
                             ["Fake: one.cpp:1, two.cpp:1"], text)

    def test_types_in_an_unnamed_type(self):
        text = "struct {{ struct Part {{ {} a; }} part; }} {};\nauto get_{}() {{ return {}.part; }}"
        self.assertEqual(self.clashes(text.format("int", "one", "one", "one"),
                                      text.format("char", "two", "two", "two")), [])

    def test_a_shared_header_by_different_paths(self):
        (self.folder / "sub").mkdir()
        (self.folder / "counter.h").write_text("#pragma once\n#include <vector>\n" + COUNTER.format(1)
                                               + "template <class T> struct Box { T in; };\n"
                                               + "typedef struct { int a; } Plain;\n")
        self.assertEqual(self.clashes('#include "counter.h"\nstd::vector<Box<Counter>> one; Plain plain_1;',
                                      '#include "sub/../counter.h"\nstd::vector<Box<Counter>> two; Plain plain_2;'),
                         [])

    def test_a_type_that_is_only_announced(self):
        self.assertEqual(self.clashes(ONE,
                                      "struct Counter;\nCounter *two;"), [])


if __name__ == "__main__":
    unittest.main()
