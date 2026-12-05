#include <WiFi.h>
#include <WebServer.h>

const char* AP_SSID = "FlipperESP32-Control";
const char* AP_PASS = "12345678";

const int IR_TX_PIN = 4;   // LED IR Transmitter (via transistor NPN + resistor)
const int IR_RX_PIN = 15;  // Sensor IR Receiver (VS1838B / TSOP4838)

WebServer server(80);

// Pemancar sinyal modulasi 38kHz standar remote TV/AC
void pulse38k(int durationUs) {
  unsigned long start = micros();
  while (micros() - start < (unsigned long)durationUs) {
    digitalWrite(IR_TX_PIN, HIGH);
    delayMicroseconds(13);
    digitalWrite(IR_TX_PIN, LOW);
    delayMicroseconds(13);
  }
}

void spaceUs(int durationUs) {
  digitalWrite(IR_TX_PIN, LOW);
  if (durationUs > 0) delayMicroseconds(durationUs);
}

// Kirim protokol NEC / Samsung32
void sendNecFrame(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3, int hdrMark = 9000, int hdrSpace = 4500) {
  pulse38k(hdrMark);
  spaceUs(hdrSpace);
  uint8_t bytes[4] = { b0, b1, b2, b3 };
  for (int i = 0; i < 4; i++) {
    for (int bit = 0; bit < 8; bit++) {
      pulse38k(560);
      if ((bytes[i] >> bit) & 1) {
        spaceUs(1690);
      } else {
        spaceUs(560);
      }
    }
  }
  pulse38k(560);
  spaceUs(0);
}

// Universal TV Power (Samsung, LG, NEC/Polytron, Toshiba/Sharp, Xiaomi/Hisense)
void runUniversalTvPower() {
  sendNecFrame(0x07, 0x07, 0x02, 0xFD, 4500, 4500); // Samsung
  delay(250);
  sendNecFrame(0x04, 0xFB, 0x08, 0xF7, 9000, 4500); // LG
  delay(250);
  sendNecFrame(0x00, 0xFF, 0x12, 0xED, 9000, 4500); // NEC / Polytron / TCL
  delay(250);
  sendNecFrame(0x40, 0xBF, 0x12, 0xED, 9000, 4500); // Toshiba / Sharp
  delay(250);
  sendNecFrame(0x00, 0xBF, 0x0D, 0xF2, 9000, 4500); // Xiaomi / Hisense
}

// Parse & kirim data mentah (raw timings mikrodetik) dari file .ir Flipper Zero
void sendRawTimingsFromString(const String& rawStr) {
  int startIdx = 0;
  int index = 0;
  while (startIdx < rawStr.length()) {
    int spaceIdx = rawStr.indexOf(' ', startIdx);
    String token = (spaceIdx == -1) ? rawStr.substring(startIdx) : rawStr.substring(startIdx, spaceIdx);
    token.trim();
    if (token.length() > 0) {
      int us = token.toInt();
      if (us > 0) {
        if (index % 2 == 0) {
          pulse38k(us);
        } else {
          spaceUs(us);
        }
        index++;
      }
    }
    if (spaceIdx == -1) break;
    startIdx = spaceIdx + 1;
  }
  spaceUs(0);
}

void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>FlipperESP32 Controller</title>
  <style>
    body { font-family: sans-serif; background: #121212; color: #f5f5f5; padding: 16px; margin: 0; }
    h2 { color: #ff8200; margin-top: 0; }
    .card { background: #1e1e1e; padding: 14px; border-radius: 10px; margin-bottom: 14px; }
    button { background: #ff8200; color: #000; border: none; padding: 12px 16px; border-radius: 8px; font-weight: bold; width: 100%; margin-top: 8px; font-size: 15px; }
    textarea { width: 100%; box-sizing: border-box; background: #111; color: #0f0; border: 1px solid #333; border-radius: 6px; padding: 8px; margin-top: 8px; font-family: monospace; }
    #status { color: #00ff66; font-family: monospace; margin-top: 10px; }
  </style>
</head>
<body>
  <h2>FlipperESP32 IR Node</h2>
  <div class="card">
    <strong>1. Universal TV Power (Brute-Force)</strong>
    <button onclick="sendCmd('TV_ALL')">Kirim Power Semua TV</button>
    <button onclick="sendCmd('TV_LG')" style="background:#2c2c2c;color:#fff;">Power LG / NEC</button>
    <button onclick="sendCmd('TV_SAMSUNG')" style="background:#2c2c2c;color:#fff;">Power Samsung</button>
  </div>
  <div class="card">
    <strong>2. Kirim Raw Data Flipper (.ir)</strong>
    <textarea id="rawBox" rows="4" placeholder="Tempel baris data: dari file .ir (contoh: 9000 4500 560 560 ...)"></textarea>
    <button onclick="sendRaw()">Kirim Sinyal Raw IR</button>
  </div>
  <div id="status">Status: Siap (IR TX: GPIO 4)</div>
  <script>
    async function sendCmd(c) {
      document.getElementById('status').innerText = 'Mengirim ' + c + '...';
      const r = await fetch('/ir?cmd=' + c);
      document.getElementById('status').innerText = await r.text();
    }
    async function sendRaw() {
      const data = document.getElementById('rawBox').value;
      document.getElementById('status').innerText = 'Mengirim Raw IR...';
      const r = await fetch('/ir/raw', { method: 'POST', body: data });
      document.getElementById('status').innerText = await r.text();
    }
  </script>
</body>
</html>
)rawliteral";
  server.send(200, "text/html", html);
}

void handleIrCmd() {
  String cmd = server.arg("cmd");
  if (cmd == "TV_ALL") {
    runUniversalTvPower();
    server.send(200, "text/plain", "OK: Universal TV Power terkirim");
  } else if (cmd == "TV_LG") {
    sendNecFrame(0x04, 0xFB, 0x08, 0xF7);
    server.send(200, "text/plain", "OK: Power LG terkirim");
  } else if (cmd == "TV_SAMSUNG") {
    sendNecFrame(0x07, 0x07, 0x02, 0xFD, 4500, 4500);
    server.send(200, "text/plain", "OK: Power Samsung terkirim");
  } else {
    server.send(400, "text/plain", "Perintah tidak dikenal");
  }
}

void handleIrRaw() {
  if (server.hasArg("plain")) {
    String body = server.arg("plain");
    int dataIdx = body.indexOf("data:");
    if (dataIdx != -1) {
      body = body.substring(dataIdx + 5);
    }
    sendRawTimingsFromString(body);
    server.send(200, "text/plain", "OK: Sinyal Raw .ir terkirim");
  } else {
    server.send(400, "text/plain", "Body kosong");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(IR_TX_PIN, OUTPUT);
  pinMode(IR_RX_PIN, INPUT);
  digitalWrite(IR_TX_PIN, LOW);

  WiFi.softAP(AP_SSID, AP_PASS);
  server.on("/", handleRoot);
  server.on("/ir", handleIrCmd);
  server.on("/ir/raw", HTTP_POST, handleIrRaw);
  server.begin();
}

void loop() {
  server.handleClient();
}
