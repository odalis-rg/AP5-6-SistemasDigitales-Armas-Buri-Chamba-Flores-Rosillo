#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define PIN_LM35 34   // Conectado a lm35:OUT
#define PIN_LED  19   // Conectado a r1 -> led

LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Sensor LM35");
  delay(1000);
  lcd.clear();
}

void loop() {
  // Lectura analógica en ESP32 (ADC 12 bits: 0 - 4095, referencia 3.3V)
  int lecturaADC = analogRead(PIN_LM35);
  float voltaje = (lecturaADC / 4095.0) * 3.3;
  float temperatura = voltaje / 0.01; // El chip entrega 10 mV (0.01V) por °C

  // Mostrar en pantalla LCD
  lcd.setCursor(0, 0);
  lcd.print("Temp: ");
  lcd.print(temperatura, 1);
  lcd.print((char)223); // Símbolo de grados (°)
  lcd.print("C    ");

  // Encender LED de alerta si pasa de 30 °C (ajusta el umbral si lo necesitas)
  if (temperatura > 30.0) {
    digitalWrite(PIN_LED, HIGH);
    lcd.setCursor(0, 1);
    lcd.print("Alerta: Alta!   ");
  } else {
    digitalWrite(PIN_LED, LOW);
    lcd.setCursor(0, 1);
    lcd.print("Estado: Normal  ");
  }

  delay(500);
} 