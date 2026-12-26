#!/usr/bin/env python3
"""Tests of architecture_statics.py: which variables count as changeable and static."""
import unittest

from architecture_statics import changeable_statics


class ChangeableStatics(unittest.TestCase):
    def test_a_variable_at_file_level_or_in_a_namespace(self):
        for code in ("static int count;", "int count = 0;", "namespace {\nThing count;\n}", "Thing count{ 1 };",
                     "namespace qr {\nnamespace {\nstd::vector<int> count = { 1, 2 };\n}\n}", "inline int count = 3;",
                     "static const char *count = nullptr;", "std::atomic<int> count{ 0 };", "int count[4][2] = {};",
                     "static std::function<void()> count;", "static void (*count)(int) = nullptr;",
                     "void f() {}\nint count = 1;", "struct A { int a; };\nint count;", "#include <a.h>\nint count;",
                     "bool operator==(A a, A b) { return false; }\nint count;", "static Thing &count = thing();",
                     "constinit int count = 0;", "static constinit int count = 0;"):
            with self.subTest(code):
                self.assertEqual(changeable_statics(code), ["count"])

    def test_one_in_a_function_or_a_class(self):
        self.assertEqual(changeable_statics("int f()\n{\n    static int calls = 0;\n    return calls++;\n}"), ["calls"])
        self.assertEqual(changeable_statics("class A {\n    static A *open_;\n    int b;\n};"), ["open_"])
        self.assertEqual(changeable_statics("void f() { thread_local int depth; }"), ["depth"])
        self.assertEqual(changeable_statics("void f() { static Thing s_thing(1, 2); }"), ["s_thing"])

    def test_constants_functions_and_members_are_fine(self):
        for code in ("static constexpr int COUNT = 3;", "static const char *const NAMES[] = { a, b };", "const int COUNT = 3;",
                     "constexpr AppDescription app = {\n    a, b,\n};", "extern const AppDescription app;",
                     "static constexpr const char *NAME = a;", "static AppInstance create(const AppContext &context)\n{\n    int a = 1;\n}",
                     "AppInstance create(const AppContext &);", "class A {\n    int count_ = 0;\n    static void back_cb(lv_event_t *event);\n};",
                     "using Names = std::vector<int>;", "enum class Kind { One, Two };", "LV_IMG_DECLARE(img_qrcode);",
                     "Screen::Screen(int a) : a_(a), b_{ a } { build(); }", "static void (*const DO[])(int) = { a };",
                     "void f() { static const Thing thing(1); int a; a = 3; }", "bool operator<(A a, A b) { return a.b < b.b; }",
                     "static std::string text(const std::map<int, int> &all) { return {}; }", "namespace qr {\n}",
                     "A &A::operator=(const A &other)\n{\n    x = other.x;\n    return *this;\n}", "constinit const int COUNT = 3;",
                     "bool A::operator==(const A &other) const = default;"):
            with self.subTest(code):
                self.assertEqual(changeable_statics(code), [])

    def test_a_variable_together_with_its_type(self):
        for code in ("static struct { int a; } state;", "static struct State { int a; } state;", "struct State { int a; } state;",
                     "namespace {\nstruct { struct { int b; } a; } state = {};\n}", "static enum class Kind : uint8_t { a, b } state;",
                     "void f() { static struct { int a; int b; } state; }", "static struct tm state;", "static struct node *state;",
                     "static const struct { int a; } *state;"):
            with self.subTest(code):
                self.assertEqual(changeable_statics(code), ["state"])
        for code in ("static const struct { int a; } TABLE[] = { { 1 } };", "typedef struct { int a; } State;", "struct State;",
                     "struct State { int a; };\nvoid f() {}", "struct State final { int a; };", "void f(struct tm &now) { now = {}; }",
                     "typedef struct tm State;", "void f() { struct { int a; } state; }"):
            with self.subTest(code):
                self.assertEqual(changeable_statics(code), [])

    def test_one_in_a_type_that_has_a_variable(self):
        self.assertEqual(changeable_statics("static struct A { static int calls; int b; } state;"), ["calls", "state"])
        self.assertEqual(changeable_statics("static constexpr struct { struct { static int calls; } b; } TABLE = {};"), ["calls"])


if __name__ == "__main__":
    unittest.main()
