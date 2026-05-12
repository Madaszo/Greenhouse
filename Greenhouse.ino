// Definicje pinów
const int sensorPin = 34;      // Pin wejściowy (czyta wilgotność)
const int sensorPowerPin = 25; // Pin wyjściowy (zasila czujnik) - np. 32 (NIE 35!)

void setup() {
  Serial.begin(115200);
  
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

  // Wypisz wynik w Monitorze Portu Szeregowego lub w PuTTY
  Serial.print("Wartość z czujnika: ");
  Serial.println(sensorValue);

  // Czekaj kilka sekund przed kolejnym pomiarem
  delay(50000); 
}