"""One compiled source file of a host test, and when it may be used again (build_host_program.py).

It may only when everything that went into it is the same: compiler, flags, and the contents of the source and of
every header, the system's too. Contents, not times: make 3.81 of macOS compares whole seconds, so it misses a file
changed in the second it was compiled, and one replaced by an older copy.

A new header in front of the one that was used is noticed in every folder named by a flag or the environment, and below
the folders of the sources. Not noticed, so do not use it here: a new header that only __has_include(A_MACRO) asks
for, or that is beside a header outside all those folders; the file of an .incbin or #embed; and a folder that is
renamed, with another one in its place, while a file is compiled.
"""
import hashlib
import json
import os
import re
import shutil
import subprocess
from pathlib import Path

import host_type_clash

ASKED_FOR = re.compile(rb'__has_include(?:_next)?\s*\(\s*[<"]([^>"]+)[>"]')
ESCAPED = re.compile(r"\\([ #\\])")
INCLUDE_PATHS = ("CPATH", "C_INCLUDE_PATH", "CPLUS_INCLUDE_PATH")
READ_BY_COMPILERS = (*INCLUDE_PATHS, "SDKROOT", "MACOSX_DEPLOYMENT_TARGET")
INCLUDE_FLAG = re.compile(r"(-I|-isystem|-iquote)(.*)", re.S)
# Other ways to name a folder or file to include, or to hide such a flag. Nobody needs them, so they are refused.
UNKNOWN_FLAG = re.compile(r"-i|-F|-X|-Wp,|-cxx-isystem|--include|@")


def digest(*parts):
    return hashlib.sha256(json.dumps(parts, sort_keys=True).encode()).hexdigest()


# Another version of these files does not trust the records.
RECORDED_BY = digest(Path(__file__).read_text(), Path(host_type_clash.__file__).read_text(), host_type_clash.DUMP)


class FileContents:
    """Hashes of files, each read once while it stays as it is."""

    def __init__(self):
        self.known = {}        # path: (time of its last change, hash, names in __has_include)
        self.at_start = {}

    def now(self, path):
        while True:
            changed = os.stat(path).st_ctime_ns        # not st_mtime: cp -p and git can set that back
            if self.known.get(path, (None,))[0] == changed:
                return self.known[path]
            data = Path(path).read_bytes()
            asked = [os.path.basename(name.decode(errors="replace")) for name in ASKED_FOR.findall(data)]
            if os.stat(path).st_ctime_ns == changed:
                self.known[path] = (changed, hashlib.sha256(data).hexdigest(), asked)

    def when_started(self, path):
        """The same without looking again, for the objects of earlier runs; None: no such file."""
        if path not in self.at_start:
            try:
                self.at_start[path] = self.now(path)[1]
            except OSError:
                self.at_start[path] = None
        return self.at_start[path]


class IncludeFolders:
    """Which files the include folders have. A new header can take the place of another one of its name."""

    def __init__(self, flags, compiled_in, sources):
        self.places = {}
        folders = [*self.named_in(flags), *self.named_by_environment(), *map(os.path.dirname, sources)]
        seen = set()
        for folder in {os.path.join(compiled_in, folder) for folder in folders}:
            for parent, inside, names in os.walk(folder, followlinks=True):
                parent = os.path.realpath(parent)
                if parent in seen:
                    inside.clear()                     # inside another folder, or a link back
                    continue
                seen.add(parent)
                for name in names:
                    self.places.setdefault(name, []).append(parent)

    @staticmethod
    def named_in(flags):
        rest = iter(flags)
        for flag in rest:
            if named := INCLUDE_FLAG.fullmatch(flag):
                yield named[2] or next(rest)
            elif UNKNOWN_FLAG.match(flag):
                raise SystemExit(f"{flag}: headers named in this way are not known to host_object.py")

    @staticmethod
    def named_by_environment():
        for name in INCLUDE_PATHS:
            if os.environ.get(name):
                yield from os.environ[name].split(os.pathsep)      # an empty one is the current folder

    def with_names(self, names):
        return digest([[name, sorted(self.places.get(name, []))] for name in sorted(names)])


class Compiler:
    def __init__(self, program, language, flags, folder):
        self.has_types = language == "c++"             # C has no functions in types that could be mixed up
        self.command = [program, "-x", language, *(["-g"] if self.has_types else []), *flags]
        self.folder = folder                           # compiles there, so it does not matter where a script is called
        found = shutil.which(program)
        if not found:
            raise SystemExit(f"no compiler {program}")
        state = os.stat(found)
        # What the driver would run: names its version, the SDK and the target.
        plan = subprocess.run([*self.command, "-###", "-c", os.devnull, "-o", "none.o"], cwd=folder,
                              capture_output=True, text=True)
        surroundings = [os.environ.get(name) for name in READ_BY_COMPILERS]
        self.identity = digest(RECORDED_BY, found, state.st_size, state.st_mtime_ns, self.command, plan.stderr,
                               surroundings)


class HostObject:
    def __init__(self, folder, compiler, source):
        self.compiler, self.source = compiler, source
        name = f"{Path(source).stem}-{digest(compiler.identity, source)[:16]}"
        self.path = folder / f"{name}.o"
        self.record = folder / f"{name}.json"          # what went into the object; written last
        self.said, self.types = "", {}

    def up_to_date(self, contents, folders):
        """Whether the object of an earlier run is still right. `said` and `types` are then as they were."""
        try:
            record = json.loads(self.record.read_text())
        except (OSError, ValueError):
            return False
        if not self.path.exists() or folders.with_names(record["names"]) != record["places"]:
            return False
        if any(contents.when_started(path) != was for path, was in record["inputs"].items()):
            return False
        os.utime(self.record)                          # still in use, see remove_unused()
        self.said, self.types = record["said"], record["types"]
        return True

    def compile(self, contents, folders):
        """True when it compiled. What the compiler said is in `said`, the types in the object in `types`."""
        self.record.unlink(missing_ok=True)
        made, uses = (self.path.with_suffix(f".{os.getpid()}.{kind}") for kind in ("tmp", "uses"))
        uses.touch()
        started = uses.stat().st_ctime_ns              # by the clock of the file system, as the times compared with it
        run = subprocess.run([*self.compiler.command, "-MD", "-MF", str(uses), "-c", self.source, "-o", str(made)],
                             cwd=self.compiler.folder, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                             text=True, errors="replace")
        self.said = run.stdout
        if run.returncode == 0:
            self.types = host_type_clash.types_of(made) if self.compiler.has_types else {}
            made.replace(self.path)
            self.write_record(self.read_uses(uses.read_text()), started, contents, folders)
        uses.unlink(missing_ok=True)                   # a compiler that fails removes it
        return run.returncode == 0

    def read_uses(self, rule):
        """The files in the makefile rule the compiler wrote."""
        files = rule.replace("\\\n", " ").split(": ", 1)[1]
        words = re.findall(r"(?:\\.|[^\s\\])+", files)
        paths = (ESCAPED.sub(r"\1", word).replace("$$", "$") for word in words)
        return {self.shortest(os.path.join(self.compiler.folder, path)) for path in paths}

    @staticmethod
    def shortest(path):
        """One name for a file that is included as a/../b.h, c/../b.h and so on, so that it is read once."""
        short = os.path.normpath(path)
        return short if os.path.exists(short) and os.path.samefile(short, path) else path

    def write_record(self, uses, started, contents, folders):
        inputs, names = {}, set()
        for path in uses:
            try:
                changed, inputs[path], asked = contents.now(path)
            except OSError:
                return
            if changed >= started:
                return             # changed while it was compiled: nobody knows which version went in, so compile again
            names.update(asked, [os.path.basename(path)])
        text = json.dumps({"inputs": inputs, "names": sorted(names), "places": folders.with_names(names),
                           "said": self.said, "types": self.types})
        unfinished = self.record.with_suffix(f".{os.getpid()}.tmp")
        unfinished.write_text(text)
        unfinished.replace(self.record)
