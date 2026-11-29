#!/bin/bash
# Build Renegade on macOS and install the VST3 (Cubase) and AU (Logic) into your plug-in folders.
#   ./build.sh              pull main, build, test, install
#   ./build.sh --no-pull    build the code as it is on disk
#   ./build.sh --no-tests   skip the tests
#   ./build.sh --universal  Apple Silicon + Intel (slower; for releases). Default: this Mac's chip only.
set -euo pipefail

pull=1; tests=1; universal=0
for arg in "$@"; do
    case "$arg" in
        --no-pull)   pull=0 ;;
        --no-tests)  tests=0 ;;
        --universal) universal=1 ;;
        *) echo "Unknown option: $arg"; exit 1 ;;
    esac
done

repo="$(cd "$(dirname "$0")" && pwd)"
built="$repo/build/Renegade_artefacts/Release"
vst3Dir="$HOME/Library/Audio/Plug-Ins/VST3"
auDir="$HOME/Library/Audio/Plug-Ins/Components"

step() { printf '\n\033[36m== %s\033[0m\n' "$1"; }
fail() { printf '\n\033[31mFAILED: %s\033[0m\n' "$1"; exit 1; }

# Homebrew tools may not be on PATH in every shell.
export PATH="/opt/homebrew/bin:/usr/local/bin:$PATH"
for tool in git cmake; do
    command -v "$tool" >/dev/null || fail "$tool not found. Run: brew install cmake ninja"
done

cd "$repo"

if [ $pull = 1 ]; then
    step 'Get latest main'
    git pull --ff-only || fail 'git pull (local changes or not on main?)'
fi

step 'Build'
archs="$(uname -m)"
[ $universal = 1 ] && archs="arm64;x86_64"
generator=()
if [ ! -f build/CMakeCache.txt ] && command -v ninja >/dev/null; then generator=(-G Ninja); fi
cmake -B build ${generator[@]+"${generator[@]}"} -DCMAKE_BUILD_TYPE=Release "-DCMAKE_OSX_ARCHITECTURES=$archs" || fail 'configure'
cmake --build build --config Release --parallel || fail 'build'

if [ $tests = 1 ]; then
    step 'Unit tests'
    ctest --test-dir build -C Release --output-on-failure || fail 'unit tests'
fi

step 'Install'
if pgrep -f '/(Cubase|Logic Pro)[^/]*\.app/' >/dev/null; then
    echo 'Note: a DAW is running. Restart it to load the new build.'
fi
mkdir -p "$vst3Dir" "$auDir"
install_bundle() { # source, destination folder
    local name; name="$(basename "$1")"
    rm -rf "$2/$name"
    ditto "$1" "$2/$name"
    codesign --force --deep --sign - "$2/$name" >/dev/null 2>&1 || fail "sign $name"
    echo "Installed $2/$name"
}
install_bundle "$built/VST3/Renegade.vst3" "$vst3Dir"
install_bundle "$built/AU/Renegade.component" "$auDir"
mkdir -p "$HOME/Library/Contenu/Renegade" && cp "$repo/docs/Renegade-Manual.pdf" "$HOME/Library/Contenu/Renegade/"   # the menu's "Owner's manual" opens it

# Make Logic see the new AU without a restart of the Mac.
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true

printf '\n\033[32mInstalled Renegade (%s)\033[0m\n' "$(git rev-parse --short HEAD)"
