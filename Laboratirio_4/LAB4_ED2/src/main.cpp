#include <Arduino.h>
#include <driver/ledc.h>

// =======================
// CONFIGURACION
// =======================
// LEDs (uno por color). 
#define PIN_LED_R 18
#define PIN_LED_G 19
#define PIN_LED_B 21

// Botones (B3 = seleccionar color, B4 = cambiar brillo)
#define PIN_BTN_SEL 23  // B3
#define PIN_BTN_BRI 25  // B4

// =======================
// PWM (LEDC) CONFIG
// =======================
// Usa una frecuencia alta para evitar parpadeo visible
static const uint32_t PWM_FREQ = 5000;   // Hz
static const uint8_t  PWM_RES  = 10;     // bits (0..1023)
static const uint16_t PWM_MAX  = (1 << PWM_RES) - 1;

// Asignamos 3 canales independientes para R, G, B
static const uint8_t CH_R = 0;
static const uint8_t CH_G = 1;
static const uint8_t CH_B = 2;

// =======================
// BRILLOS DISCRETOS
// =======================
// 5 niveles 
 #define PWM_MAX 1230
uint16_t nivelesDuty[] = {
  0,                        // 0%  (apagado)
  (uint16_t)(PWM_MAX * 0.25), // 25%
  (uint16_t)(PWM_MAX * 0.50), // 50%
  (uint16_t)(PWM_MAX * 0.75), // 75%
                   // 100%
};
const uint8_t N_NIVELES = sizeof(nivelesDuty)/sizeof(nivelesDuty[0]);

// Estado
uint8_t colorSel = 0;    // 0=Rojo, 1=Verde, 2=Azul (cambia con B3)
uint8_t idxBrillo[3] = {0, 0, 0};  // nivel por color

// Antirrebote
unsigned long tLastSel = 0;
unsigned long tLastBri = 0;
const unsigned long DEBOUNCE_MS = 60;

// Si tu LED RGB es de ánodo común, pon esto en true para invertir el duty.
const bool LED_RGB_ANODO_COMUN = false;

// -----------------------
// Helpers
// -----------------------
void applyPWM(uint8_t ch, uint16_t duty) {
  if (LED_RGB_ANODO_COMUN) duty = PWM_MAX - duty;
  ledcWrite(ch, duty);
}

void setColorDuty(uint16_t dR, uint16_t dG, uint16_t dB) {
  applyPWM(CH_R, dR);
  applyPWM(CH_G, dG);
  applyPWM(CH_B, dB);
}

void refreshSelectedColor() {
  // Aplica el brillo actual de cada color
  applyPWM(CH_R, nivelesDuty[idxBrillo[0]]);
  applyPWM(CH_G, nivelesDuty[idxBrillo[1]]);
  applyPWM(CH_B, nivelesDuty[idxBrillo[2]]);
}

// Devuelve true si el botón está presionado (usamos INPUT_PULLUP)
bool btnPressed(uint8_t pin) {
  return digitalRead(pin) == LOW;
}

void setupPWM() {
  // Configurar 3 canales
  ledcSetup(CH_R, PWM_FREQ, PWM_RES);
  ledcSetup(CH_G, PWM_FREQ, PWM_RES);
  ledcSetup(CH_B, PWM_FREQ, PWM_RES);

  // Asociar pines a los canales
  ledcAttachPin(PIN_LED_R, CH_R);
  ledcAttachPin(PIN_LED_G, CH_G);
  ledcAttachPin(PIN_LED_B, CH_B);

  // Iniciar en apagado
  setColorDuty(0, 0, 0);
}

void setup() {
  // Botones con pull-up interno (lleva el otro extremo del botón a GND)
  pinMode(PIN_BTN_SEL, INPUT_PULLUP);
  pinMode(PIN_BTN_BRI, INPUT_PULLUP);

  setupPWM();
}

// Estado estable previo de cada botón (true = HIGH = no presionado con pull-up)
bool b3Stable = true;
bool b4Stable = true;

// Última marca de tiempo en que cambió el estado estable
unsigned long b3LastChange = 0;
unsigned long b4LastChange = 0;


// Devuelve true UNA vez cuando hay un click real (flanco HIGH->LOW debounced)
bool debouncedClick(uint8_t pin, bool &stableState, unsigned long &tLastChange) {
  bool raw = digitalRead(pin);          // true=HIGH, false=LOW (con INPUT_PULLUP)
  unsigned long now = millis();

  // ¿Cambió el estado crudo respecto al estable?
  if (raw != stableState) {
    // ¿Pasó el tiempo de antirrebote?
    if (now - tLastChange >= DEBOUNCE_MS) {
      // Acepta el nuevo estado como estable
      stableState = raw;
      tLastChange = now;

      // Detecta flanco de bajada (HIGH->LOW) = botón presionado
      if (stableState == LOW) return true;
    }
    // Si no pasó el tiempo, no hacemos nada aún
  } else {
    // No cambió: actualiza reloj para futuros cambios
    tLastChange = now; // mantiene fresca la referencia
  }

  return false;
}


void loop() {
  // --- B3: seleccionar color (un avance por click real)
  if (debouncedClick(PIN_BTN_SEL, b3Stable, b3LastChange)) {
    colorSel = (colorSel + 1) % 3;

    // feedback: parpadeo rápido del color seleccionado
    uint16_t prev = nivelesDuty[idxBrillo[colorSel]];
    applyPWM(colorSel == 0 ? CH_R : (colorSel == 1 ? CH_G : CH_B), PWM_MAX);
    delay(60);
    applyPWM(colorSel == 0 ? CH_R : (colorSel == 1 ? CH_G : CH_B), prev);
  }

  // --- B4: cambiar brillo (un incremento por click real)
  if (debouncedClick(PIN_BTN_BRI, b4Stable, b4LastChange)) {
    idxBrillo[colorSel] = (idxBrillo[colorSel] + 1) % N_NIVELES;
    refreshSelectedColor();
  }

}
