#!/bin/bash
# Installiert die Arduino IDE als AppImage samt Icon und Startmenü-Eintrag und löscht ältere Versionen.
# Für ein Update nur ARDUINO_IDE_VERSION und ARDUINO_IDE_SHA256 anpassen und das Skript erneut starten.
set -euo pipefail

# https://github.com/arduino/arduino-ide/releases (dort steht auch die SHA256-Summe)
ARDUINO_IDE_VERSION="2.3.11"
ARDUINO_IDE_SHA256="f243f8f894ebec50cbdf0e4decc4f31dd16f22254250de6243eab80ed83d3a90"

APP_DIR="$HOME/Applications"
ICON_FILE="$HOME/.local/share/icons/arduino-ide.png"
DESKTOP_FILE="$HOME/.local/share/applications/arduino-ide.desktop"
FILE_NAME="arduino-ide_${ARDUINO_IDE_VERSION}_Linux_64bit.AppImage"
APPIMAGE="$APP_DIR/$FILE_NAME"

mkdir -p "$APP_DIR" "$(dirname "$ICON_FILE")" "$(dirname "$DESKTOP_FILE")"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf -- "$TMP_DIR" "$APPIMAGE.part"' EXIT

# --- AppImage ---
if [ -s "$APPIMAGE" ]; then
  echo "  Arduino IDE $ARDUINO_IDE_VERSION ist bereits vorhanden -> übersprungen"
else
  echo "  Arduino IDE $ARDUINO_IDE_VERSION wird heruntergeladen"
  if ! wget -q --show-progress "https://downloads.arduino.cc/arduino-ide/$FILE_NAME" -O "$APPIMAGE.part"; then
    echo "  Download fehlgeschlagen, vorhandene Versionen bleiben erhalten" >&2
    exit 1
  fi
  if ! echo "$ARDUINO_IDE_SHA256  $APPIMAGE.part" | sha256sum --check --status; then
    echo "  SHA256-Summe stimmt nicht, vorhandene Versionen bleiben erhalten" >&2
    exit 1
  fi
  chmod +x "$APPIMAGE.part"
  mv -- "$APPIMAGE.part" "$APPIMAGE"
fi

# --- Icon (steckt im AppImage) ---
if [ -s "$ICON_FILE" ]; then
  echo "  Icon ist bereits vorhanden -> übersprungen"
else
  ICON_IN_APP="usr/share/icons/hicolor/512x512/apps/arduino-ide.png"
  if (cd "$TMP_DIR" && "$APPIMAGE" --appimage-extract "$ICON_IN_APP" >/dev/null) \
    && [ -s "$TMP_DIR/squashfs-root/$ICON_IN_APP" ]; then
    cp -- "$TMP_DIR/squashfs-root/$ICON_IN_APP" "$ICON_FILE"
    echo "  Icon erstellt unter: $ICON_FILE"
  else
    echo "  Icon konnte nicht aus dem AppImage gelesen werden" >&2
  fi
fi

# --- Desktop-Eintrag ---
if [ -f "$DESKTOP_FILE" ] && grep -qF "Exec=\"$APPIMAGE\" --no-sandbox" "$DESKTOP_FILE"; then
  echo "  Desktop-Eintrag ist bereits aktuell -> übersprungen"
else
  cat > "$DESKTOP_FILE" <<EOF
[Desktop Entry]
Name=Arduino IDE
Exec="$APPIMAGE" --no-sandbox %U
Icon=$ICON_FILE
Type=Application
Categories=Development;
Terminal=false
StartupWMClass=Arduino IDE
EOF
  chmod +x "$DESKTOP_FILE"
  gio set "$DESKTOP_FILE" metadata::trusted true 2>/dev/null || true
  echo "  Desktop-Datei erstellt unter: $DESKTOP_FILE"
fi
if command -v update-desktop-database &>/dev/null; then
  update-desktop-database "$(dirname "$DESKTOP_FILE")" || true
fi

# --- Alte Versionen löschen (erst jetzt, wenn die neue Version vollständig eingerichtet ist) ---
for old in "$APP_DIR"/arduino-ide_*_Linux_64bit.AppImage; do
  [ -e "$old" ] || continue
  [ "$old" = "$APPIMAGE" ] && continue
  echo "  Alte Version wird gelöscht: $old"
  rm -f -- "$old"
done

# --- Hinweise zum System ---
if ! grep -qF 'libfuse.so.2' <<<"$(ldconfig -p 2>/dev/null)"; then
  echo "  Hinweis: FUSE 2 fehlt, das AppImage startet sonst nicht: sudo apt install libfuse2t64 (älter: libfuse2)"
fi
if getent group dialout >/dev/null && ! grep -qw dialout <<<"$(id -nG "$(id -un)")"; then
  echo "  Hinweis: Für den Upload per USB fehlt die Gruppe dialout: sudo usermod -aG dialout $(id -un) (danach neu anmelden)"
fi
