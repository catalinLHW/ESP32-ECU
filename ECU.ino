#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_VL53L0X.h>
#include <DHT.h>

#define DHTPIN          23
#define DHTTYPE         DHT22 
#define PHOTODIODE_PIN  34
#define POT_PIN         35
#define RXD2            16
#define TXD2            17
#define BTN_STG         12
#define BTN_DRP         14
#define BTN_AVARII      27
#define BTN_FAZA_SCURTA 18
#define BTN_FAZA_LUNGA  19
#define BTN_FLASH       4
#define BTN_AUTO        5
#define BTN_CEATA       15

// --- DEFINTII ID CAN ---
#define ID_FAR_STANGA  0x10
#define ID_FAR_DREPT   0x01
#define ID_BROADCAST   0x11

// --- DEFINITII CALIBRARE SENZORI ---
// Valori fotodioda
#define LIGHT_RAW_MIN    1500  // Valoarea la întuneric (deget pe senzor)
#define LIGHT_RAW_MAX    3850  // Valoarea la lumină maximă (bliț)

// Valori unghiuri Volan
#define STEER_ANGLE_MIN  -90
#define STEER_ANGLE_MAX   90

// --- VARIABILE STARE SEMNALIZARE ---
bool semnalStanga   = false;
bool semnalDreapta  = false;
bool avarii         = false;
bool fazaScurta     = false;
bool fazaLunga      = false;
bool modAuto        = false;
bool luminiCeata    = false;

bool aFostViratStanga   = false;
bool aFostViratDreapta  = false;

bool lastStateStg     = HIGH;
bool lastStateDrp     = HIGH;
bool lastStateAvarii  = HIGH;
bool lastStateScurta  = HIGH;
bool lastStateLunga   = HIGH;
bool lastStateFlash   = HIGH;
bool lastStateAuto    = HIGH;
bool lastStateCeata   = HIGH;

Adafruit_VL53L0X tofSensor = Adafruit_VL53L0X();
Adafruit_MPU6050 mpu;
DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200); // Acesta va fi portul de transmisie către al doilea ESP32
  Serial2.begin(115200, SERIAL_8N1, RXD2, TXD2);
  Wire.begin();
  analogReadResolution(12);
  dht.begin();

  pinMode(PHOTODIODE_PIN, INPUT);
  pinMode(POT_PIN, INPUT);
  pinMode(BTN_STG, INPUT_PULLUP);
  pinMode(BTN_DRP, INPUT_PULLUP);
  pinMode(BTN_AVARII, INPUT_PULLUP);
  pinMode(BTN_FAZA_SCURTA, INPUT_PULLUP);
  pinMode(BTN_FAZA_LUNGA, INPUT_PULLUP);
  pinMode(BTN_FLASH, INPUT_PULLUP);
  pinMode(BTN_AUTO, INPUT_PULLUP);
  pinMode(BTN_CEATA, INPUT_PULLUP);
  
  if (!tofSensor.begin()) { Serial.println("ToF Error"); while (1); }
  if (!mpu.begin()) { Serial.println("MPU Error"); while (1); }

  Serial.println("Sistem ECU Online.");
}

// --- LOGICA BUTOANE SI VOLAN ---
void updateLightsLogic(int steer) {
  bool currStg = digitalRead(BTN_STG);
  bool currDrp = digitalRead(BTN_DRP);
  bool currAva = digitalRead(BTN_AVARII);
  bool currScurta = digitalRead(BTN_FAZA_SCURTA);
  bool currLunga = digitalRead(BTN_FAZA_LUNGA);
  bool currFlash  = digitalRead(BTN_FLASH);
  bool currAuto   = digitalRead(BTN_AUTO);
  bool currCeata  = digitalRead(BTN_CEATA);

  // Buton Stanga (Toggle)
  if (currStg == LOW && lastStateStg == HIGH) {
    semnalStanga = !semnalStanga;
    semnalDreapta = false;
    aFostViratStanga = false;
    delay(50); 
  }
  lastStateStg = currStg;

  // Buton Dreapta (Toggle)
  if (currDrp == LOW && lastStateDrp == HIGH) {
    semnalDreapta = !semnalDreapta;
    semnalStanga = false;
    aFostViratDreapta = false;
    delay(50);
  }
  lastStateDrp = currDrp;

  // Buton Avarii (Toggle)
  if (currAva == LOW && lastStateAvarii == HIGH) {
    avarii = !avarii;
    delay(50);
  }
  lastStateAvarii = currAva;

  // OPRIRE AUTOMATA VOLAN
  if (!avarii) {
    if (semnalDreapta) {
      if (steer < -30) aFostViratStanga = true;
      if (aFostViratStanga && steer > -10) {
        semnalDreapta = false;
        aFostViratStanga = false;
      }
    }
    if (semnalStanga) {
      if (steer > 30) aFostViratDreapta = true;
      if (aFostViratDreapta && steer < 10) {
        semnalStanga = false;
        aFostViratDreapta = false;
      }
    }
  }

  // Toggle Faza Scurta
  if (currScurta == LOW && lastStateScurta == HIGH) {
    fazaScurta = !fazaScurta;
    if(fazaScurta) modAuto = false; // Dezactivăm auto dacă acționăm manual
    delay(50);
  }
  lastStateScurta = currScurta;

  // Toggle Faza Lunga
  if (currLunga == LOW && lastStateLunga == HIGH) {
    fazaLunga = !fazaLunga;
    delay(50);
  }
  lastStateLunga = currLunga;

  // Toggle Auto
  if (currAuto == LOW && lastStateAuto == HIGH) {
    modAuto = !modAuto;
    delay(50);
  }
  lastStateAuto = currAuto;

  // Toggle Ceata
  if (currCeata == LOW && lastStateCeata == HIGH) {
    luminiCeata = !luminiCeata;
    delay(50);
  }
  lastStateCeata = currCeata;

  // Flash 
  bool flashActiv = (currFlash == LOW); 

}

// --- FUNCȚII COLECTARE DATE ---

int getSteering() {
  int val = analogRead(POT_PIN);

  Serial.println("Steering angle: ");
  Serial.println(map(val, 0, 4095, STEER_ANGLE_MIN, STEER_ANGLE_MAX));

  return map(val, 0, 4095, STEER_ANGLE_MIN, STEER_ANGLE_MAX);
}

int getPitch() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  float pitch_rad = atan2(a.acceleration.x, a.acceleration.z);

  Serial.println("Inclination sensor: ");
  Serial.println((int)(pitch_rad * 180.0 / PI));

  return (int)(pitch_rad * 180.0 / PI);
}

int getDistance() {
  VL53L0X_RangingMeasurementData_t measure;
  tofSensor.rangingTest(&measure, false);

  Serial.println("Distance in mm: ");
  Serial.println((measure.RangeStatus != 4) ? measure.RangeMilliMeter : 999);

  return (measure.RangeStatus != 4) ? measure.RangeMilliMeter : 999;
}

int getLight() {
  int raw = analogRead(PHOTODIODE_PIN);
  int procent = map(raw, LIGHT_RAW_MIN, LIGHT_RAW_MAX, 0, 100);

  Serial.println("Light: ");
  Serial.println(procent);

  return constrain(procent, 0, 100);
}

int getHumidity() {
  float h = dht.readHumidity();

  Serial.println("Humidity: ");
  Serial.println(h);
  return (isnan(h)) ? 0 : (int)h;
}

// TRIMITERE DATE
void sendData(byte id) {
  // Colectăm datele
  int s = getSteering();
  int p = getPitch();
  int d = getDistance();
  int l = getLight();
  int h = getHumidity();

  updateLightsLogic(s);

  // Determinam modul de lumina: 0=Nimic, 1=Stanga, 2=Dreapta, 3=Avarii
  int modLumina = 0;
  if (avarii) modLumina = 3;
  else if (semnalStanga) modLumina = 1;
  else if (semnalDreapta) modLumina = 2;

  bool fazaScurtaFinal = fazaScurta;
  bool fazaLungaFinal = fazaLunga;
  bool ceataFinal = luminiCeata;

  if (modAuto) {
    // 1. Faza Scurtă: se aprinde la întuneric (<30), se stinge la lumină (>=30)
    if (l < 30) {
      fazaScurtaFinal = true;
    } else {
      fazaScurtaFinal = false;
    }

    // 2. Faza Lungă: condiție dublă (Noapte ȘI drum liber)
    // Se stinge dacă e zi SAU dacă apare un obstacol (<500)
    if (fazaScurtaFinal == true && d > 500) {
      fazaLungaFinal = true;
    } else {
      fazaLungaFinal = false;
    }

    // 3. Ceață: se aprinde la umiditate mare (>70), se stinge când scade (<=70)
    if (h > 70) {
      ceataFinal = true;
    } else {
      ceataFinal = false;
    }
  }
  
  // Flash: Faza lungă se aprinde dacă e activ butonul de fază lungă SAU dacă se dă flash
  if (digitalRead(BTN_FLASH) == LOW) fazaLungaFinal = true;

  // Formăm cadrul "CAN-UART"
  Serial2.print("#");
  Serial2.print(id);
  Serial2.print("|");
  Serial2.print(s);               Serial2.print("|");
  Serial2.print(p);               Serial2.print("|");
  Serial2.print(d);               Serial2.print("|");
  Serial2.print(l);               Serial2.print("|");
  Serial2.print(h);               Serial2.print("|");
  Serial2.print(modLumina);       Serial2.print("|");
  Serial2.print(fazaScurtaFinal); Serial2.print("|");
  Serial2.print(fazaLungaFinal);  Serial2.print("|");
  Serial2.print(ceataFinal);
  Serial2.println("!");
}

void loop() {
  sendData(ID_BROADCAST);

  Serial.println("");

  delay(50); 
}
