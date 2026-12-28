"""Which layer a firmware file is in and what that layer may include.

The table of docs/next-step-sd-apps-and-memory.md ("Boundaries") as code. Files outside the new folders are "legacy":
of ours they may include all but the inside of an app or a service, and a hardware library is a finding.
Wider than the table in one place: infrastructure/ may include hw_radio_log.h too, as all of OLD_HARDWARE_LAYER.
"""
from collections import namedtuple
from pathlib import Path, PurePosixPath
import posixpath

# app: the folder below apps/, or None. service: the folder below services/, for a file that is no test.
Layer = namedtuple("Layer", "kind app service", defaults=(None,))
Include = namedtuple("Include", "kind path")     # path: relative to examples/factory, project files only

STANDARD = set("""
algorithm array atomic bitset cassert cctype cerrno chrono climits cmath condition_variable cstdarg cstddef
cstdint cstdio cstdlib cstring ctime deque functional initializer_list iterator limits list map memory mutex new
numeric optional queue random set string string_view thread tuple type_traits unordered_map unordered_set utility variant
vector assert.h ctype.h errno.h float.h inttypes.h limits.h math.h stdarg.h stdbool.h stddef.h stdint.h stdio.h
stdlib.h string.h strings.h time.h
""".split())
OPERATING_SYSTEM = {"dirent.h", "fcntl.h", "netdb.h", "pthread.h", "signal.h", "unistd.h", "zlib.h"}
OPERATING_SYSTEM_FOLDERS = ("sys/", "netinet/", "arpa/")

# The old hardware layer. New code reaches it from services and infrastructure only, until each
# app has taken its part of it into a service (step 3 of the plan).
OLD_HARDWARE_LAYER = {"hal_interface.h", "hw_config.h", "hw_radio_log.h"}
WEB_SERVER_HEADERS = {"web_tools.h", "web_server.h"}
LOG_MACROS = "LilyGoLog.h"
NEEDS_THE_WATCH = {"esp", "sim", "hal"}      # folders of a service that no host test builds
# Inner headers of services that the old code may include, because what they declare is in no public header yet
# ("Not built yet" in the plan).
NOT_PUBLIC_YET = {"services/bluetooth/bluetooth_resource.h", "services/board/board_lock.h", "services/nfc/nfc_resource.h",
                  "services/wifi/wifi_resource.h"}


def layer_of(name):
    parts = PurePosixPath(name).parts
    if parts[0] in ("core", "shell", "ui_kit", "services", "wiring") and len(parts) > 1:
        if "tests" in parts:
            return Layer("tests", None)
        return Layer(parts[0], None, parts[1] if parts[0] == "services" and len(parts) > 2 else None)
    if parts[0] == "apps" and parts[2:4] == ("tests", "lvgl") and len(parts) > 4:
        return Layer("app_tests/lvgl", parts[1])
    if parts[0] == "apps" and len(parts) > 2:
        kind = f"app_{parts[2]}" if len(parts) > 3 else "app_description"
        return Layer(kind if kind in ALLOWED else "unknown", parts[1])
    if parts[0] == "apps":
        return Layer("app_list", None)
    return Layer("tools" if parts[0] == "tools" else "legacy", None)


def including_layer(root, name):
    """The layer that says what `name` may include: without an application/ the screen uses the services itself."""
    layer = layer_of(name)
    if layer.kind == "app_ui" and not (Path(root) / "apps" / layer.app / "application").is_dir():
        return Layer("app_ui/no_application", layer.app)
    return layer


def project_path(root, name, header, quote):
    """The included file relative to examples/factory, or None when it is not one of ours. With <...> the compiler does
    not look beside the including file, but still in examples/factory."""
    beside = posixpath.normpath(posixpath.join(posixpath.dirname(name), header))
    for candidate in (beside, posixpath.normpath(header))[quote == "<":]:
        if not candidate.startswith("..") and (Path(root) / candidate).is_file():
            return candidate
    return None


def classify_include(root, name, header, quote):
    path = project_path(root, name, header, quote)
    if path in OLD_HARDWARE_LAYER:
        return Include("old_hardware", path)
    if path:
        return Include("project", path)
    if header in STANDARD:
        return Include("standard", None)
    if header in OPERATING_SYSTEM or header.startswith(OPERATING_SYSTEM_FOLDERS):
        return Include("system", None)
    if PurePosixPath(header).name in ("lvgl.h", "lvgl_private.h"):
        return Include("lvgl", None)
    if header == LOG_MACROS:
        return Include("log", None)
    return Include("hardware", None)


def is_service_interface(path):
    """services/<context>/<context>.h, the only header of a service others may include."""
    parts = PurePosixPath(path).parts
    return len(parts) == 3 and parts[0] == "services" and parts[2] == f"{parts[1]}.h"


def allowed_in_old_code(layer, include):
    if include.kind != "project":
        return include.kind in {"standard", "system", "lvgl", "old_hardware", "log"}
    folder, *inside = PurePosixPath(include.path).parts
    if folder == "apps":
        return inside == ["app_list.h"] or inside[1:2] == ["web"]
    return folder != "services" or is_service_interface(include.path) or include.path in NOT_PUBLIC_YET


def what_instead(include):
    """What to do about an include that is not allowed, as far as that is the same for everybody."""
    folder, *inside = PurePosixPath(include.path or ".").parts or ("",)
    if "tests" in inside:
        return ": what is in tests/ is for tests; what the watch needs too stands beside that folder"
    if folder == "services" and len(inside) > 1 and not is_service_interface(include.path):
        return f": others include only services/{inside[0]}/{inside[0]}.h, so what is missing is added there"
    if folder == "apps" and len(inside) > 1:
        return ": the inside of an app is its own; the old code may include its web/ headers and apps/app_list.h"
    if folder == "wiring":
        return ": only the start of the firmware knows wiring/; what a part needs is handed to it from there"
    return ""


def is_plain_service_header(path):
    """Any header of a service, also an inner one, but none that drives the hardware."""
    return path.startswith("services/") and not NEEDS_THE_WATCH.intersection(PurePosixPath(path).parts)


def rule(kinds, folders=(), own=(), service_interfaces=False, headers=()):
    """A layer may include these kinds, everything below `folders`, the `own` folders of its app, a service its own
    folder, the public headers of services, and the single `headers`."""
    def allowed(layer, include):
        if include.kind != "project":
            return include.kind in kinds
        own_folders = tuple(f"apps/{layer.app}/{folder}" for folder in own)
        if layer.service:
            own_folders += (f"services/{layer.service}/",)
        return (include.path.startswith(tuple(folders) + own_folders)
                or include.path in headers
                or service_interfaces and is_service_interface(include.path))
    return allowed


def allowed_in_wiring(layer, include):
    """It makes the parts and hands them what they need: of services also what is in no public header, and what the old root
    folder still has, such as the display, the messages and the pages."""
    if include.kind != "project":
        return include.kind in {"standard", "lvgl", "old_hardware", "log"}
    is_in_old_root = "/" not in include.path
    return (include.path.startswith(("core/", "ui_kit/", "shell/", "wiring/"))
            or is_plain_service_header(include.path) or is_in_old_root)


HARDWARE = {"standard", "system", "hardware", "old_hardware", "log"}
SCREEN = {"kinds": {"standard", "lvgl"}, "folders": ("core/app/", "core/time/", "ui_kit/"),
          "own": ("domain/", "application/", "ui/")}

ALLOWED = {
    "core": rule({"standard"}, folders=("core/",)),
    "tests": rule({"standard", "system"}, folders=("core/", "services/", "ui_kit/", "shell/", "tools/")),
    "services": rule(HARDWARE, folders=("core/",), service_interfaces=True),
    "ui_kit": rule({"standard", "lvgl"}, folders=("core/", "ui_kit/")),
    "shell": rule({"standard", "lvgl"}, folders=("core/", "ui_kit/", "shell/"), service_interfaces=True),
    "wiring": allowed_in_wiring,
    "app_list": rule({"standard"}, folders=("core/app/",)),
    "app_description": rule({"standard", "lvgl"}, folders=("core/",), own=("",), service_interfaces=True),
    "app_domain": rule({"standard"}, own=("domain/",)),
    "app_application": rule({"standard"}, folders=("core/",), own=("domain/", "application/"),
                            service_interfaces=True),
    "app_infrastructure": rule(HARDWARE, folders=("core/",), own=("domain/", "application/", "infrastructure/"),
                               service_interfaces=True),
    "app_ui": rule(**SCREEN),
    "app_ui/no_application": rule(**SCREEN, service_interfaces=True),
    "app_web": rule({"standard"}, folders=("core/",), own=("domain/", "application/", "web/"),
                    service_interfaces=True, headers=WEB_SERVER_HEADERS),
    # A test hands its app a service of its own, so it needs the public header.
    "app_tests": rule({"standard", "system"}, folders=("core/", "tools/"),
                      own=("domain/", "application/", "tests/"), service_interfaces=True),
    # tests/lvgl/: screens on real LVGL, which comes with ui_kit/ (tools/run_lvgl_host_test.sh).
    "app_tests/lvgl": rule({"standard", "system"}, folders=("core/", "tools/", "ui_kit/"),
                           own=("domain/", "application/", "ui/", "tests/"), service_interfaces=True),
    "unknown": lambda layer, include: False,       # an app folder the plan does not name
    "legacy": allowed_in_old_code,
    "tools": rule({"standard", "system", "lvgl", "old_hardware", "log"}, folders=("",)),
}
