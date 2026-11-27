#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ==========================================
// CONFIGURACION DE PINES
// ==========================================

const int PIN_LM35 = 34;
const int PIN_LED = 19;
const int PIN_SDA = 21;
const int PIN_SCL = 22;

// ==========================================
// CONFIGURACION DEL SISTEMA
// ==========================================

const int N = 10;

const unsigned long TS = 100;
const unsigned long T_LCD = 500;

// Umbrales de alarma
const float TEMPERATURA_LIMITE = 40.0;

// Pantalla LCD con direccion confirmada
LiquidCrystal_I2C lcd(0x3F, 16, 2);

// ==========================================
// VARIABLES DEL FILTRO
// ==========================================

float muestras[N] = {0};
float suma = 0;

int indice = 0;
int cantidad = 0;

float temperaturaCruda = 0;
float temperaturaFiltrada = 0;

bool alarma = false;
bool lecturaValida = false;

// Control de tiempos
unsigned long ultimoMuestreo = 0;
unsigned long ultimaActualizacionLCD = 0;

// Caracter personalizado para grados Celsius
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

// ==========================================
// LECTURA DEL SENSOR LM35
// ==========================================

bool leerTemperatura() {
  int adc = analogRead(PIN_LM35);

  // Comprobar saturacion del ADC
  if (adc == 0 || adc == 4095) {
    return false;
  }

  int milivoltios = analogReadMilliVolts(PIN_LM35);

  // LM35: 10 mV por grado Celsius
  temperaturaCruda = milivoltios / 10.0f;

  return true;
}

// ==========================================
// FILTRO DE MEDIA MOVIL
// ==========================================

float aplicarFiltro(float temperatura) {
  suma -= muestras[indice];

  muestras[indice] = temperatura;

  suma += temperatura;

  indice = (indice + 1) % N;

  if (cantidad < N) {
    cantidad++;
  }

  return suma / cantidad;
}

// ==========================================
// ALARMA CON HISTERESIS
// ==========================================

void controlarAlarma() {
  alarma = temperaturaFiltrada > TEMPERATURA_LIMITE;

  digitalWrite(PIN_LED, alarma ? HIGH : LOW);
}

// ==========================================
// ACTUALIZACION DE LA PANTALLA LCD
// ==========================================

void actualizarLCD() {
  if (!lecturaValida) {
    lcd.setCursor(0, 0);
    lcd.print("Error sensor    ");

    lcd.setCursor(0, 1);
    lcd.print("Revisar LM35    ");

    return;
  }

  char texto[17];

  // Primera fila: temperatura filtrada
  snprintf(
    texto,
    sizeof(texto),
    "Temp: %5.1f",
    temperaturaFiltrada
  );

  lcd.setCursor(0, 0);
  lcd.print(texto);
  lcd.write((uint8_t)0);
  lcd.print("C   ");

  // Segunda fila: estado de la alarma
  lcd.setCursor(0, 1);

  if (alarma) {
    lcd.print("Alarma: SI      ");
  } else {
    lcd.print("Alarma: NO      ");
  }
}

// ==========================================
// COMUNICACION SERIAL
// ==========================================

void enviarDatosSerial() {
  Serial.print("T_cruda:");
  Serial.print(temperaturaCruda, 2);

  Serial.print(",T_filtrada:");
  Serial.println(temperaturaFiltrada, 2);
}

// ==========================================
// PROCESAMIENTO DE TEMPERATURA
// ==========================================

void procesarMuestra() {
  lecturaValida = leerTemperatura();

  if (!lecturaValida) {
    Serial.println("ERROR: ADC fuera de rango");
    return;
  }

  temperaturaFiltrada = aplicarFiltro(
    temperaturaCruda
  );

  controlarAlarma();
  enviarDatosSerial();
}

// ==========================================
// CONFIGURACION INICIAL
// ==========================================

void setup() {
  Serial.begin(115200);

  // Configurar LED
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);

  // Configurar ADC del ESP32
  pinMode(PIN_LM35, INPUT);
  analogReadResolution(12);
  analogSetAttenuation(ADC_0db);

  // Inicializar bus I2C
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(100000);

  // Inicializar pantalla LCD
  lcd.init();
  lcd.backlight();
  lcd.createChar(0, simboloGrado);

  // Mensaje inicial
  lcd.setCursor(0, 0);
  lcd.print("Monitor LM35    ");

  lcd.setCursor(0, 1);
  lcd.print("Iniciando...    ");

  delay(1000);

  // Primera lectura
  procesarMuestra();
  actualizarLCD();

  ultimoMuestreo = millis();
  ultimaActualizacionLCD = millis();
}

// ==========================================
// BUCLE PRINCIPAL
// ==========================================

void loop() {
  unsigned long ahora = millis();

  // Tomar una muestra cada 100 ms
  if (ahora - ultimoMuestreo >= TS) {
    ultimoMuestreo = ahora;

    procesarMuestra();
  }

  // Actualizar pantalla cada 500 ms
  if (ahora - ultimaActualizacionLCD >= T_LCD) {
    ultimaActualizacionLCD = ahora;

    actualizarLCD();
  }
}
