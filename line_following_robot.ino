
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// =============== WIFI HOTSPOT ====================
const char* AP_SSID = "12345678";
const char* AP_PASSWORD = "22446688";

ESP8266WebServer server(80);

// =============== SENSOR PINS =====================
#define LEFT_SENSOR  D5
#define RIGHT_SENSOR D6

// Sensor readings confirmed:
// BLACK = HIGH (1)
// WHITE = LOW  (0)

// =============== L298N MOTOR PINS ================
#define ENA D0
#define IN1 D1
#define IN2 D2

#define ENB D4
#define IN3 D7
#define IN4 D8

// =============== TIMING ==========================
const unsigned long GAP_CONFIRM_MS = 250;
const unsigned long GAP_STOP_MS = 3000;
const unsigned long SEARCH_TIMEOUT_MS = 5000;

// Slow search pulse settings
const unsigned long SEARCH_ON_MS = 80;
const unsigned long SEARCH_OFF_MS = 120;

// =============== ROBOT STATES ====================
enum RobotState {
  STOPPED,
  FOLLOWING,
  GAP_WAIT,
  SEARCHING
};

RobotState robotState = STOPPED;
bool robotEnabled = false;

int leftValue = LOW;
int rightValue = LOW;

unsigned long whiteStartTime = 0;
unsigned long stateStartTime = 0;
unsigned long searchPulseTime = 0;
unsigned long eventNumber = 0;

bool searchMotorOn = false;

String lastEvent = "Ready - press START";
String eventHistory = "Ready - press START\n";

// =============== SENSOR LOGIC ====================
bool bothWhite() {
  return leftValue == LOW && rightValue == LOW;
}

bool anyBlack() {
  return leftValue == HIGH || rightValue == HIGH;
}

// =============== MOTOR CONTROL ===================
void motorsStop() {
  digitalWrite(ENA, LOW);
  digitalWrite(ENB, LOW);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void motorsForward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, HIGH);
}

void turnLeft() {
  // Stop left motor; right motor moves forward
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  digitalWrite(ENA, LOW);
  digitalWrite(ENB, HIGH);
}

void turnRight() {
  // Left motor moves forward; stop right motor
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);

  digitalWrite(ENA, HIGH);
  digitalWrite(ENB, LOW);
}

void motorsSearchPulse() {
  unsigned long now = millis();

  unsigned long interval =
      searchMotorOn ? SEARCH_ON_MS : SEARCH_OFF_MS;

  if (now - searchPulseTime >= interval) {
    searchPulseTime = now;
    searchMotorOn = !searchMotorOn;
  }

  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  digitalWrite(ENA, searchMotorOn ? HIGH : LOW);
  digitalWrite(ENB, searchMotorOn ? HIGH : LOW);
}

// =============== EVENT LOG =======================
void addEvent(const String& message) {
  eventNumber++;
  lastEvent = message;

  eventHistory = String(eventNumber) + ". " +
                 message + "\n" + eventHistory;

  if (eventHistory.length() > 1800) {
    eventHistory = eventHistory.substring(0, 1800);
  }

  Serial.println(message);
}

String stateName() {
  switch (robotState) {
    case STOPPED:   return "STOPPED";
    case FOLLOWING: return "FOLLOWING LINE";
    case GAP_WAIT:  return "GAP DETECTED - STOPPED";
    case SEARCHING: return "SEARCHING FOR LINE";
  }

  return "UNKNOWN";
}

// =============== WEBPAGE =========================
const char webpage[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Line Follower Robot</title>
<style>
body {
  font-family: Arial, sans-serif;
  background: #101827;
  color: white;
  text-align: center;
  padding: 15px;
}
.card {
  background: #202d40;
  padding: 16px;
  margin: 12px auto;
  border-radius: 12px;
  max-width: 520px;
}
button {
  padding: 13px 25px;
  margin: 6px;
  border: none;
  border-radius: 8px;
  font-size: 16px;
  cursor: pointer;
}
.start { background: #35c979; }
.stop { background: #f05a67; color: white; }
#events {
  white-space: pre-wrap;
  text-align: left;
  overflow-wrap: anywhere;
}
</style>
</head>
<body>
<h2>Line Follower Robot</h2>
<p>ESP8266 Local Dashboard</p>

<div class="card">
<h3>Robot Status</h3>
<p id="status">Connecting...</p>
<p id="sensors">Left: -- | Right: --</p>

<button class="start" onclick="sendCommand('/api/start')">
START
</button>
<button class="stop" onclick="sendCommand('/api/stop')">
STOP
</button>

<p id="message"></p>
</div>

<div class="card">
<h3>Latest Event</h3>
<p id="latest">Waiting...</p>
</div>

<div class="card">
<h3>Event History</h3>
<div id="events">No events yet</div>
</div>

<script>
let lastEventNumber = -1;

async function sendCommand(url) {
  try {
    const response = await fetch(url, {cache: 'no-store'});
    document.getElementById('message').textContent =
      await response.text();
    await refreshStatus();
  } catch (e) {
    document.getElementById('message').textContent =
      'Command failed. Check Wi-Fi.';
  }
}

async function refreshStatus() {
  try {
    const response = await fetch('/api/status?t=' + Date.now(),
                                 {cache: 'no-store'});
    const data = await response.json();

    document.getElementById('status').textContent = data.status;
    document.getElementById('sensors').textContent =
      'Left: ' + data.left + ' | Right: ' + data.right;
    document.getElementById('latest').textContent = data.latest;

    if (lastEventNumber !== -1 &&
        data.eventNumber !== lastEventNumber &&
        data.latest.indexOf('GAP DETECTED') >= 0) {
      alert('Gap detected! Robot stopped for 3 seconds.');
    }

    lastEventNumber = data.eventNumber;

    const er = await fetch('/api/events?t=' + Date.now(),
                           {cache: 'no-store'});
    document.getElementById('events').textContent = await er.text();

  } catch (e) {
    document.getElementById('status').textContent =
      'Waiting for ESP8266...';
  }
}

setInterval(refreshStatus, 700);
refreshStatus();
</script>
</body>
</html>
)HTML";

// =============== WEB API =========================
void handleStatus() {
  String safeEvent = lastEvent;
  safeEvent.replace("\\", "\\\\");
  safeEvent.replace("\"", "\\\"");
  safeEvent.replace("\n", " ");

  String json = "{";
  json += "\"status\":\"" + stateName() + "\",";
  json += "\"left\":" + String(leftValue) + ",";
  json += "\"right\":" + String(rightValue) + ",";
  json += "\"eventNumber\":" + String(eventNumber) + ",";
  json += "\"latest\":\"" + safeEvent + "\"}";

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void handleStart() {
  robotEnabled = true;
  robotState = FOLLOWING;
  whiteStartTime = 0;

  searchMotorOn = false;
  searchPulseTime = millis();

  motorsStop();
  addEvent("START command received");

  server.send(200, "text/plain", "START command accepted");
}

void handleStop() {
  robotEnabled = false;
  robotState = STOPPED;
  whiteStartTime = 0;

  motorsStop();
  addEvent("STOP command received");

  server.send(200, "text/plain", "STOP command accepted");
}

void setupWebServer() {
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html", webpage);
  });

  server.on("/api/status", HTTP_GET, handleStatus);

  server.on("/api/events", HTTP_GET, []() {
    server.send(200, "text/plain", eventHistory);
  });

  server.on("/api/start", HTTP_GET, handleStart);
  server.on("/api/stop", HTTP_GET, handleStop);

  server.onNotFound([]() {
    server.send(404, "text/plain", "Not found");
  });

  server.begin();
}

// =============== SETUP ===========================
void setup() {
  Serial.begin(115200);

  pinMode(LEFT_SENSOR, INPUT);
  pinMode(RIGHT_SENSOR, INPUT);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  motorsStop();

  WiFi.mode(WIFI_AP);
  bool apStarted = WiFi.softAP(AP_SSID, AP_PASSWORD);

  Serial.println();
  Serial.println("Line Follower Robot Starting");

  if (apStarted) {
    Serial.println("Hotspot started");
    Serial.print("SSID: ");
    Serial.println(AP_SSID);
    Serial.print("Password: ");
    Serial.println(AP_PASSWORD);
    Serial.print("Webpage: http://");
    Serial.println(WiFi.softAPIP());
  } else {
    Serial.println("Hotspot failed to start");
  }

  setupWebServer();
  addEvent("Ready - press START");
}

// =============== MAIN LOOP =======================
void loop() {
  server.handleClient();

  leftValue = digitalRead(LEFT_SENSOR);
  rightValue = digitalRead(RIGHT_SENSOR);

  unsigned long now = millis();

  if (!robotEnabled || robotState == STOPPED) {
    motorsStop();
    yield();
    return;
  }

  // -------- FOLLOW THE BLACK LINE ----------------
  if (robotState == FOLLOWING) {
    if (bothWhite()) {
      if (whiteStartTime == 0) {
        whiteStartTime = now;
      }

      if (now - whiteStartTime >= GAP_CONFIRM_MS) {
        motorsStop();

        robotState = GAP_WAIT;
        stateStartTime = now;

        addEvent("GAP DETECTED - stopped for 3 seconds");
      } else {
        motorsStop();
      }
    } else {
      whiteStartTime = 0;

      if (leftValue == HIGH && rightValue == HIGH) {
        motorsForward();
      }
      else if (leftValue == HIGH && rightValue == LOW) {
        turnLeft();
      }
      else if (leftValue == LOW && rightValue == HIGH) {
        turnRight();
      }
    }
  }

  // -------- STOP DURING GAP ----------------------
  else if (robotState == GAP_WAIT) {
    motorsStop();

    if (now - stateStartTime >= GAP_STOP_MS) {
      robotState = SEARCHING;
      stateStartTime = now;
      searchPulseTime = now;
      searchMotorOn = false;

      addEvent("Waiting complete - searching for line");
    }
  }

  // -------- SEARCH FOR BLACK LINE ----------------
  else if (robotState == SEARCHING) {
    if (anyBlack()) {
      robotState = FOLLOWING;
      whiteStartTime = 0;

      motorsForward();
      addEvent("Line detected - resuming line following");
    }
    else if (now - stateStartTime >= SEARCH_TIMEOUT_MS) {
      motorsStop();

      robotState = STOPPED;
      robotEnabled = false;

      addEvent("Line not found - robot stopped");
    }
    else {
      motorsSearchPulse();
    }
  }

  yield();
}
