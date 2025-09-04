#include <NeoPixelBus.h>

#define LED_PIN D1
#define TOTAL_LEDS 20 // Total LEDs on your strip
#define NUM_ACTIVE 5  // LEDs you want to control

NeoPixelBus<NeoGrbwFeature, NeoEsp8266BitBang400KbpsMethod> strip(TOTAL_LEDS, LED_PIN);

void setup()
{
    strip.Begin();
    strip.Show();
}

void loop()
{
    // First 3 LEDs Red, rest off
    for (int i = 0; i < TOTAL_LEDS; i++)
    {
        if (i < NUM_ACTIVE)
            strip.SetPixelColor(i, RgbwColor(255, 0, 0, 0));
        else
            strip.SetPixelColor(i, RgbwColor(0, 0, 0, 0));
    }
    strip.Show();
    delay(1000);

    // First 3 LEDs Green, rest off
    for (int i = 0; i < TOTAL_LEDS; i++)
    {
        if (i < NUM_ACTIVE)
            strip.SetPixelColor(i, RgbwColor(0, 255, 0, 0));
        else
            strip.SetPixelColor(i, RgbwColor(0, 0, 0, 0));
    }
    strip.Show();
    delay(1000);

    // First 3 LEDs Blue, rest off
    for (int i = 0; i < TOTAL_LEDS; i++)
    {
        if (i < NUM_ACTIVE)
            strip.SetPixelColor(i, RgbwColor(0, 0, 255, 0));
        else
            strip.SetPixelColor(i, RgbwColor(0, 0, 0, 0));
    }
    strip.Show();
    delay(1000);

    // First 3 LEDs White, rest off
    for (int i = 0; i < TOTAL_LEDS; i++)
    {
        if (i < NUM_ACTIVE)
            strip.SetPixelColor(i, RgbwColor(0, 0, 0, 255));
        else
            strip.SetPixelColor(i, RgbwColor(0, 0, 0, 0));
    }
    strip.Show();
    delay(1000);
}
