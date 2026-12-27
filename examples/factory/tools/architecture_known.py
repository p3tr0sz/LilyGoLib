"""What check_architecture.py lets old code keep: the entries of architecture_exceptions.txt.

An entry is a finding up to its first ": ", so that the advice behind it can change. That of a file that is too long is
"file-too-long <file> <lines>": the most it may have. How the sizes come down is told at the top of that file.
"""
import re
import subprocess
from pathlib import Path

MAX_FILE_LINES = 400
SIZE = re.compile(r"file-too-long (\S+) (\d+)$")


def entry_of(finding):
    return finding.split(": ")[0]


class Known:
    def __init__(self, text):
        lines = [line for line in text.splitlines() if line and not line.startswith("#")]
        self.sizes = {}
        for size in filter(None, map(SIZE.match, lines)):
            self.sizes[size[1]] = min(int(size[2]), self.sizes.get(size[1], int(size[2])))
        self.entries = {line for line in lines if not SIZE.match(line)}       # all but the sizes

    def __len__(self):
        return len(self.entries) + len(self.sizes)

    def limit(self, name):
        return self.sizes.get(name, MAX_FILE_LINES)

    def not_allowed(self, found):
        return {finding for finding in found if entry_of(finding) not in self.entries}

    def dead(self, root, found):
        """The entries of findings that are gone and of long files that are gone. One that only got shorter is none."""
        gone = {f"file-too-long {name} {lines}" for name, lines in self.sizes.items() if not (Path(root) / name).is_file()}
        return self.entries - {entry_of(finding) for finding in found} | gone

    def added_since(self, before):
        """What `before`, the same list of another commit, did not have: entries, and lines for a long file."""
        raised = {f"file-too-long {name} {lines}: was {before.sizes.get(name, 'not in the list')}"
                  for name, lines in self.sizes.items() if lines > before.sizes.get(name, 0)}
        return self.entries - before.entries | raised


def lines_of(path):
    return path.read_text(encoding="utf-8", errors="replace").count("\n") if path.is_file() else 0


def shorter_files(root, known):
    """{file: lines} of the long files that have fewer lines now than their entry says."""
    lines = {name: lines_of(Path(root) / name) for name in known.sizes if (Path(root) / name).is_file()}
    return {name: count for name, count in lines.items() if count < known.sizes[name]}


def brought_down(text, root, found):
    """The text of the list without the entries that are not needed any more and with the smaller sizes. It gets no new
    entry and no larger size: that is a decision, so it is made by hand. Comments and order stay."""
    known = Known(text)
    dead, kept = known.dead(root, found), []
    for line in text.splitlines():
        if size := SIZE.match(line):
            lines = min(known.sizes[size[1]], lines_of(Path(root) / size[1]))
            line = f"file-too-long {size[1]} {lines}"
            is_needed = lines > MAX_FILE_LINES and line not in kept
        else:
            is_needed = line not in dead
        if is_needed:
            kept.append(line)
    return "\n".join(kept) + "\n"


def git(folder, *words):
    return subprocess.run(["git", *words], cwd=folder, capture_output=True, text=True)


def branch_point(ref, folder):
    """The commit where this branch left `ref`: what `ref` got since then is no change of this branch. A ref that does not
    exist ends the program: nothing would be compared."""
    commit = git(folder, "rev-parse", "--verify", "--quiet", "--end-of-options", f"{ref}^{{commit}}")
    if commit.returncode:
        raise SystemExit(f"architecture: FAILED, there is no branch or commit {ref!r} to compare with")
    base = git(folder, "merge-base", commit.stdout.strip(), "HEAD")
    if base.returncode:
        raise SystemExit(f"architecture: FAILED, {ref!r} and this branch have no commit in common to compare with")
    return base.stdout.strip()


def text_at(commit, path):
    """The file at `path` as it is in `commit`, or None when that does not have it."""
    shown = git(path.parent, "show", f"{commit}:./{path.name}")
    return shown.stdout if shown.returncode == 0 else None
