# light-alarm-mailbox: So funktioniert der Code

Der Sketch erweitert `light-alarm-web` um einen Speicher für Nachrichten. Hotspot, Webseite und Bridge erklärt
[light-alarm-web-Erklaerung.md](../light-alarm-web/light-alarm-web-Erklaerung.md), den Alarm selbst
[light-alarm-Erklaerung.md](../light-alarm/light-alarm-Erklaerung.md). Die Bedienung beschreibt
[light-alarm-mailbox.md](light-alarm-mailbox.md).

## Der Ringpuffer

```cpp
char messages[MESSAGE_COUNT][MESSAGE_LENGTH + 1];
uint8_t oldestMessage = 0;
uint8_t messageCount = 0;
```

`messages` hat 10 Plätze für je 50 Zeichen. Das eine Byte mehr ist für die `'\0'`, die das Ende des Texts
markiert. `oldestMessage` ist der Platz der ältesten Nachricht, `messageCount` die Anzahl der belegten Plätze.

Beim Abholen rückt der Sketch nicht alle Nachrichten nach vorn, sondern nur `oldestMessage` um einen Platz weiter:

```cpp
oldestMessage = (oldestMessage + 1) % MESSAGE_COUNT;
messageCount--;
```

`%` ist der Rest einer Division. Nach Platz 9 kommt dadurch wieder Platz 0, denn 10 % 10 ist 0. Die Plätze bilden
einen Ring. Eine neue Nachricht kommt auf den ersten freien Platz hinter den belegten:

```cpp
char *message = messages[(oldestMessage + messageCount) % MESSAGE_COUNT];
```

## Nachricht speichern

In einer Adresse haben Zeichen wie `/`, `?` und `#` eine eigene Bedeutung. Die Webseite schickt deshalb jedes
Zeichen als Zahl mit zwei Hexadezimalstellen. Aus `Hallo` wird `48616c6c6f`. `saveMessage()` rechnet zurück:

```cpp
uint8_t c = hexValue(hex[2 * i]) * 16 + hexValue(hex[2 * i + 1]);
```

Bei `48` ergibt das 4 × 16 + 8 = 72, die Nummer von `H`. Vorher prüft die Funktion, ob der Text nur aus
Hexadezimalstellen besteht, nicht zu lang ist und noch ein Platz frei ist. Steuerzeichen wie ein Zeilenumbruch
werden zu Leerzeichen.

## Ein Byte pro Zeichen

Browser verwenden UTF-8. Dort belegt ein `ü` zwei Bytes und ein Emoji vier. Der Sketch speichert die Zeichen
in Latin-1, das für jedes Zeichen genau ein Byte braucht. So passen immer 50 Zeichen auf einen Platz. Dafür kennt
Latin-1 nur 256 Zeichen, und die Webseite ersetzt alle anderen durch `?`.

`toUtf8()` wandelt den Text vor der Ausgabe zurück. Zeichen unter 128 bleiben gleich, alle anderen verteilt die
Funktion auf zwei Bytes.

## Nachricht abholen

`fetchMessage()` schickt die älteste Nachricht an den Browser und gibt ihren Platz frei. Die Webseite trägt sie mit
`textContent` ein. Enthält eine Nachricht HTML, zeigt der Browser es deshalb als Text an und führt es nicht aus.

## Begriffe

| Begriff | Bedeutung |
|---|---|
| Ringpuffer | Speicher mit fester Größe, bei dem nach dem letzten Platz wieder der erste kommt |
| Hexadezimal | Zahlensystem mit 16 Ziffern von 0 bis F |
| Latin-1 | Zeichensatz mit 256 Zeichen, enthält die deutschen Umlaute |
| UTF-8 | Zeichensatz für alle Schriften, ein Zeichen belegt ein bis vier Bytes |
