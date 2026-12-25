#!/usr/bin/env python3
"""The page of an app, and a message titled with its name, show the name in its description.

The shell does that for an app that follows the contract. An app from before it makes its own page: it has to
take the title from ui_create_main_page() and ui_app_title() instead of typing it. Titles of sub-pages
(ui_push_page()) are not names of apps and are free.
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TYPED_PAGE = re.compile(r"\bui_create_app_page\s*\(")
MESSAGE_TITLE = re.compile(r'\b(?:create_msgbox\s*\([^,"]*,|ui_msg_pop_up\s*\()\s*"([^"]*)"')
ENTRY_NAME = re.compile(r"\bextern app_t (\w+)")
SHOWN_NAME = re.compile(r'old_app\(\s*"[^"]*",\s*"([^"]*)"')
PAST_NAME = re.compile(r'\{\s*"([^"]*)",\s*"[^"]*"\s*\}')


def read(pattern):
    return {path: path.read_text() for path in sorted(ROOT.glob(pattern))}


def old_app_files(descriptions, sources):
    """The files that define an app the list still opens through its old entry."""
    entries = {name for text in descriptions.values() for name in ENTRY_NAME.findall(text)}
    defined = {name: path for path, text in sources.items() for name in re.findall(r"(?m)^app_t (\w+)\s*=", text)}
    return entries, defined


def app_names(descriptions, past_names):
    names = {name for text in descriptions.values() for name in SHOWN_NAME.findall(text)}
    return {name.lower() for name in names | set(PAST_NAME.findall(past_names))}


def typed_titles(text, names):
    """What a file of an old app types although the description says it."""
    found = [f"line {text.count(chr(10), 0, match.start()) + 1}: ui_create_app_page()" for match in TYPED_PAGE.finditer(text)]
    for match in MESSAGE_TITLE.finditer(text):
        if match.group(1).lower() in names:
            found.append(f'line {text.count(chr(10), 0, match.start(1)) + 1}: a message titled "{match.group(1)}"')
    return found


class AppTitles(unittest.TestCase):
    def setUp(self):
        self.descriptions = read("shell/old_apps/*.cpp")
        self.sources = read("*.cpp")
        self.names = app_names(self.descriptions, (ROOT / "core/app/app_past_names.cpp").read_text())

    def test_no_app_types_its_own_name(self):
        entries, defined = old_app_files(self.descriptions, self.sources)
        self.assertEqual(sorted(entries - set(defined)), [], "entries in shell/old_apps/ that no file defines")
        found = [f"{path.name} {title}" for path in sorted({defined[name] for name in entries})
                 for title in typed_titles(self.sources[path], self.names)]
        self.assertEqual(found, [], "use ui_create_main_page() for the app's page and ui_app_title() for a message "
                                    "titled with its name; the name itself is in shell/old_apps/")

    def test_finds_a_typed_title(self):
        names = {"mic", "lora"}
        self.assertEqual(len(typed_titles('page = ui_create_app_page(parent, "Mic", back);', names)), 1)
        self.assertEqual(len(typed_titles('page = ui_create_app_page(parent, title, back);', names)), 1)
        self.assertEqual(len(typed_titles('create_msgbox(\n    lv_scr_act(),\n    "LoRa", text);', names)), 1)
        self.assertEqual(len(typed_titles('ui_msg_pop_up("Mic", text);', names)), 1)

    def test_leaves_other_titles_alone(self):
        text = 'ui_push_page(page, "Mic"); create_msgbox(lv_scr_act(), "Antenna required", text); ' \
               'ui_create_main_page(parent, back); ui_msg_pop_up(ui_app_title(), text);'
        self.assertEqual(typed_titles(text, {"mic"}), [])

    def test_knows_the_names(self):
        """Without them the check above would find nothing."""
        self.assertIn("walkie talkie", self.names)
        self.assertIn("qrcode", self.names)
        self.assertGreater(len(self.names), 60)


if __name__ == "__main__":
    unittest.main()
