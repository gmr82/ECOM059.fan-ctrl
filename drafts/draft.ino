#include <LiquidCrystal.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// Pinos
#define TACH_PIN 2
#define ONE_WIRE_BUS 8
#define PWM_PIN 9

// Inicializa LCD 1602A (RS, E, D4, D5, D6, D7)
LiquidCrystal lcd(12, 11, 4, 5, 6, 7);

// Inicializa barramento 1-Wire e sensor DS18B20
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

volatile uint16_t pulseCount = 0;
unsigned long lastUpdate = 0;
uint8_t currentDuty = 30; // Duty cycle inicial (%)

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
  lcd.print("Iniciando...");

  // 1. Configura sensor DS18B20 em modo não-bloqueante
  sensors.begin();
  sensors.setResolution(11); // 0.125 C de precisão (conversão rápida em ~375 ms)
  sensors.setWaitForConversion(false);
  sensors.requestTemperatures();

  // 2. Configura leitura de RPM (fio cinza) no Pino 2
  pinMode(TACH_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(TACH_PIN), countTachPulse, FALLING);

  // 3. Configura PWM de 25 kHz (fio marrom) no Pino 9 via Timer 1
  pinMode(PWM_PIN, OUTPUT);
  TCCR1A = _BV(COM1A1) | _BV(WGM11);
  TCCR1B = _BV(WGM13) | _BV(CS11); // Prescaler = 8
  ICR1 = 40;                         // 16 MHz / (2 * 8 * 40) = 25 kHz
  setFanSpeed(30);

  delay(500);
  lcd.clear();
}

void loop()
{
  // Atualiza leituras e tela a cada 1000 ms
  if (millis() - lastUpdate >= 1000)
  {
    // Lê temperatura pronta e já dispara próxima conversão
    float tempC = sensors.getTempCByIndex(0);
    sensors.requestTemperatures();

    // Calcula RPM (2 pulsos por volta em 1 segundo = pulsos * 30)
    noInterrupts();
    uint16_t pulses = pulseCount;
    pulseCount = 0;
    interrupts();
    uint32_t rpm = (uint32_t)pulses * 30;

    // Exemplo de curva automática simples (30°C -> 25% até 55°C -> 100%)
    if (tempC != DEVICE_DISCONNECTED_C)
    {
      if (tempC <= 30.0)
      {
        setFanSpeed(25);
      }
      else if (tempC >= 55.0)
      {
        setFanSpeed(100);
      }
      else
      {
        uint8_t autoDuty = 25 + (uint8_t)(((tempC - 30.0) / 25.0) * 75.0);
        setFanSpeed(autoDuty);
      }
    }
    else
    {
      setFanSpeed(100); // Fail-safe: velocidade máxima se o sensor desconectar
    }

    // Linha 1: Temperatura e Duty Cycle (ex: "Temp: 34.5C  38%")
    lcd.setCursor(0, 0);
    if (tempC == DEVICE_DISCONNECTED_C)
    {
      lcd.print("Erro Sensor     ");
    }
    else
    {
      lcd.print("T:");
      lcd.print(tempC, 1);
      lcd.print((char)223); // Símbolo de grau (°) na tabela HD44780
      lcd.print("C PWM:");
      lcd.print(currentDuty);
      lcd.print("%   ");
    }

    // Linha 2: Rotação em RPM (ex: "Fan: 2460 RPM   ")
    lcd.setCursor(0, 1);
    lcd.print("Fan: ");
    lcd.print(rpm);
    lcd.print(" RPM     ");

    lastUpdate = millis();
  }
}