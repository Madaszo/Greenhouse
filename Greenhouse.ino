// Biblioteka do czujnika DHT11 (Asair)
#include <dht11.h>

// Definicje pinów
const int sensorPin = 34;      // Pin wejściowy (czyta wilgotność)
const int sensorPowerPin = 25; // Pin wyjściowy (zasila czujnik) - np. 32 (NIE 35!)
const int dhtPin = 27;          // Pin danych DHT11

dht11 DHT11;

void setup() {
  Serial.begin(115200);
  pinMode(dhtPin, INPUT_PULLUP);
  
  // Ustawienie pinu zasilania jako wyjście (OUTPUT)
  pinMode(sensorPowerPin, OUTPUT);
  
  // Domyślnie wyłączamy zasilanie czujnika na starcie
  digitalWrite(sensorPowerPin, LOW); 
}

void loop() {
  // 1. Włącz zasilanie czujnika (podaje 3.3V na pin 32)
  digitalWrite(sensorPowerPin, HIGH);
  
  // Odczekaj chwilę (10 milisekund), aby elektronika czujnika się uruchomiła i napięcie ustabilizowało
  delay(10000);
  
  // 2. Wykonaj pomiar wilgotności
  int sensorValue = analogRead(sensorPin);
  
  // 3. Natychmiast wyłącz zasilanie, aby zapobiec korozji!
  digitalWrite(sensorPowerPin, LOW);

  // 4. Odczyt temperatury i wilgotności powietrza z DHT11
  int chk = -1;
  for (int attempt = 0; attempt < 3; attempt++) {
    chk = DHT11.read(dhtPin);
    if (chk == 0) {
      break;
    }
    delay(2000);
  }

  // Wypisz wynik w Monitorze Portu Szeregowego lub w PuTTY
  Serial.print("Wartość z czujnika: ");
  Serial.println(sensorValue);

  if (chk == 0) {
    Serial.print("Wilgotnosc powietrza: ");
    Serial.print(DHT11.humidity);
    Serial.println(" %");

    Serial.print("Temperatura: ");
    Serial.print(DHT11.temperature);
    Serial.println(" *C");
  } else {
    Serial.println("Blad odczytu z DHT11!");
  }

  // Czekaj kilka sekund przed kolejnym pomiarem
  delay(50000); 
}