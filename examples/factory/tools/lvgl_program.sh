# Builds tests together with LVGL and runs them. Sourced by run_lvgl_host_test.sh and run_app_tests.sh, which set
# ROOT (examples/factory) and BUILD (a folder of their own).

# LVGL's defaults, with what matters here as in src/lv_conf.h; memory from ui_kit/tests/lvgl/lvgl_memory.cpp, which
# counts what it refuses, so LVGL's own check for that is off.
SETTINGS=( -DLV_CONF_SKIP -DLV_DEF_REFR_PERIOD=16 -DLV_USE_STDLIB_MALLOC=LV_STDLIB_CUSTOM -DLV_USE_QRCODE=1
           -DLV_USE_ASSERT_NULL=1 -DLV_USE_ASSERT_MALLOC=0 "-DLV_ASSERT_HANDLER=__builtin_trap();" )
LVGL_FLAGS=( -O1 -g -w -fno-omit-frame-pointer -fsanitize=address "${SETTINGS[@]}" )

SOURCES=()

add_app() {         # <apps/id>: everything of the app that needs no hardware, to SOURCES
    local part source
    for part in domain application ui tests/lvgl; do
        for source in "$1/$part"/*.cpp; do
            if [ -f "$source" ]; then SOURCES+=( "$source" ); fi
        done
    done
}

build_lvgl() {      # <LVGL folder>
    local sources=() source
    while IFS= read -r source; do sources+=( "$source" ); done < <(find "$1/src" -name '*.c' | sort)
    "$ROOT/tools/build_host_program.py" --out "$BUILD/lvgl.a" -- "${LVGL_FLAGS[@]}" -- "${sources[@]}"
}

run_on_lvgl() {     # <LVGL folder>, with SOURCES
    local lvgl version
    lvgl="$(cd "$1" && pwd)"
    version="$(sed -n 's/.*"version": *"\([0-9.]*\)".*/\1/p' "$lvgl/library.json" | head -1)"
    build_lvgl "$lvgl"
    "$ROOT/tools/build_host_program.py" --out "$BUILD/lvgl_test" -- \
        -std=c++17 -O1 -g -Wall -Wextra -Werror -Wno-deprecated-declarations \
        -fno-omit-frame-pointer \
        -fsanitize=address,undefined -fno-sanitize-recover=undefined \
        -DLIFECYCLE_HOST_TEST -DLVGL_HOST_TEST "${SETTINGS[@]}" -I"$ROOT" -isystem "$lvgl" -- \
        "$ROOT/tools/lifecycle_host_test.cpp" "${SOURCES[@]}" -- "$BUILD/lvgl.a"
    echo "LVGL $version:"
    "$BUILD/lvgl_test"
}
