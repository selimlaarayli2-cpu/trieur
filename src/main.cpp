#include <Arduino.h>
#include <ESP32Encoder.h>

ESP32Encoder encoder;

#define PIN_ON  25
#define PIN_SGN 26
#define PIN_PWM 27
#define PIN_BP0 0     // bouton bleu  : tour horaire
#define PIN_BP1 2     // bouton rouge : tour anti-horaire
#define PIN_IR0 36
#define ENCODER_A 23
#define ENCODER_B 19

#define SEUIL_ENTREE 1800     // bras détecté en dessous
#define SEUIL_SORTIE 2200     // bras parti au-dessus
#define NB_POSITIONS 8
#define DUTY 1200             // vitesse (0..2047)
#define PAUSE_MS 1000

#define SGN_HORAIRE HIGH      // si le bras tourne dans le mauvais sens : LOW
#define SGN_ANTIHORAIRE LOW   // et mettre HIGH ici

enum Etat { INIT, ATTENTE, HORAIRE, ANTIHORAIRE, ERREUR };
Etat etat = INIT;

int phase = 0;                // sous-étapes de INIT
long comptesParTour = 0;      // mesuré automatiquement
int signe = 1;                // sens du codeur quand SGN = SGN_HORAIRE
int position = 1;
bool enPause = false;
unsigned long debutPause = 0;
unsigned long debutEtape = 0;

void moteurTourne(int sgn) {
  digitalWrite(PIN_SGN, sgn);
  ledcWrite(PIN_PWM, DUTY);
  digitalWrite(PIN_ON, HIGH);
}

void moteurStop() {
  digitalWrite(PIN_ON, LOW);
  ledcWrite(PIN_PWM, 0);
}

// s = sens du comptage souhaité (+1 ou -1). Renvoie true quand le tour est fini.
bool faireTour(int sgn, int s) {
  long cible = s * ((long)position * comptesParTour / NB_POSITIONS);

  if (!enPause) {
    moteurTourne(sgn);
    if (s * (encoder.getCount() - cible) >= 0) {        // position atteinte
      moteurStop();
      enPause = true;
      debutPause = millis();
      Serial.print("Position ");
      Serial.println(position);
    } else if (millis() - debutEtape > 10000) {         // sécurité
      moteurStop();
      Serial.println("Erreur : position non atteinte");
      return true;
    }
  } else if (millis() - debutPause >= PAUSE_MS) {       // 1 s écoulée
    enPause = false;
    position++;
    debutEtape = millis();
    if (position > NB_POSITIONS) return true;
  }
  return false;
}

void lancerTour(Etat e) {
  position = 1;
  enPause = false;
  debutEtape = millis();
  etat = e;
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_ON, OUTPUT);
  pinMode(PIN_SGN, OUTPUT);
  pinMode(PIN_BP0, INPUT_PULLUP);
  pinMode(PIN_BP1, INPUT_PULLUP);

  ledcAttach(PIN_PWM, 25000, 11);
  moteurStop();

  encoder.attachHalfQuad(ENCODER_A, ENCODER_B);
  encoder.setCount(0);
  debutEtape = millis();
}

void loop() {
  int ir0 = analogRead(PIN_IR0);

  switch (etat) {

    case INIT:   // 1 : position initiale + mesure d'un tour complet
      moteurTourne(SGN_HORAIRE);

      if (phase == 0 && ir0 < SEUIL_ENTREE) {          // 1er passage devant IR0
        encoder.setCount(0);
        phase = 1;
      }
      else if (phase == 1 && ir0 > SEUIL_SORTIE) {     // le bras a quitté le capteur
        phase = 2;
      }
      else if (phase == 2 && ir0 < SEUIL_ENTREE) {     // retour devant IR0 = 1 tour
        long c = encoder.getCount();
        moteurStop();
        signe = (c >= 0) ? 1 : -1;
        comptesParTour = labs(c);
        encoder.setCount(0);
        if (comptesParTour < 50) {
          Serial.println("Erreur : tour mesure trop court");
          etat = ERREUR;
        } else {
          Serial.print("Comptes par tour = ");
          Serial.println(comptesParTour);
          etat = ATTENTE;
        }
      }

      if (etat == INIT && millis() - debutEtape > 20000) {
        moteurStop();
        Serial.println("Erreur : IR0 ne detecte pas le bras");
        etat = ERREUR;
      }
      break;

    case ATTENTE:   // 2 : attendre un bouton
      if (digitalRead(PIN_BP0) == LOW) {
        Serial.println("Tour horaire");
        lancerTour(HORAIRE);
      } else if (digitalRead(PIN_BP1) == LOW) {
        Serial.println("Tour anti-horaire");
        lancerTour(ANTIHORAIRE);
      }
      break;

    case HORAIRE:   // 3 : un tour horaire, arrêt 1 s à chaque position
      if (faireTour(SGN_HORAIRE, signe)) {
        encoder.setCount(0);
        etat = ATTENTE;
      }
      break;

    case ANTIHORAIRE:   // 4 : un tour anti-horaire
      if (faireTour(SGN_ANTIHORAIRE, -signe)) {
        encoder.setCount(0);
        etat = ATTENTE;
      }
      break;

    case ERREUR:   // moteur arrêté, redémarrer la carte (EN)
      moteurStop();
      break;
  }
}