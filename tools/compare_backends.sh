#!/usr/bin/env bash
# Build the game with SDL3 and with SDL 2, test both, and compare what they
# measure and draw: the size of every text (tools/text_sizes.c) and a set
# of screenshots in every language.
#
# Differences are listed, not failed on: both builds must use the same
# FreeType and fonts for an exact match.  A failed build or test stops it.
#
# Requirements: the development files of both SDL versions (docs/development.md)
# and Python 3 with Pillow.  PKG_CONFIG_PATH and CMAKE_PREFIX_PATH point to
# libraries in a private prefix.
#
# Usage:
#   tools/compare_backends.sh [DIR]     # default build-compare

set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
out=${1:-$root/build-compare}
mkdir -p "$out"
out=$(cd "$out" && pwd)

export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy TSW_NO_AUDIO=1
export SDL_RENDER_DRIVER=software TZ=UTC

scenes=(
    "intro:"
    "game:--no-intro"
    "menu:--no-intro --menu"
    "load:--no-intro --menu-view load"
    "inventory:--no-intro --inventory"
    "options:--no-intro --keys Escape,Right,Return"
    "controls:--no-intro --keys Escape,Right,Right,Return"
    "about:--no-intro --keys Escape,Right,Right,Down,Return"
    "languages:--no-intro --keys Escape,Right,Up,Return"
    "walk:--no-intro --event-ms 2000 --keys Up,Up,Up,Up"
)

for b in SDL3 SDL2; do
    echo "== $b"
    cmake -S "$root" -B "$out/$b" -G Ninja -DCMAKE_BUILD_TYPE=Debug \
        -DTSW_BACKEND=$b >"$out/$b.log"
    cmake --build "$out/$b" --target all text_sizes >>"$out/$b.log"
    ctest --test-dir "$out/$b" --output-on-failure >>"$out/$b.log" ||
        { tail -40 "$out/$b.log"; exit 1; }
    (cd "$root" && "$out/$b/text_sizes" data data/text/*/*.tsv) \
        >"$out/$b.sizes"
    rm -rf "$out/$b-shots" "$out/$b-home"
    mkdir -p "$out/$b-shots" "$out/$b-home/tsw"
    for dir in "$root"/data/text/*/; do
        lang=$(basename "$dir")
        echo "language = $lang" >"$out/$b-home/tsw/options.ini"
        for scene in "${scenes[@]}"; do
            # shellcheck disable=SC2086  # the options are words
            XDG_DATA_HOME="$out/$b-home" "$out/$b/tsw-re" \
                --data-dir "$root/data" ${scene#*:} \
                --screenshot "$out/$b-shots/$lang-${scene%%:*}.png" \
                >>"$out/$b.log"
        done
    done
done

echo "== text sizes"
n=$(wc -l <"$out/SDL3.sizes")
differ=$(diff "$out/SDL3.sizes" "$out/SDL2.sizes" | grep -c '^<' || true)
echo "$differ of $n differ"
diff "$out/SDL3.sizes" "$out/SDL2.sizes" | head -20 || true

echo "== screenshots"
python3 - "$out" <<'PY'
import pathlib, sys
from PIL import Image, ImageChops
out = pathlib.Path(sys.argv[1])
same = close = 0
for a in sorted((out / "SDL3-shots").glob("*.png")):
    # The playfield: the console under it shows the time.
    box = (0, 0, 640, 400)
    x = Image.open(a).convert("RGB").crop(box)
    y = Image.open(out / "SDL2-shots" / a.name).convert("RGB").crop(box)
    d = ImageChops.difference(x, y)
    if not d.getbbox():
        same += 1
        continue
    # Blending rounds differently by a step or two; more is a real change.
    big = d.point(lambda v: 255 if v > 4 else 0).convert("L")
    if not big.getbbox():
        close += 1
        continue
    print(f"{a.name}: {640 * 400 - big.histogram()[0]} pixels differ in "
          f"{big.getbbox()}")
print(f"{same} identical, {close} within rounding")
PY
