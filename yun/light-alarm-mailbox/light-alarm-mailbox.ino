#include <Bridge.h>
#include <BridgeClient.h>
#include <BridgeServer.h>
#include <Process.h>

// Name und Passwort des Hotspots, beides ohne einfaches Anführungszeichen (').
// Das Passwort vor dem Hochladen ändern, WPA2 verlangt 8 bis 63 Zeichen.
const char HOTSPOT_SSID[] = "Lichtalarm";
const char HOTSPOT_PASSWORD[] = "Lichtalarm";
const char HOTSPOT_IP[] = "192.168.240.1";
// URL: http://192.168.240.1/arduino/alarm

static_assert(sizeof(HOTSPOT_SSID) - 1 >= 1 && sizeof(HOTSPOT_SSID) - 1 <= 32, "SSID: 1 bis 32 Zeichen");
static_assert(sizeof(HOTSPOT_PASSWORD) - 1 >= 8 && sizeof(HOTSPOT_PASSWORD) - 1 <= 63, "Passwort: 8 bis 63 Zeichen");

const uint8_t ARM_PIN = 2;    // Taster gegen GND, schaltet scharf
const uint8_t DISARM_PIN = 3; // Taster gegen GND, schaltet aus
const uint8_t GREEN_PIN = 5;
const uint8_t RED_PIN = 6;
const uint8_t LIGHT_PIN = A0;

// Ab diesem Lichtwert (0 bis 1023) gilt es als hell, also ab drei Stellen
const int THRESHOLD = 100;

// Unter diesem Lichtwert endet ein ausgelöster Alarm, die Überwachung bleibt scharf
const int DARK_THRESHOLD = 30;

// Zeit nach dem Einschalten, um das Licht auszumachen
const unsigned long ARM_DELAY_MS = 3000;

// Lampen am Stromnetz flackern mit 100 Hz. 20 ms sind zwei volle Perioden.
const unsigned long MEASURE_MS = 20;

const unsigned long BLINK_MS = 250;
const unsigned long PRINT_MS = 1000;

// Speicher für Nachrichten. Ein Zeichen belegt ein Byte, der Yún hat nur 2560 Bytes RAM.
const uint8_t MESSAGE_COUNT = 10;
const uint8_t MESSAGE_LENGTH = 50; // auch maxlength in der Webseite anpassen

enum State : uint8_t { DISARMED, ARMING, ARMED, ALARM };

State state = DISARMED;
unsigned long stateSince = 0;
unsigned long lastPrint = 0;

// Ringpuffer: oldestMessage ist der Platz der ältesten Nachricht
char messages[MESSAGE_COUNT][MESSAGE_LENGTH + 1];
uint8_t oldestMessage = 0;
uint8_t messageCount = 0;

// Der Webserver des Yún reicht Aufrufe unter /arduino/ an Port 5555 weiter
BridgeServer server;

const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Lichtalarm</title>
<style>
body{font-family:sans-serif;text-align:center;margin:2em auto;max-width:24em;padding:0 1em}
#s{padding:1.5em .5em;border-radius:.5em;color:#fff;background:#555;font-size:1.4em}
#s.an{background:#17752f}#s.startet{background:#8a5a00}#s.alarm{background:#c00000}
button{font-size:1.2em;padding:.8em;width:47%}
form{margin-top:2em}
input{font-size:1.2em;padding:.6em;width:100%;box-sizing:border-box;margin:.4em 0}
</style></head><body>
<h1>Lichtalarm</h1>
<p id="s" role="status">Verbinde ...</p>
<p>Lichtwert: <b id="l">-</b></p>
<button onclick="q('an')">Einschalten</button>
<button onclick="q('aus')">Ausschalten</button>
<form onsubmit="save(event)">
<label for="m">Nachricht</label>
<input id="m" maxlength="50" autocomplete="off" required>
<button>Speichern</button>
<button type="button" onclick="fetchOldest()">Abholen</button>
<p id="r" role="status"></p>
<p>Gespeichert: <b id="n">-</b></p>
</form>
<script>
var T={aus:'Alarm ist aus',startet:'Alarm wird eingeschaltet',an:'Alarm ist an',alarm:'ALARM durch Licht'};
function show(c,t,l){var s=document.getElementById('s');
if(s.textContent!=t)s.textContent=t;s.className=c;document.getElementById('l').textContent=l}
function q(p,done){var r=new XMLHttpRequest();r.open('GET','/arduino/alarm/'+p);r.timeout=10000;
r.onloadend=function(){try{var d=JSON.parse(r.responseText);show(d.state,T[d.state],d.light);
document.getElementById('n').textContent=d.messages}
catch(e){show('','Keine Verbindung','-')}if(done)done()};r.send()}
function poll(){q('status',function(){setTimeout(poll,1000)})}
function out(t){document.getElementById('r').textContent=t}
function call(p,done){var r=new XMLHttpRequest();r.open('GET','/arduino/alarm/'+p);r.timeout=10000;
out('Bitte warten ...');r.onloadend=function(){done(r)};r.send()}
function hex(t){t=t.normalize('NFC').replace(/[\u2018\u2019\u201a]/g,"'").replace(/[\u201c-\u201e]/g,'"').replace(/[\u2013\u2014]/g,'-');
var h='';for(var i=0;i<t.length;i++){var c=t.charCodeAt(i);if(c>255)c=63;h+=(c<16?'0':'')+c.toString(16)}return h}
function save(e){e.preventDefault();var m=document.getElementById('m');
call('neu/'+hex(m.value),function(r){if(r.status==200)m.value='';
out(r.status==200?'Nachricht gespeichert':r.status==409?'Speicher ist voll':'Speichern fehlgeschlagen')})}
function fetchOldest(){call('abholen',function(r){
out(r.status==200?r.responseText:r.status==404?'Keine Nachricht vorhanden':'Abholen fehlgeschlagen')})}
poll();
</script></body></html>
)HTML";

bool armWasPressed = false;
bool disarmWasPressed = false;

void setup() {
  pinMode(ARM_PIN, INPUT_PULLUP);
  pinMode(DISARM_PIN, INPUT_PULLUP);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(RED_PIN, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(9600); // Nicht auf den Monitor warten, der Alarm läuft auch ohne PC

  // Wartet, bis Linux gestartet ist. Nach dem Einschalten dauert das etwa eine Minute.
  Bridge.begin();
  setupHotspot();
  server.listenOnLocalhost();
  server.begin();
  digitalWrite(LED_BUILTIN, HIGH);
  Serial.println(F("Webseite bereit"));
}

void loop() {
  // Die Messung dauert 20 ms. In diesem Takt werden auch die Taster gelesen,
  // eine eigene Entprellung ist deshalb nicht nötig.
  int light = readLight();

  // '#' schaltet um, alle anderen Zeichen und Zeilenenden werden ignoriert
  bool toggle = Serial.read() == '#';

  bool armPressed = digitalRead(ARM_PIN) == LOW;
  bool disarmPressed = digitalRead(DISARM_PIN) == LOW;
  printButtons(armPressed, disarmPressed);

  // Ausschalten hat Vorrang, falls beide Taster gedrückt sind
  if (disarmPressed) {
    disarm();
  } else if (armPressed) {
    arm();
  } else if (toggle) {
    if (state == DISARMED) {
      arm();
    } else {
      disarm();
    }
  }
  handleWeb(light);

  if (state == ARMING && millis() - stateSince >= ARM_DELAY_MS) {
    setState(ARMED);
  }
  if (state == ARMED && light >= THRESHOLD) {
    setState(ALARM);
  } else if (state == ALARM && light < DARK_THRESHOLD) {
    Serial.println(F("Licht ist aus, ALARM beendet"));
    setState(ARMED);
  }

  updateLeds();
  printLight(light);
}

// Mittelwert über MEASURE_MS
int readLight() {
  unsigned long sum = 0;
  unsigned int count = 0;
  unsigned long start = millis();
  while (millis() - start < MEASURE_MS) {
    sum += analogRead(LIGHT_PIN);
    count++;
  }
  return sum / count;
}

// Meldet jeden Druck einmal, auch wenn der Taster gehalten wird
void printButtons(bool armPressed, bool disarmPressed) {
  if (armPressed && !armWasPressed) {
    Serial.println(F("Taster D2 (an) gedrueckt"));
  }
  if (disarmPressed && !disarmWasPressed) {
    Serial.println(F("Taster D3 (aus) gedrueckt"));
  }
  armWasPressed = armPressed;
  disarmWasPressed = disarmPressed;
}

void arm() {
  if (state == DISARMED) {
    setState(ARMING);
  }
}

void disarm() {
  if (state != DISARMED) {
    setState(DISARMED);
  }
}

void setState(State next) {
  state = next;
  stateSince = millis();
  switch (state) {
    case DISARMED: Serial.println(F("Alarm aus")); break;
    case ARMING:   Serial.println(F("Alarm wird eingeschaltet")); break;
    case ARMED:    Serial.println(F("Alarm an")); break;
    case ALARM:    Serial.println(F("ALARM durch Licht ausgeloest")); break;
  }
}

void updateLeds() {
  bool blinkOn = (millis() - stateSince) / BLINK_MS % 2 == 0;
  digitalWrite(GREEN_PIN, state == ARMED || (state == ARMING && blinkOn));
  digitalWrite(RED_PIN, state == ALARM && blinkOn);
}

// Gibt den Lichtwert nur aus, wenn der Alarm an ist
void printLight(int light) {
  if (state != ARMED && state != ALARM) {
    return;
  }
  if (millis() - lastPrint < PRINT_MS) {
    return;
  }
  lastPrint = millis();
  Serial.print(state == ALARM ? F("ALARM durch Licht, ") : F("Alarm an, "));
  Serial.print(F("Licht: "));
  Serial.println(light);
}

// Beantwortet höchstens einen Aufruf der Webseite
void handleWeb(int light) {
  BridgeClient client = server.accept();
  if (!client) {
    return;
  }
  // Der Webserver schickt den Teil der Adresse hinter /arduino/ und ein Zeilenende
  // Platz für "alarm/neu/", zwei Stellen pro Zeichen, ein Zeichen zu viel und '\0'
  char path[10 + 2 * MESSAGE_LENGTH + 2];
  size_t length = client.readBytesUntil('\r', path, sizeof(path) - 1);
  path[length] = '\0';

  if (strcmp_P(path, PSTR("alarm")) == 0) {
    sendText(client, PSTR("Status: 200\r\nContent-Type: text/html\r\nCache-Control: no-store\r\n\r\n"));
    sendText(client, PAGE);
  } else if (strcmp_P(path, PSTR("alarm/an")) == 0) {
    Serial.println(F("Webseite: Einschalten"));
    arm();
    sendStatus(client, light);
  } else if (strcmp_P(path, PSTR("alarm/aus")) == 0) {
    Serial.println(F("Webseite: Ausschalten"));
    disarm();
    sendStatus(client, light);
  } else if (strncmp_P(path, PSTR("alarm/neu/"), 10) == 0) {
    saveMessage(client, path + 10);
  } else if (strcmp_P(path, PSTR("alarm/abholen")) == 0) {
    fetchMessage(client);
  } else if (strcmp_P(path, PSTR("alarm/status")) == 0) {
    sendStatus(client, light);
  } else {
    sendText(client, PSTR("Status: 404\r\nContent-Type: text/plain\r\n\r\nNicht gefunden"));
  }
  client.stop();
}

// Speichert eine Nachricht. Die Webseite schickt jedes Zeichen als zwei Hexadezimalstellen,
// damit Leerzeichen, Umlaute und Schrägstriche unverändert durch den Webserver kommen.
void saveMessage(BridgeClient &client, const char *hex) {
  size_t digits = strlen(hex);
  bool valid = digits > 0 && digits % 2 == 0 && digits <= 2 * MESSAGE_LENGTH;
  for (size_t i = 0; i < digits; i++) {
    valid = valid && isHexadecimalDigit(hex[i]);
  }
  if (!valid) {
    sendText(client, PSTR("Status: 400\r\nContent-Type: text/plain\r\n\r\nUngueltig"));
    return;
  }
  if (messageCount == MESSAGE_COUNT) {
    Serial.println(F("Speicher ist voll"));
    sendText(client, PSTR("Status: 409\r\nContent-Type: text/plain\r\n\r\nSpeicher ist voll"));
    return;
  }

  char *message = messages[(oldestMessage + messageCount) % MESSAGE_COUNT];
  size_t length = digits / 2;
  for (size_t i = 0; i < length; i++) {
    uint8_t c = hexValue(hex[2 * i]) * 16 + hexValue(hex[2 * i + 1]);
    // Steuerzeichen werden zu Leerzeichen, damit jede Nachricht in einer Zeile bleibt
    bool control = c < 32 || (c >= 127 && c < 160);
    message[i] = control ? ' ' : c;
  }
  message[length] = '\0';
  messageCount++;

  uint8_t text[2 * MESSAGE_LENGTH];
  size_t size = toUtf8(message, text);
  Serial.print(F("Nachricht gespeichert: "));
  Serial.write(text, size);
  Serial.println();
  sendText(client, PSTR("Status: 200\r\nContent-Type: text/plain\r\nCache-Control: no-store\r\n\r\nGespeichert"));
}

// Schickt die älteste Nachricht und entfernt sie aus dem Speicher
void fetchMessage(BridgeClient &client) {
  if (messageCount == 0) {
    sendText(client, PSTR("Status: 404\r\nContent-Type: text/plain\r\nCache-Control: no-store\r\n\r\nKeine Nachricht"));
    return;
  }
  uint8_t text[2 * MESSAGE_LENGTH];
  size_t size = toUtf8(messages[oldestMessage], text);
  oldestMessage = (oldestMessage + 1) % MESSAGE_COUNT;
  messageCount--;

  Serial.print(F("Nachricht abgeholt: "));
  Serial.write(text, size);
  Serial.println();
  sendText(client, PSTR("Status: 200\r\nContent-Type: text/plain; charset=utf-8\r\nCache-Control: no-store\r\n\r\n"));
  client.write(text, size);
}

// Gespeichert ist ein Byte pro Zeichen (Latin-1). Browser und serieller Monitor erwarten
// UTF-8, dort belegen Umlaute zwei Bytes.
size_t toUtf8(const char *message, uint8_t *text) {
  size_t size = 0;
  for (; *message != '\0'; message++) {
    uint8_t c = *message;
    if (c < 128) {
      text[size++] = c;
    } else {
      text[size++] = 0xC0 | (c >> 6);
      text[size++] = 0x80 | (c & 0x3F);
    }
  }
  return size;
}

uint8_t hexValue(char digit) {
  return digit <= '9' ? digit - '0' : (digit | 0x20) - 'a' + 10;
}

void sendStatus(BridgeClient &client, int light) {
  sendText(client, PSTR("Status: 200\r\nContent-Type: application/json\r\nCache-Control: no-store\r\n\r\n"));
  const char *name = "aus";
  switch (state) {
    case DISARMED: break;
    case ARMING:   name = "startet"; break;
    case ARMED:    name = "an"; break;
    case ALARM:    name = "alarm"; break;
  }
  char json[60];
  int length = snprintf_P(json, sizeof(json), PSTR("{\"state\":\"%s\",\"light\":%d,\"messages\":%d}"), name, light, messageCount);
  client.write((const uint8_t *)json, length);
}

// Sendet Text aus dem Programmspeicher in Blöcken. client.print(F(...)) würde jedes
// Zeichen einzeln an Linux schicken und für die Seite mehrere Sekunden brauchen.
void sendText(BridgeClient &client, const char *text) {
  uint8_t block[64];
  size_t left = strlen_P(text);
  while (left > 0) {
    size_t size = min(left, sizeof(block));
    memcpy_P(block, text, size);
    client.write(block, size);
    text += size;
    left -= size;
  }
}

// Stellt das WLAN des Yún auf einen eigenen Hotspot um. Geschrieben wird nur, was
// abweicht, das schont den Flash-Speicher.
void setupHotspot() {
  bool changed = false;
  changed |= setOption(F("wireless.radio0.channel"), "11", false);
  changed |= setOption(F("wireless.@wifi-iface[0].mode"), "ap", false);
  changed |= setOption(F("wireless.@wifi-iface[0].ssid"), HOTSPOT_SSID, false);
  changed |= setOption(F("wireless.@wifi-iface[0].encryption"), "psk2", false);
  changed |= setOption(F("wireless.@wifi-iface[0].key"), HOTSPOT_PASSWORD, false);
  changed |= setOption(F("network.lan.proto"), "static", false);
  changed |= setOption(F("network.lan.ipaddr"), HOTSPOT_IP, false);
  changed |= setOption(F("network.lan.netmask"), "255.255.255.0", false);
  changed |= setOption(F("dhcp.@dnsmasq[0].interface"), "lo,wlan0", true);
  if (!changed) {
    return;
  }
  Serial.println(F("Hotspot wird eingerichtet"));
  runCommand(F("uci commit"));
  runCommand(F("/etc/init.d/network restart >/dev/null 2>&1"));
  runCommand(F("sleep 5; /etc/init.d/dnsmasq restart >/dev/null 2>&1"));
}

// Setzt eine Einstellung von Linux. Ergebnis ist false, wenn der Wert schon stimmt.
bool setOption(const __FlashStringHelper *key, const char *value, bool isList) {
  String command = F("[ \"$(uci -q get ");
  command += key;
  command += F(")\" = '");
  command += value;
  command += F("' ]");
  if (runCommand(command) == 0) {
    return false;
  }
  command = F("uci -q delete ");
  command += key;
  command += F("; uci ");
  command += isList ? F("add_list ") : F("set ");
  command += key;
  command += F("='");
  command += value;
  command += '\'';
  runCommand(command);
  return true;
}

unsigned int runCommand(const String &command) {
  Process process;
  return process.runShellCommand(command);
}
