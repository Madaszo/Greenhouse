#include <WiFi.h>
#include <WebServer.h>
#include "dht11.h"

constexpr uint8_t WATER_PUMP_PIN = 25;
constexpr uint8_t FAN_PIN = 26;
constexpr uint8_t SENSORS_POWER_PIN = 12;
constexpr uint8_t WATER_SENSOR_PIN = 34;
constexpr uint8_t DHT_SENSOR_PIN = 14;

int targetTemperature = 20;
int waterThreshold = 2048;

const unsigned long wateringTime = 1000;
const unsigned long waterCheckTime = 60 * 1000;
const unsigned long climateReadTime = 2000;
const unsigned long waterReadTime = 2000;

const char* ssid = "MarcelDudaPhone";
const char* password = "";

WebServer server(80);
dht11 DHT11;

unsigned long lastWaterCheck = 0;
unsigned long lastWaterRead = 0;
unsigned long lastClimateRead = 0;
unsigned long pumpStartedAt = 0;

int currentTemperature = 0;
int currentHumidity = 0;
int currentWaterLevel = 0;

bool pumpIsOn = false;
bool fanIsOn = false;
bool pumpManualOverride = false;
bool fanManualOverride = false;

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pl">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Smart Greenhouse</title>
  <style>
    body { font-family: Arial, sans-serif; margin: 24px; background: #f5f5f5; color: #222; }
    .card { max-width: 720px; margin: 0 auto; background: #fff; padding: 20px; border: 1px solid #ddd; border-radius: 8px; }
    h1 { margin-top: 0; }
    .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(180px, 1fr)); gap: 12px; }
    .box { padding: 12px; border: 1px solid #ddd; border-radius: 6px; background: #fafafa; }
    label { display: block; margin: 10px 0 4px; }
    input { width: 100%; padding: 8px; box-sizing: border-box; }
    button { margin: 6px 6px 0 0; padding: 10px 14px; cursor: pointer; }
    .row { margin-top: 16px; }
    .status { margin-top: 12px; font-size: 0.95rem; color: #444; }
  </style>
</head>
<body>
  <div class="card">
    <h1>Smart Greenhouse</h1>
    <div class="grid">
      <div class="box">Temperatura: <strong id="temperature">--</strong> &deg;C</div>
      <div class="box">Wilgotność powietrza: <strong id="humidity">--</strong> %</div>
      <div class="box">Poziom wody / gleba: <strong id="waterLevel">--</strong></div>
      <div class="box">Pompka: <strong id="pumpState">--</strong></div>
      <div class="box">Wiatrak: <strong id="fanState">--</strong></div>
    </div>

    <div class="row">
      <label for="targetTemperature">Docelowa temperatura</label>
      <input id="targetTemperature" type="number">

      <label for="waterThreshold">Próg wilgotności / wody</label>
      <input id="waterThreshold" type="number">

      <button id="saveSettings">Zapisz ustawienia</button>
    </div>

    <div class="row">
      <button id="pumpOn">Włącz Pompę</button>
      <button id="pumpOff">Wyłącz Pompę</button>
      <button id="fanOn">Włącz Wiatrak</button>
      <button id="fanOff">Wyłącz Wiatrak</button>
    </div>

    <div class="status" id="status">Łączenie...</div>
  </div>

  <script>
    const temperature = document.getElementById('temperature');
    const humidity = document.getElementById('humidity');
    const waterLevel = document.getElementById('waterLevel');
    const pumpState = document.getElementById('pumpState');
    const fanState = document.getElementById('fanState');
    const targetTemperature = document.getElementById('targetTemperature');
    const waterThreshold = document.getElementById('waterThreshold');
    const status = document.getElementById('status');

    async function refreshReadings() {
      try {
        const response = await fetch('/api/readings');
        const data = await response.json();

        temperature.textContent = data.temperature;
        humidity.textContent = data.humidity;
        waterLevel.textContent = data.waterLevel;
        pumpState.textContent = data.pumpOn ? 'ON' : 'OFF';
        fanState.textContent = data.fanOn ? 'ON' : 'OFF';

        if (document.activeElement !== targetTemperature) {
          targetTemperature.value = data.targetTemperature;
        }
        if (document.activeElement !== waterThreshold) {
          waterThreshold.value = data.waterThreshold;
        }

        status.textContent = 'Dane odświeżone';
      } catch (error) {
        status.textContent = 'Błąd odczytu danych';
      }
    }

    async function sendCommand(url) {
      await fetch(url);
      await refreshReadings();
    }

    document.getElementById('saveSettings').addEventListener('click', async () => {
      const body = new URLSearchParams({
        targetTemperature: targetTemperature.value,
        waterThreshold: waterThreshold.value
      });

      await fetch('/api/settings', {
        method: 'POST',
        headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
        body
      });

      await refreshReadings();
    });

    document.getElementById('pumpOn').addEventListener('click', () => sendCommand('/api/pump/on'));
    document.getElementById('pumpOff').addEventListener('click', () => sendCommand('/api/pump/off'));
    document.getElementById('fanOn').addEventListener('click', () => sendCommand('/api/fan/on'));
    document.getElementById('fanOff').addEventListener('click', () => sendCommand('/api/fan/off'));

    refreshReadings();
    setInterval(refreshReadings, 2000);
  </script>
</body>
</html>
)rawliteral";

void serve_root();
void serve_readings();
void save_settings();
void pump_on_manual();
void pump_off_manual();
void fan_on_manual();
void fan_off_manual();

void startPump(bool manualOverride = false) {
  digitalWrite(WATER_PUMP_PIN, HIGH);
  pumpIsOn = true;
  pumpStartedAt = millis();
  pumpManualOverride = manualOverride;
}

void stopPump() {
  digitalWrite(WATER_PUMP_PIN, LOW);
  pumpIsOn = false;
}

void turn_on_fan() {
  digitalWrite(FAN_PIN, HIGH);
  fanIsOn = true;
}

void turn_off_fan() {
  digitalWrite(FAN_PIN, LOW);
  fanIsOn = false;
}

void update_pump_state() {
  if (pumpIsOn && !pumpManualOverride && (millis() - pumpStartedAt >= wateringTime)) {
    stopPump();
  }
}

void read_water_level() {
  digitalWrite(SENSORS_POWER_PIN, HIGH);
  delay(10);

  currentWaterLevel = analogRead(WATER_SENSOR_PIN);

  digitalWrite(SENSORS_POWER_PIN, LOW);
}

void read_temperature_level() {
  digitalWrite(SENSORS_POWER_PIN, HIGH);
  delay(10);

  if (DHT11.read(DHT_SENSOR_PIN) == DHTLIB_OK) {
    currentTemperature = DHT11.temperature;
    currentHumidity = DHT11.humidity;
  }

  digitalWrite(SENSORS_POWER_PIN, LOW);
}

void handle_automation() {
  if (millis() - lastWaterRead >= waterReadTime) {
    lastWaterRead = millis();
    read_water_level();
  }

  if (millis() - lastWaterCheck >= waterCheckTime) {
    lastWaterCheck = millis();

    if (!pumpManualOverride && !pumpIsOn && currentWaterLevel <= waterThreshold) {
      startPump(false);
    }
  }

  if (millis() - lastClimateRead >= climateReadTime) {
    lastClimateRead = millis();
    read_temperature_level();
  }

  if (!fanManualOverride) {
    if (currentTemperature > targetTemperature) {
      turn_on_fan();
    } else {
      turn_off_fan();
    }
  }

  update_pump_state();
}

void setup_wifi() {
  if (ssid[0] == '\0') {
    Serial.println("SSID is empty - WiFi disabled until credentials are set.");
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 15000) {
    delay(500);
    Serial.print('.');
  }

  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Connected. IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("WiFi connection timeout.");
  }
}

void setup_routes() {
  server.on("/", HTTP_GET, serve_root);
  server.on("/api/readings", HTTP_GET, serve_readings);
  server.on("/api/settings", HTTP_POST, save_settings);
  server.on("/api/pump/on", HTTP_GET, pump_on_manual);
  server.on("/api/pump/off", HTTP_GET, pump_off_manual);
  server.on("/api/fan/on", HTTP_GET, fan_on_manual);
  server.on("/api/fan/off", HTTP_GET, fan_off_manual);
  server.onNotFound([]() {
    server.send(404, "text/plain", "Not found");
  });
}

void serve_root() {
  server.send_P(200, "text/html", INDEX_HTML);
}

void serve_readings() {
  String response = "{";
  response += "\"temperature\":" + String(currentTemperature) + ",";
  response += "\"humidity\":" + String(currentHumidity) + ",";
  response += "\"waterLevel\":" + String(currentWaterLevel) + ",";
  response += "\"targetTemperature\":" + String(targetTemperature) + ",";
  response += "\"waterThreshold\":" + String(waterThreshold) + ",";
  response += "\"pumpOn\":" + String(pumpIsOn ? "true" : "false") + ",";
  response += "\"fanOn\":" + String(fanIsOn ? "true" : "false");
  response += "}";

  server.send(200, "application/json", response);
}

void save_settings() {
  if (server.hasArg("targetTemperature")) {
    targetTemperature = server.arg("targetTemperature").toInt();
  }

  if (server.hasArg("waterThreshold")) {
    waterThreshold = server.arg("waterThreshold").toInt();
  }

  server.send(200, "application/json", "{\"ok\":true}");
}

void pump_on_manual() {
  pumpManualOverride = true;
  startPump(true);
  server.send(200, "application/json", "{\"ok\":true}");
}

void pump_off_manual() {
  pumpManualOverride = false;
  stopPump();
  server.send(200, "application/json", "{\"ok\":true}");
}

void fan_on_manual() {
  fanManualOverride = true;
  turn_on_fan();
  server.send(200, "application/json", "{\"ok\":true}");
}

void fan_off_manual() {
  fanManualOverride = false;
  turn_off_fan();
  server.send(200, "application/json", "{\"ok\":true}");
}

void setup() {
  Serial.begin(115200);

  pinMode(WATER_PUMP_PIN, OUTPUT);
  pinMode(FAN_PIN, OUTPUT);
  pinMode(SENSORS_POWER_PIN, OUTPUT);
  pinMode(WATER_SENSOR_PIN, INPUT);
  pinMode(DHT_SENSOR_PIN, INPUT_PULLUP);

  stopPump();
  turn_off_fan();
  digitalWrite(SENSORS_POWER_PIN, LOW);

  setup_wifi();
  setup_routes();
  server.begin();

  read_water_level();
  read_temperature_level();
}

void loop() {
  server.handleClient();
  handle_automation();
}