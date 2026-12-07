#include <Arduino.h>
#include "rgb_lcd.h"

rgb_lcd lcd;
#define PIN_POT 33   
void setup() {
  // Initialise la liaison avec le terminal
  Serial.begin(115200);
  Serial.printf("Liaison serie OK");

  // Initialise l'écran LCD
  Wire1.setPins(15, 5);
  lcd.begin(16, 2, LCD_5x8DOTS, Wire1);
    lcd.setRGB(255,0,0); 
  lcd.printf("Potentiometre");

}

void loop() {
int val = analogRead(PIN_POT);

  Serial.print("POT = ");
  Serial.printf("%4d \n",val);

  lcd.setCursor(0, 1);
  lcd.printf("Valeur: %4d", val);   // %4d efface les anciens chiffres

  delay(200);
}
