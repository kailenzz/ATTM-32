#pragma once

#include <TFT_eSPI.h>
#include "config.h"

extern TFT_eSPI tft;

void showSplashScreen() {
  tft.setRotation(TFT_ROTATION); //orientacion de la pantalla
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE);

 

  tft.setTextSize(1);
  tft.setCursor(20, 80);
  tft.print("Prototipo de Ingenieria");
  tft.setCursor(20, 100);
  tft.print("(c) 2026 KailenZ");

  tft.setTextColor(TFT_RED);
  tft.setCursor(20, 120);
  tft.print("USO NO COMERCIAL");

  delay(3000);
  tft.fillScreen(TFT_BLACK);
}

