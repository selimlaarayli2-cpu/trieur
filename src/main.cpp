#include <Arduino.h>
#include <ESP32Encoder.h>

ESP32Encoder encoder;

#define PIN_ON  25
#define PIN_SGN 26
#define PIN_PWM 27
#define PIN_BP1 2     // bouton rouge : sens 1
#define PIN_BP2 12    // bouton vert  : sens 2
#define PIN_POT 33
#define ENCODER_A 23
#define ENCODER_B 19

void setup() {
  Serial.begin(115200);

  pinMode(PIN_ON, OUTPUT);
  pinMode(PIN_SGN, OUTPUT);
  digitalWrite(PIN_ON, LOW);          // désactivé au démarrage
  digitalWrite(PIN_SGN, LOW);

  pinMode(PIN_BP1, INPUT_PULLUP);
  pinMode(PIN_BP2, INPUT_PULLUP);

  ledcAttach(PIN_PWM, 25000, 11);
  ledcWrite(PIN_PWM, 0);

  encoder.attachHalfQuad ( ENCODER_A, ENCODER_B );
  encoder.setCount ( 0 );
}

void loop() {
  int rapportcycl = analogRead(PIN_POT) / 2;   // 0..4095 -> 0..2047
  ledcWrite(PIN_PWM, rapportcycl);

  if (digitalRead(PIN_BP1) == LOW) {
    digitalWrite(PIN_SGN, HIGH);        // sens 1
    digitalWrite(PIN_ON, HIGH);         // hacheur actif
  }
   else if (digitalRead(PIN_BP2) == LOW) {
    digitalWrite(PIN_SGN, LOW);         // sens 2
    digitalWrite(PIN_ON, HIGH);
  } else {
    digitalWrite(PIN_ON, LOW);          // aucun bouton : hacheur désactivé
  }

  Serial.println(rapportcycl);
  delay(100);
  long newPosition = encoder.getCount() ;
  Serial.println(newPosition);
}