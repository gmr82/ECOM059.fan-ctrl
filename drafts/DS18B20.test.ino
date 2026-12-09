/*
 * File: DS18B20.test.ino
 * Author: gmr82
 * Board: Arduino Uno (ATmega328P)
 * Pinout:
 *   - DS18B20 VCC: Pino 13 (5V)
 *   - DS18B20 DAT: Pino 12 (4.7 kΩ pull-up p/ 5V)
*/

#include <OneWire.h>
#include <DallasTemperature.h>

#define VCC_PIN 11
#define ONE_WIRE_BUS 12

OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

unsigned long lastRead = 0;

void setup() {
  Serial.begin(115200);
  sensors.begin();
  
  pinMode(VCC_PIN, OUTPUT);
  digitalWrite(VCC_PIN, HIGH); // alimenta o DS18B20 em ~5 V pelo pino 13
  
  sensors.setResolution(12); // precisão máxima de 0.0625 °C no teste

  Serial.println("=== Teste isolado DS18B20 (Pino 12) ===");

  Serial.print("Sensores encontrados no barramento: ");
  Serial.println(sensors.getDeviceCount());
}

void loop() {
  if (millis() - lastRead >= 1000)
  {
    lastRead = millis();

    sensors.requestTemperatures();
    float tempC = sensors.getTempCByIndex(0);

    if (tempC == DEVICE_DISCONNECTED_C)
    {
      Serial.println("ERRO: Sensor desconectado ou sem pull-up de 4,7 kΩ (-127.0 C).");
      Serial.println("Confira: VDD -> 5V | GND -> GND | DQ -> Pino 12 + 4,7 kΩ para 5V.");
    }
    else
    {
      Serial.print("Temperatura: ");
      Serial.print(tempC, 2);
      Serial.println(" °C");
    }
  }
}