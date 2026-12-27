#!/bin/bash
# Kompiliert alle Sketches mit festen Versionen von arduino-cli, Board-Paketen und Bibliotheken.
# Läuft lokal und in GitHub Actions. Alles landet in CI_DIR, die Installation der Arduino IDE bleibt unberührt.
# Aufruf: ci/compile.sh                  alle Sketches
#         ci/compile.sh clock/time       nur die genannten Ordner
#         ci/compile.sh --changed master nur Sketches, die sich gegenüber master geändert haben
set -euo pipefail
cd "$(dirname "$0")/.."

CLI_VERSION="1.6.1"
CLI_SHA256="dfc19ec8da960ac5ab8b527a8964ce1ba9252b29bf025971c496efc3294f24c4"
VIRTUALWIRE_SHA256="dd4a9795ee98d0ae2f8f551006adf282980c4b2213c8b795f94917c87351ceb7"

CORES=("arduino:avr@1.8.8" "Seeeduino:avr@1.3.0")

# Installiert wird ohne Abhängigkeiten, deshalb steht auch Adafruit BusIO hier.
LIBRARIES=(
  "Adafruit BMP085 Library@1.2.4"
  "Adafruit BusIO@1.17.4"
  "Adafruit GFX Library@2.0.1"
  "Adafruit LED Backpack Library@1.5.1"
  "Adafruit NeoPixel@1.16.0"
  "Adafruit Unified Sensor@1.2.0"
  "Bridge@1.7.0"
  "CmdMessenger@5.0.0"
  "Grove - LCD RGB Backlight@1.0.2"
  "Grove - RTC DS1307@1.0.0"
  "Grove 4-Digit Display@2.0.0"
  "Grove Temperature And Humidity Sensor@2.0.2"
  "HT1632@1.1.2"
  "I2C_EEPROM@1.9.4"
  "LiquidCrystal I2C@1.1.2"
  "TimerOne@1.1.1"
)

export CI_DIR="${CI_DIR:-$HOME/.cache/arduino-sketches-ci}"
export ARDUINO_DIRECTORIES_DATA="$CI_DIR/data"
export ARDUINO_DIRECTORIES_DOWNLOADS="$CI_DIR/downloads"
export ARDUINO_DIRECTORIES_USER="$CI_DIR/user"
export ARDUINO_BOARD_MANAGER_ADDITIONAL_URLS="https://raw.githubusercontent.com/Seeed-Studio/Seeed_Platform/master/package_legacy_seeeduino_boards_index.json"
export CLI="$CI_DIR/arduino-cli"

setup() {
  # Der Stempel enthält die Prüfsumme dieses Skripts. Nach jeder Änderung wird neu installiert.
  local stamp
  stamp="$(sha256sum ci/compile.sh | cut -d' ' -f1)"
  if [ "$(cat "$CI_DIR/stamp" 2>/dev/null)" = "$stamp" ]; then
    return
  fi

  echo "Toolchain wird in $CI_DIR eingerichtet"
  mkdir -p "$CI_DIR"
  rm -rf -- "$CI_DIR/user" "$CI_DIR/stamp"
  mkdir -p "$CI_DIR/user/libraries"

  curl -fsSL --retry 3 -o "$CI_DIR/cli.tar.gz" \
    "https://github.com/arduino/arduino-cli/releases/download/v$CLI_VERSION/arduino-cli_${CLI_VERSION}_Linux_64bit.tar.gz"
  echo "$CLI_SHA256  $CI_DIR/cli.tar.gz" | sha256sum --check --quiet
  tar -xzf "$CI_DIR/cli.tar.gz" -C "$CI_DIR" arduino-cli

  "$CLI" core update-index >/dev/null
  "$CLI" lib update-index >/dev/null
  "$CLI" core install "${CORES[@]}" >/dev/null
  "$CLI" lib install --no-deps "${LIBRARIES[@]}" >/dev/null

  # VirtualWire fehlt im Bibliotheksverwalter.
  curl -fsSL --retry 3 -o "$CI_DIR/VirtualWire.zip" \
    "https://www.airspayce.com/mikem/arduino/VirtualWire/VirtualWire-1.27.zip"
  echo "$VIRTUALWIRE_SHA256  $CI_DIR/VirtualWire.zip" | sha256sum --check --quiet
  unzip -q "$CI_DIR/VirtualWire.zip" -d "$CI_DIR/user/libraries"

  echo "$stamp" > "$CI_DIR/stamp"
}

compile() {
  local sketch="${1#./}" fqbn="arduino:avr:uno" dir
  sketch="${sketch%/}"
  case "$sketch" in
    clock/*) fqbn="Seeeduino:avr:Lotus" ;;
    yun/*) fqbn="arduino:avr:yun" ;;
  esac
  # Eigener Build- und Cache-Ordner je Sketch, damit parallele Läufe sich nicht stören.
  dir="$CI_DIR/build/${sketch//\//_}"
  mkdir -p "$dir"
  if ARDUINO_BUILD_CACHE_PATH="$dir/cache" "$CLI" compile --fqbn "$fqbn" --build-path "$dir/out" \
    "$sketch" >"$dir/log" 2>&1; then
    echo "OK     $sketch ($fqbn)"
  else
    # In einem Stück ausgeben, damit sich parallele Meldungen nicht mischen.
    printf '%s\n' "FEHLER $sketch ($fqbn)
$(cat "$dir/log")"
    return 1
  fi
}
export -f compile

all_sketches() {
  find . -name '*.ino' -not -path './libraries/*' -printf '%h\n' | sort -u
}

# Gibt die Ordner der geänderten Sketches aus, auch für noch nicht committete Dateien.
# Ändert sich die CI selbst, sind es alle Sketches. Reine Doku-Änderungen (.md) zählen nicht.
changed_sketches() {
  local files file dir
  files="$(git -c core.quotePath=false diff --name-only --no-renames --merge-base "$1" --)" || return 1
  files+=$'\n'"$(git -c core.quotePath=false ls-files --others --exclude-standard)"
  if grep -qE '^(ci/compile\.sh|\.github/workflows/compile\.yml)$' <<<"$files"; then
    all_sketches
    return
  fi
  while IFS= read -r file; do
    case "$file" in
      "" | *.md) continue ;;
    esac
    # Vom Ordner der Datei aufwärts bis zum Ordner mit der .ino-Datei.
    dir="$(dirname "$file")"
    while [ "$dir" != "." ]; do
      if compgen -G "$dir/*.ino" >/dev/null; then
        echo "$dir"
        break
      fi
      dir="$(dirname "$dir")"
    done
  done <<<"$files" | sort -u
}

if [ "${1:-}" = "--changed" ]; then
  selection="$(changed_sketches "${2:?Vergleichsstand fehlt, z. B. master}")"
elif [ $# -gt 0 ]; then
  selection="$(printf '%s\n' "$@")"
else
  selection="$(all_sketches)"
fi

if [ -z "$selection" ]; then
  echo "Kein Sketch geändert, nichts zu kompilieren."
  exit 0
fi

setup

# shellcheck disable=SC2016 # $1 wertet erst die innere Bash aus.
printf '%s\n' "$selection" | tr '\n' '\0' | xargs -0 -P "$(nproc)" -I{} bash -c 'compile "$1"' _ {} || {
  echo "Mindestens ein Sketch kompiliert nicht." >&2
  exit 1
}
