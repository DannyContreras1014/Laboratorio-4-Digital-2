#include <Arduino.h>
#include <stdint.h>
#include <driver/ledc.h>


// Definiciones de pines para los LEDs y botones
#define PIN_LED_ROJO   18
#define PIN_LED_VERDE  19
#define PIN_LED_AZUL   21

#define PIN_BTN_COLOR  23
#define PIN_BTN_BRILLO 25


// Canales PWM
#define CANAL_PWM_ROJO   0
#define CANAL_PWM_VERDE  1
#define CANAL_PWM_AZUL   2


// Configuración del PWM
#define FRECUENCIA_PWM 5000
#define BITS_RESOLUCION 8


// Niveles de brillo predefinidos (de 0 a 255)
const int NIVELES_BRILLO[] = {0, 85, 128, 255};


// Variables de estado
int brilloActual[3] = {0, 0, 0}; // Almacena el índice del nivel de brillo para cada color
int colorActual = 0; // 0: rojo, 1: verde, 2: azul


// Estados de los botones para detectar flancos de bajada
bool btnColorAnterior = HIGH;
bool btnBrilloAnterior = HIGH;


void setup() {
  // Configuración de los pines de los botones
  pinMode(PIN_BTN_COLOR, INPUT_PULLUP);
  pinMode(PIN_BTN_BRILLO, INPUT_PULLUP);


  // Configuración de los canales PWM
  ledcSetup(CANAL_PWM_ROJO, FRECUENCIA_PWM, BITS_RESOLUCION);
  ledcSetup(CANAL_PWM_VERDE, FRECUENCIA_PWM, BITS_RESOLUCION);
  ledcSetup(CANAL_PWM_AZUL, FRECUENCIA_PWM, BITS_RESOLUCION);


  // Asignación de los canales PWM a los pines de los LEDs
  ledcAttachPin(PIN_LED_ROJO, CANAL_PWM_ROJO);
  ledcAttachPin(PIN_LED_VERDE, CANAL_PWM_VERDE);
  ledcAttachPin(PIN_LED_AZUL, CANAL_PWM_AZUL);
}


void loop() {
  // Lectura de los botones
  bool btnColorActual = digitalRead(PIN_BTN_COLOR);
  bool btnBrilloActual = digitalRead(PIN_BTN_BRILLO);


  // Detección de flanco de bajada para el botón de color
  if (btnColorAnterior == HIGH && btnColorActual == LOW) {
    colorActual = (colorActual + 1) % 3; 
  }
  btnColorAnterior = btnColorActual;


  
  if (btnBrilloAnterior == HIGH && btnBrilloActual == LOW) {

    brilloActual[colorActual] = (brilloActual[colorActual] + 1) % (sizeof(NIVELES_BRILLO) / sizeof(NIVELES_BRILLO[0]));
  }
  btnBrilloAnterior = btnBrilloActual;


  // Actualiza los valores PWM de los LEDs
  ledcWrite(CANAL_PWM_ROJO, NIVELES_BRILLO[brilloActual[0]]);
  ledcWrite(CANAL_PWM_VERDE, NIVELES_BRILLO[brilloActual[1]]);
  ledcWrite(CANAL_PWM_AZUL, NIVELES_BRILLO[brilloActual[2]]);


  delay(50);
}


//Servo

#include <Arduino.h>
#include <stdint.h>
#include <driver/ledc.h>

#define Sr 5          // Pin del servomotor
#define BTN1 33       // Botón para mover a la derecha
#define BTN2 32       // Botón para mover a la izquierda

#define pwmChannel 0   // Canal PWM
#define freqPWM 50     // Frecuencia PWM (50Hz para servos)
#define resPWM 12      // Resolución (12 bits)

// Valores de duty cycle para las 5 posiciones 
const uint32_t positions[5] = {
  102,   // 0° 102 (0.5ms) - Extremo izquierdo
  205,   // 45° 205(1.0ms)
  307,   // 90° 307(1.5ms) - Posición central
  410,   // 135° 410(2.0ms)
  512    // 180° 512(2.5ms) - Extremo derecho
};

uint8_t currentPos = 2; // Posición inicial (centro - 90°)
bool btn1Pressed = false;
bool btn2Pressed = false;

void initPWM(void);
void moveToPosition(uint8_t position);

void setup() {
  Serial.begin(115200);
  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);
  initPWM();
  
  // Inicializar en posición central (90°)
  moveToPosition(currentPos);
  delay(50); // Tiempo para que el servo alcance la posición
}

void loop() {
  // Verificar botón 1 (derecha - aumentar posición)
  if(digitalRead(BTN1) == LOW) {
    if(!btn1Pressed) {
      btn1Pressed = true;
      if(currentPos < 4) { // Si no está en el extremo derecho
        currentPos++;
        moveToPosition(currentPos);
        Serial.print("Posición actual: ");
        Serial.println(currentPos);
      }
    }
  } else {
    btn1Pressed = false;
  }

  // Verificar botón 2 (izquierda - disminuir posición)
  if(digitalRead(BTN2) == LOW) {
    if(!btn2Pressed) {
      btn2Pressed = true;
      if(currentPos > 0) { // Si no está en el extremo izquierdo
        currentPos--;
        moveToPosition(currentPos);
        Serial.print("Posición actual: ");
        Serial.println(currentPos);
      }
    }
  } else {
    btn2Pressed = false;
  }

  delay(100); //  retardo para estabilidad
}

void initPWM(void) {
  ledcSetup(pwmChannel, freqPWM, resPWM);
  ledcAttachPin(Sr, pwmChannel);
  ledcWrite(pwmChannel, 0);
}

void moveToPosition(uint8_t position) {
  if(position >= 0 && position <= 4) {
    ledcWrite(pwmChannel, positions[position]);
    delay(100); // Tiempo para que el servo llegue a la posición
  }
}