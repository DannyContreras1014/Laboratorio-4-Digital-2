#include <Arduino.h>
#include <stdint.h>
#include <driver/ledc.h>

// =======================
// PINES
// =======================
// LEDs (como tu código que funciona)
#define PIN_LED_ROJO   18
#define PIN_LED_VERDE  19
#define PIN_LED_AZUL   21

// Botones LED (B3/B4) como tu código que funciona
#define PIN_BTN_COLOR   23   // B3: seleccion de modo (R->G->B->Servo)
#define PIN_BTN_BRILLO 25  // B4: cambia brillo en R/G/B

// Servo (como tu código que funciona) + dos botones NUEVOS para B1/B2
#define PIN_SERVO        5  // señal del servo
#define PIN_BTN_SERVO_R  32  // B1: servo derecha (incrementa posición)
#define PIN_BTN_SERVO_L  33  // B2: servo izquierda (decrementa posición)

// =======================
// PWM LEDs (5kHz, 8 bits) — igual a tu ejemplo
// =======================
#define FRECUENCIA_PWM   5000
#define BITS_RESOLUCION  8
#define CANAL_PWM_ROJO   1   // (muevo LEDs a 1/2/3 para dejar canal 0 al servo)
#define CANAL_PWM_VERDE  2
#define CANAL_PWM_AZUL   3

// Niveles de brillo (0..255). Puedes “exagerar” más si deseas
const int NIVELES_BRILLO[] = {0, 85, 128, 255};
const uint8_t N_NIVELES = sizeof(NIVELES_BRILLO)/sizeof(NIVELES_BRILLO[0]);

// Estados de brillo por color (índice al arreglo anterior)
uint8_t brilloIdx[3] = {0, 0, 0};

// =======================
// PWM SERVO (50Hz, 12 bits) — igual a tu ejemplo que sí mueve
// =======================
#define SERVO_CANAL   0
#define SERVO_FREQ    50
#define SERVO_RES     12

// positions[] calculado como: duty = (pulso/20ms) * (2^12-1)
// 0.5ms  -> 102 ; 1.0ms -> 205 ; 1.5ms -> 307 ; 2.0ms -> 410 ; 2.5ms -> 512
const uint32_t positions[5] = {102, 205, 307, 410, 512};
uint8_t currentPos = 2; // centro

// =======================
// MODOS Parte C
// =======================
enum : uint8_t { MODE_R=0, MODE_G=1, MODE_B=2, MODE_SERVO=3 };
uint8_t uiMode = MODE_R;

// =======================
// Estados de botones (flanco de bajada simple como tu ejemplo)
// =======================
bool prevBtnColor   = HIGH;
bool prevBtnBrillo  = HIGH;
bool prevBtnServoR  = HIGH;
bool prevBtnServoL  = HIGH;

// =======================
// SETUP
// =======================
void setup() {
  Serial.begin(115200);

  // Botones (pullup)
  pinMode(PIN_BTN_COLOR,   INPUT_PULLUP);
  pinMode(PIN_BTN_BRILLO,  INPUT_PULLUP);
  pinMode(PIN_BTN_SERVO_R, INPUT_PULLUP);
  pinMode(PIN_BTN_SERVO_L, INPUT_PULLUP);

  // PWM LEDs
  ledcSetup(CANAL_PWM_ROJO,  FRECUENCIA_PWM, BITS_RESOLUCION);
  ledcSetup(CANAL_PWM_VERDE, FRECUENCIA_PWM, BITS_RESOLUCION);
  ledcSetup(CANAL_PWM_AZUL,  FRECUENCIA_PWM, BITS_RESOLUCION);

  ledcAttachPin(PIN_LED_ROJO,  CANAL_PWM_ROJO);
  ledcAttachPin(PIN_LED_VERDE, CANAL_PWM_VERDE);
  ledcAttachPin(PIN_LED_AZUL,  CANAL_PWM_AZUL);

  // PWM SERVO (canal 0, como tu ejemplo que sí mueve)
  ledcSetup(SERVO_CANAL, SERVO_FREQ, SERVO_RES);
  ledcAttachPin(PIN_SERVO, SERVO_CANAL);
  ledcWrite(SERVO_CANAL, positions[currentPos]); // centro

  // Apaga LEDs al inicio
  ledcWrite(CANAL_PWM_ROJO,  0);
  ledcWrite(CANAL_PWM_VERDE, 0);
  ledcWrite(CANAL_PWM_AZUL,  0);
}

// =======================
// Helpers
// =======================
void applyRGBStored() {
  ledcWrite(CANAL_PWM_ROJO,  NIVELES_BRILLO[brilloIdx[0]]);
  ledcWrite(CANAL_PWM_VERDE, NIVELES_BRILLO[brilloIdx[1]]);
  ledcWrite(CANAL_PWM_AZUL,  NIVELES_BRILLO[brilloIdx[2]]);
}

void applyRGBFromServo(uint8_t pos) {
  // pos 0/4: apagado; 1: rojo; 2: verde; 3: azul
  switch (pos) {
    case 0: case 4:
      ledcWrite(CANAL_PWM_ROJO,  0);
      ledcWrite(CANAL_PWM_VERDE, 0);
      ledcWrite(CANAL_PWM_AZUL,  0);
      break;
    case 1:
      ledcWrite(CANAL_PWM_ROJO,  255);
      ledcWrite(CANAL_PWM_VERDE, 0);
      ledcWrite(CANAL_PWM_AZUL,  0);
      break;
    case 2:
      ledcWrite(CANAL_PWM_ROJO,  0);
      ledcWrite(CANAL_PWM_VERDE, 255);
      ledcWrite(CANAL_PWM_AZUL,  0);
      break;
    case 3:
      ledcWrite(CANAL_PWM_ROJO,  0);
      ledcWrite(CANAL_PWM_VERDE, 0);
      ledcWrite(CANAL_PWM_AZUL,  255);
      break;
  }
}

// =======================
// LOOP
// =======================
void loop() {
  // Lee botones
  bool bColor  = digitalRead(PIN_BTN_COLOR);
  bool bBrillo = digitalRead(PIN_BTN_BRILLO);
  bool bSR     = digitalRead(PIN_BTN_SERVO_R);
  bool bSL     = digitalRead(PIN_BTN_SERVO_L);

  // --- B3: seleccionar modo (flanco de bajada)
  if (prevBtnColor == HIGH && bColor == LOW) {
    uiMode = (uiMode + 1) % 4; // R->G->B->Servo->R...
    if (uiMode == MODE_SERVO) {
      // Mostrar color según posición actual del servo
      applyRGBFromServo(currentPos);
      Serial.println("Modo: SERVO");
    } else {
      // Volver a los brillos almacenados
      applyRGBStored();
      Serial.printf("Modo: %s\n", uiMode==MODE_R?"ROJO":uiMode==MODE_G?"VERDE":"AZUL");
    }
  }
  prevBtnColor = bColor;

  // --- B4: cambiar brillo (solo en R/G/B)
  if (prevBtnBrillo == HIGH && bBrillo == LOW) {
    if (uiMode <= MODE_B) {
      uint8_t colorIdx = uiMode;  // 0=R,1=G,2=B
      brilloIdx[colorIdx] = (brilloIdx[colorIdx] + 1) % N_NIVELES;
      applyRGBStored();
      Serial.printf("Brillo[%u] -> nivel %u\n", colorIdx, brilloIdx[colorIdx]);
    }
  }
  prevBtnBrillo = bBrillo;

  // --- B1/B2: mover servo (solo en modo SERVO)
  if (uiMode == MODE_SERVO) {
    // B1 derecha
    if (prevBtnServoR == HIGH && bSR == LOW) {
      if (currentPos < 4) {
        currentPos++;
        ledcWrite(SERVO_CANAL, positions[currentPos]);
        applyRGBFromServo(currentPos);
        Serial.printf("Servo -> pos %u\n", currentPos);
      }
    }
    prevBtnServoR = bSR;

    // B2 izquierda
    if (prevBtnServoL == HIGH && bSL == LOW) {
      if (currentPos > 0) {
        currentPos--;
        ledcWrite(SERVO_CANAL, positions[currentPos]);
        applyRGBFromServo(currentPos);
        Serial.printf("Servo -> pos %u\n", currentPos);
      }
    }
    prevBtnServoL = bSL;
  }

  delay(50); // sencillo para estabilidad de lectura
}
