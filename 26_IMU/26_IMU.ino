#include <Arduino.h>

/* ================= ADC CONFIG ================= */
#define ADC_BAT_PIN   1   // pin ADC baterai
#define ADC_NTC_PIN   0   // pin ADC NTC

/* ================= ADC FUNCTION ================= */

// Hitung tegangan baterai (divider 2M + 750k, Vref 3.0V)
float battVolt(uint16_t adc)
{
  return (adc * 3.0 / 4095.0) * ((2000000.0 + 750000.0) / 750000.0);
}

// Hitung suhu NTC (100k, Beta 3950)
float ntcTempC(uint16_t adc)
{
  if (adc == 0) adc = 1;

  float rNTC = 100000.0 * (4095.0 / adc - 1.0);

  float tempK = 1.0 / (
    (1.0 / 298.15) +
    (1.0 / 3950.0) * log(rNTC / 100000.0)
  );

  return tempK - 273.15;
}

/* ================= SETUP ================= */
void setup()
{
  Serial.begin(115200);
  analogReadResolution(12); // 0–4095
}

/* ================= LOOP ================= */
void loop()
{
  uint16_t adcBat = analogRead(ADC_BAT_PIN);
  uint16_t adcNTC = analogRead(ADC_NTC_PIN);

  float batt = battVolt(adcBat);
  float temp = ntcTempC(adcNTC);

  Serial.print("Battery: ");
  Serial.print(batt, 2);
  Serial.print(" V | Temp: ");
  Serial.print(temp, 2);
  Serial.println(" C");

  delay(1000);
}