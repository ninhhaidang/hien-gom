#!/bin/sh
# Batocera Ports. Keep the launcher relocatable on internal and external cards.
set -eu
base=$(dirname "$(readlink -f "$0")")
cd "$base/hiengom"
export HIENGOM_SAVE_DIR="${HIENGOM_SAVE_DIR:-/userdata/saves/hien-gom}"
if ! mkdir -p "$HIENGOM_SAVE_DIR" || ! test -w "$HIENGOM_SAVE_DIR"; then
    HIENGOM_SAVE_DIR="$PWD/saves"
    mkdir -p "$HIENGOM_SAVE_DIR"
fi
exec >"$HIENGOM_SAVE_DIR/launch.log" 2>&1
echo "Hien Gom | $(uname -m) | $(date)"
if [ -r /usr/share/batocera/batocera.version ]; then cat /usr/share/batocera/batocera.version; fi
# Local calibration takes precedence over the system's mapping for this port only.
if [ -f remap.txt ]; then
    unset SDL_GAMECONTROLLERCONFIG
    export HIENGOM_REMAP=1
elif [ -s "$HIENGOM_SAVE_DIR/controller.txt" ]; then
    SDL_GAMECONTROLLERCONFIG=$(cat "$HIENGOM_SAVE_DIR/controller.txt")
    export SDL_GAMECONTROLLERCONFIG
elif [ -z "${SDL_GAMECONTROLLERCONFIG:-}" ]; then
    for db in "${HOME:-/userdata/system}/.config/gamecontrollerdb.txt" /userdata/system/.config/gamecontrollerdb.txt; do
        if [ -r "$db" ]; then
            SDL_GAMECONTROLLERCONFIG=$(grep -iE 'Deeplay|ANBERNIC|RG35XX' "$db" || true)
            export SDL_GAMECONTROLLERCONFIG
            break
        fi
    done
fi
if [ -f software.txt ]; then export HIENGOM_SOFTWARE=1; fi

# A 64-bit kernel may run a wholly 32-bit userspace. Probe the loader and the
# actual SDL runtime instead of inferring the ABI solely from uname.
for abi in arm64 armhf; do
    case "$abi" in
        arm64) loader=ld-linux-aarch64.so.1 ;;
        armhf) loader=ld-linux-armhf.so.3 ;;
    esac
    bin="$PWD/hiengom-$abi"
    if [ ! -x "$bin" ]; then chmod +x "$bin" || true; fi
    if [ ! -x "$bin" ]; then echo "Cannot execute $bin"; continue; fi
    for dir in /lib /lib64 /lib32 /usr/lib /usr/lib32; do
        if [ ! -x "$dir/$loader" ]; then continue; fi
        echo "Checking $abi via $dir/$loader"
        if LD_BIND_NOW=1 "$dir/$loader" "$bin" --probe; then
            echo "Launching $abi"
            # The explicit loader makes SDL_GetBasePath point at the loader.
            export HIENGOM_ASSETS="$PWD/assets"
            if [ "${HIENGOM_SELFTEST:-0}" = 1 ]; then
                cd "$HIENGOM_SAVE_DIR"
                exec "$dir/$loader" "$bin" --handheld --test
            fi
            exec "$dir/$loader" "$bin" --handheld
        fi
    done
done
echo "No compatible ARM glibc loader and SDL2 runtime found."
exit 1
