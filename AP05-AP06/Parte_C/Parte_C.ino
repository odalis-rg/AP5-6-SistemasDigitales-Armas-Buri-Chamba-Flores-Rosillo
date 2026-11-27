
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Pines
const int PIN_LM35 = 34;
const int PIN_LED = 19;
const int SDA_PIN = 21;
const int SCL_PIN = 22;

// Configuracion del filtro
const int N = 10;
const unsigned long TS = 100;
const unsigned long T_LCD = 500;

// Umbrales de histeresis
const float T_ON = 28.0;
const float T_OFF = 26.0;

// Pantalla LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Bufer circular
float muestras[N] = {0};
float suma = 0;

int indice = 0;
int cantidad = 0;

// Variables de temperatura
float temperaturaCruda = 0;
float temperaturaFiltrada = 0;

bool alarma = false;

// Control de tiempos
unsigned long ultimoMuestreo = 0;
unsigned long ultimaActualizacionLCD = 0;

// Caracter personalizado para grados
byte simboloGrado[8] = {
  0b00110,
  0b01001,
  0b01001,
  0b00110,
  0b00000,
  0b00000,
  0b00000,
  0b00000
};

void leerTemperatura() {
  float milivoltios = analogReadMilliVolts(PIN_LM35);

  temperaturaCruda = milivoltios / 10.0;
}

void aplicarFiltro() {
  suma -= muestras[indice];

  muestras[indice] = temperaturaCruda;

  suma += muestras[indice];

  indice = (indice + 1) % N;

  if (cantidad < N) {
    cantidad++;
  }

  temperaturaFiltrada = suma / cantidad;
}

void controlarAlarma() {
  if (!alarma && temperaturaFiltrada >= T_ON) {
    alarma = true;
  }
  else if (alarma && temperaturaFiltrada <= T_OFF) {
    alarma = false;
  }

  digitalWrite(PIN_LED, alarma ? HIGH : LOW);
}

void actualizarLCD() {
  char texto[17];

  // Primera fila: temperatura
  lcd.setCursor(0, 0);

  snprintf(
    texto,
    sizeof(texto),
    "Temp: %5.1f",
    temperaturaFiltrada
  );

  lcd.print(texto);
  lcd.write((uint8_t)0);
  lcd.print("C    ");

  // Segunda fila: estado de la alarma
  lcd.setCursor(0, 1);

  if (alarma) {
    lcd.print("Alarma: SI      ");
  } else {
    lcd.print("Alarma: NO      ");
  }
}

void enviarDatosSerial() {
  Serial.print("T_cruda:");
  Serial.print(temperaturaCruda, 2);

  Serial.print(",T_filtrada:");
  Serial.println(temperaturaFiltrada, 2);
}

void setup() {
  Serial.begin(115200);

  // Configuracion ADC
  analogReadResolution(12);
  analogSetAttenuation(ADC_0db);

  // Configuracion LED
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  // Inicializacion I2C y LCD
  Wire.begin(SDA_PIN, SCL_PIN);

  lcd.init();
  lcd.backlight();

  lcd.createChar(0, simboloGrado);

  lcd.setCursor(0, 0);
  lcd.print("Monitor LM35");

  lcd.setCursor(0, 1);
  lcd.print("Iniciando...");
}

void loop() {
  unsigned long ahora = millis();

  // Muestreo cada 100 ms
  if (ahora - ultimoMuestreo >= TS) {
    ultimoMuestreo = ahora;

    leerTemperatura();
    aplicarFiltro();
    controlarAlarma();
    enviarDatosSerial();
  }

  // Actualizacion LCD cada 500 ms
  if (ahora - ultimaActualizacionLCD >= T_LCD) {
    ultimaActualizacionLCD = ahora;

    actualizarLCD();
  }
}
