/*
 * Project: 25 kHz PWM Fan Controller (Foxconn 12V) + DS18B20 + 16x2 LCD
 * Author: gmr82
 * Board: Arduino Uno (ATmega328P)
 * Pinout:
 *   - PWM 25 kHz: Pino 9 (Timer 1)
 *   - TACH / RPM: Pino 2 (INPUT_PULLUP, FALLING interrupt)
 *   - DS18B20 DAT: Pino 4 (4.7 kΩ pull-up p/ 5V)
 *   - LCD 1602A: RS=A4, E=A5, D4=A0, D5=A1, D6=A2, D7=A3  (modo 4 bits)
 * Notes  : GND comum entre fonte (12 V) e Arduino (5V); ~7kΩ entre pino V0 do LCD e GND.
*/

#include <LiquidCrystal.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// pinos
#define PWM_PIN 9
#define TACH_PIN 2
#define ONE_WIRE_BUS 4

// inicializa LCD 1602A nos pinos analogicos
LiquidCrystal lcd(A4, A5, A0, A1, A2, A3);  // RS, E, D4, D5, D6, D7

// inicializa barramento 1-Wire e sensor DS18B20
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

volatile uint16_t pulseCount = 0;
unsigned long lastUpdate = 0;
uint8_t currentDuty = 100; // duty cycle inicial (%)

// parâmetros da curva térmica (31.0 °C -> 0% até 73.0 °C -> 100%)
constexpr float TEMP_MIN_C = 31.0f;
constexpr float TEMP_MAX_C = 73.0f;
constexpr float TEMP_HYST_C = 2.0f; // Histerese para evitar liga/desliga na borda inferior
constexpr uint8_t DUTY_MIN = 0;
constexpr uint8_t DUTY_MAX = 100;

uint8_t computeFanDuty(float tempC, uint8_t prevDuty)
{
  if (tempC >= TEMP_MAX_C) {
    return DUTY_MAX;
  }

  // histerese na base: se já estava desligada (0%), exige passar de TEMP_MIN_C;
  // se já estava girando, só desliga ao cair abaixo de (TEMP_MIN_C - TEMP_HYST_C)
  float turnOnTemp = (prevDuty == DUTY_MIN) ? TEMP_MIN_C : (TEMP_MIN_C - TEMP_HYST_C);
  if (tempC <= turnOnTemp)
  {
    return DUTY_MIN;
  }

  float ratio = (tempC - TEMP_MIN_C) / (TEMP_MAX_C - TEMP_MIN_C);
  if (ratio < 0.0f) ratio = 0.0f;
  if (ratio > 1.0f) ratio = 1.0f;

  float dutyFloat = DUTY_MIN + ratio * (DUTY_MAX - DUTY_MIN);
  return static_cast<uint8_t>(dutyFloat + 0.5f);
}

void countTachPulse()
{
  pulseCount++;
}

void setFanSpeed(uint8_t percent)
{
  if (percent > 100) percent = 100;
  currentDuty = percent;
  OCR1A = (percent * 40) / 100;
}

void setup()
{
  lcd.begin(16, 2);
  lcd.setCursor(0, 0);
  lcd.print("Iniciando...    ");

  lcd.setCursor(0, 1);
  lcd.print("... Configurando");

  // configura sensor DS18B20 em modo não-bloqueante
  sensors.begin();
  sensors.setResolution(11); // 0.125 C de precisão (conversão rápida em ~375 ms)
  sensors.setWaitForConversion(false);
  sensors.requestTemperatures();

  // configura leitura de RPM no pino 2
  pinMode(TACH_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(TACH_PIN), countTachPulse, FALLING);

  // configura PWM de 25 kHz no pino 9 via Timer 1
  pinMode(PWM_PIN, OUTPUT);
  TCCR1A = _BV(COM1A1) | _BV(WGM11);
  TCCR1B = _BV(WGM13) | _BV(CS11);    // prescaler = 8
  ICR1 = 40;                          // 16 MHz / (2 * 8 * 40) = 25 kHz
  setFanSpeed(0);

  delay(3000);
  lcd.clear();
}

void loop()
{
  // atualiza leituras e tela a cada 500 ms
  if (millis() - lastUpdate >= 500)
  {
    // lê temperatura pronta e já dispara próxima conversão
    float tempC = sensors.getTempCByIndex(0);
    sensors.requestTemperatures();

    // calcula RPM (2 pulsos por volta em 0,5 segundo = pulsos * 60)
    noInterrupts();
    uint16_t pulses = pulseCount;   // guarda o valor em pulses e e zera o acumulador
    pulseCount = 0;
    interrupts();
    uint32_t rpm = (uint32_t) pulses * 60;
    
    if (tempC != DEVICE_DISCONNECTED_C)
    {
      setFanSpeed(computeFanDuty(tempC, currentDuty));
    }
    else
    {
      setFanSpeed(100); // fail-safe: velocidade máxima se o sensor desconectar
    }

    // linha 1: Temperatura e Duty Cycle (ex: "Temp: 34.5C  38%")
    lcd.setCursor(0, 0);
    if (tempC == DEVICE_DISCONNECTED_C)
    {
      lcd.print("Erro no sensor! ");
    }
    else
    {
      lcd.print("T:");
      lcd.print(tempC, 1);
      lcd.print((char)223); // (°) na tabela HD44780
      lcd.print("C PWM:");
      lcd.print(currentDuty);
      lcd.print("%   ");
    }

    // linha 2: Rotação em RPM (ex: "Fan: 2460 RPM")
    lcd.setCursor(0, 1);
    lcd.print("Fan: ");
    lcd.print(rpm);
    lcd.print(" RPM    ");

    lastUpdate = millis();
  }
}