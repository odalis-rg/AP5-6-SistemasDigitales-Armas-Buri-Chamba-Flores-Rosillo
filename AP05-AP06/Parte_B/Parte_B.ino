
#include <Wire.h>

const int SDA_PIN = 21;
const int SCL_PIN = 22;

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
}

void loop() {
  int dispositivos = 0;

  Serial.println("Buscando dispositivos I2C...");

  for (int direccion = 1; direccion <= 126; direccion++) {
    Wire.beginTransmission(direccion);

    byte error = Wire.endTransmission();

    if (error == 0) {
      Serial.print("Dispositivo encontrado: 0x");

      if (direccion < 16) {
        Serial.print("0");
      }

      Serial.println(direccion, HEX);
      dispositivos++;
    }
  }

  if (dispositivos == 0) {
    Serial.println("No se encontraron dispositivos.");
  } else {
    Serial.print("Total de dispositivos: ");
    Serial.println(dispositivos);
  }

  Serial.println("------------------------");

  delay(5000);
}
