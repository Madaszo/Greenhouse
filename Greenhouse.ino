#include "dht11.h"

constexpr uint8_t WATER_PUMP_PIN = 10;
constexpr uint8_t FAN_PIN = 11;
constexpr uint8_t SENSORS_POWER_PIN = 12;
constexpr uint8_t WATER_SENSOR_PIN = 13;
constexpr uint8_t DHT_SENSOR_PIN = 14;

constexpr uint8_t WATER_THRESHOLD = 4096 / 2;
constexpr uint8_t TARGET_TEMPERATURE = 20;

unsigned long lastWaterCheck = 0;
unsigned long wateringTime = 1000;
unsigned long waterCheckTime = 60 * 1000;

dht11 DHT11;

void setup() {

  Serial.begin(115200);

  pinMode(WATER_PUMP_PIN, OUTPUT);
  pinMode(FAN_PIN, OUTPUT);
  pinMode(SENSORS_POWER_PIN, OUTPUT);
  
  pinMode(WATER_SENSOR_PIN, INPUT);
  pinMode(DHT_SENSOR_PIN, INPUT_PULLUP);
}

void loop() {
  
  if (millis() - lastWaterCheck >= waterCheckTime){
    lastWaterCheck = millis();
    int waterLevel = read_water_level();

    if(waterLevel <= WATER_THRESHOLD){
      pump_water();
    }
  }

  int temperature = read_temperature_level();

  if(temperature > TARGET_TEMPERATURE)
    turn_on_fan();
  else
    turn_off_fan();
}


int read_water_level() {
  
  digitalWrite(SENSORS_POWER_PIN, HIGH);
  delay(10);

  int water_level = analogRead(WATER_SENSOR_PIN);

  digitalWrite(SENSORS_POWER_PIN, LOW);

  return water_level;
}

int read_temperature_level() {
  digitalWrite(SENSORS_POWER_PIN, HIGH);
  delay(10);

  int temperature = 0;
  if(DHT11.read(DHT_SENSOR_PIN) == DHTLIB_OK)
    temperature = DHT11.temperature;

  digitalWrite(SENSORS_POWER_PIN, LOW);

  return temperature;
}

void pump_water(){
  digitalWrite(WATER_PUMP_PIN, HIGH);
  delay(wateringTime);
  digitalWrite(WATER_PUMP_PIN, LOW);
}

void turn_on_fan() {
  digitalWrite(FAN_PIN, HIGH);
}

void turn_off_fan() {
  digitalWrite(FAN_PIN, LOW);
}