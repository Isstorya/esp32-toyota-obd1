// Простой тест TFT дисплея V1.1
// Загрузите этот файл как src/main.cpp для теста
// Потом верните обратно оригинальный main.cpp

#include <Arduino.h>
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("=== TFT Display Test V1.1 ===");
  
  Serial.println("Initializing TFT...");
  tft.init();
  Serial.println("TFT init OK");
  
  Serial.println("Setting rotation...");
  tft.setRotation(0);
  
  Serial.println("Testing colors...");
  
  // Красный
  tft.fillScreen(TFT_RED);
  Serial.println("RED screen");
  delay(2000);
  
  // Зеленый
  tft.fillScreen(TFT_GREEN);
  Serial.println("GREEN screen");
  delay(2000);
  
  // Синий
  tft.fillScreen(TFT_BLUE);
  Serial.println("BLUE screen");
  delay(2000);
  
  // Белый
  tft.fillScreen(TFT_WHITE);
  Serial.println("WHITE screen");
  delay(2000);
  
  // Черный с текстом
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.setCursor(10, 40);
  tft.print("TFT OK!");
  tft.setCursor(10, 60);
  tft.print("V1.1");
  tft.setCursor(10, 80);
  tft.print("128x160");
  Serial.println("Test complete!");
  
  Serial.println("\n=== If you see colors, TFT works! ===");
  Serial.println("If still black, check wiring:");
  Serial.println("VCC -> 3.3V");
  Serial.println("GND -> GND");
  Serial.println("SCL -> GPIO18");
  Serial.println("SDA -> GPIO23");
  Serial.println("RES -> GPIO4");
  Serial.println("DC  -> GPIO2");
  Serial.println("CS  -> GPIO15");
}

void loop() {
  // Мигающий экран для подтверждения
  delay(1000);
  tft.fillRect(0, 100, 128, 20, TFT_RED);
  delay(500);
  tft.fillRect(0, 100, 128, 20, TFT_BLACK);
}
