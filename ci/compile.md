# compile.sh

Das Skript kompiliert die Sketches in diesem Repository und meldet, welche davon fehlschlagen. Es läuft lokal
und in GitHub Actions ([compile.yml](../.github/workflows/compile.yml)). Ein Board muss nicht angeschlossen
sein, das Skript lädt nichts hoch.

## Aufruf

| Befehl | Was kompiliert wird |
|---|---|
| `ci/compile.sh` | alle Sketches |
| `ci/compile.sh clock/time version18/empty` | nur die genannten Ordner, angegeben ab dem Hauptordner des Repositorys |
| `ci/compile.sh --changed master` | nur Sketches, die sich gegenüber `master` geändert haben |

Für jeden Sketch gibt das Skript eine Zeile mit `OK` oder `FEHLER` aus. Bei einem Fehler folgt die Meldung des
Compilers. Der Exit-Code ist 0, wenn alle Sketches kompilieren, sonst 1.

## Voraussetzungen

Das Skript braucht Linux auf x86_64 mit `git` (ab 2.30), `curl` und `unzip`. Die Arduino IDE muss nicht
installiert sein. Ist sie es, bleiben ihre Boards und Bibliotheken unverändert.

## Ablauf

Beim ersten Aufruf lädt das Skript `arduino-cli`, die Board-Pakete und die Bibliotheken herunter. Alle
Versionen stehen fest im Skript. Bei `arduino-cli` und VirtualWire prüft es zusätzlich die SHA256-Summe. Spätere
Aufrufe verwenden die vorhandene Installation. Nach jeder Änderung an `compile.sh` richtet das Skript sie neu
ein.

Danach kompiliert es die Sketches parallel, einen pro CPU-Kern. Sketches unter `clock` kompiliert es für den
Seeeduino Lotus, Sketches unter `yun` für den Arduino Yún und alle anderen für den Arduino Uno.

Alle Dateien liegen in `~/.cache/arduino-sketches-ci`. Die Umgebungsvariable `CI_DIR` legt einen anderen Ordner
fest. Der Ordner darf jederzeit gelöscht werden, der nächste Aufruf legt ihn neu an. Das vollständige Protokoll
eines Sketches steht darin unter `build/<Sketch>/log`, zum Beispiel `build/clock_time/log`.

## Nur geänderte Sketches

`--changed` erwartet einen Branch, Tag oder Commit und vergleicht ab dem gemeinsamen Vorgänger. Änderungen ohne
Commit und neue Dateien zählen mit.

* Jede geänderte Datei gehört zum nächsten Ordner darüber, in dem eine `.ino`-Datei liegt.
* Änderungen an `.md`-Dateien lösen keinen Build aus.
* Ändert sich `ci/compile.sh` oder `.github/workflows/compile.yml`, kompiliert das Skript alle Sketches.

## In GitHub Actions

Der Workflow startet bei Pull Requests und vergleicht dort mit dem Zielbranch. Unter *Actions > Sketches
kompilieren > Run workflow* lässt er sich von Hand starten. Das Eingabefeld nimmt Ordner auf, getrennt durch
Leerzeichen. Bleibt es leer, kompiliert der Workflow alle Sketches.

Die heruntergeladenen Werkzeuge speichert der Workflow im Cache, wenn der Lauf erfolgreich war. Pull Requests
können den Cache von `master` mitbenutzen. Dafür muss der Workflow nach einer Änderung an `compile.sh` einmal
von Hand auf `master` laufen.

## Anpassen

| Änderung | Stelle in `compile.sh` |
|---|---|
| Neuer Sketch | keine, das Skript findet ihn selbst |
| Neue Bibliothek | Name und Version in `LIBRARIES` eintragen, zum Beispiel `"TimerOne@1.1.1"` |
| Anderes Board für einen Ordner | neue Zeile im `case` der Funktion `compile` |
| Neues Board-Paket | `CORES`, bei anderen Herstellern auch `ARDUINO_BOARD_MANAGER_ADDITIONAL_URLS` (mehrere URLs mit Komma trennen) |
| Neue Version von `arduino-cli` | `CLI_VERSION` und `CLI_SHA256` |

Die Abhängigkeiten einer Bibliothek installiert das Skript nicht mit. Meldet der Compiler
`No such file or directory` für eine `.h`-Datei, fehlt die passende Bibliothek in `LIBRARIES`. Die SHA256-Summe
von `arduino-cli` steht in der Datei `checksums.txt` beim jeweiligen
[Release](https://github.com/arduino/arduino-cli/releases).
