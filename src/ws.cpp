#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ArduinoJson.h>

#include <LittleFS.h>
#include <FastLED.h>

#define LED_PIN D1
#define MAX_LEDS 2500
CRGB leds[MAX_LEDS];
const char *ssid = "Galaxy S22";
const char *password = "12345678";
#define FLASH_CS D8
File uploadFile;

ESP8266WebServer server(80);

String receivedData = "";

struct Settings
{
  uint16_t width;
  uint16_t height;
  uint32_t time;
  uint8_t brightness;
  // char pattern;
} settings;

File frameFile;
unsigned long lastFrameTime = 0;
struct ColorMap
{
  char symbol;
  CRGB color;
};

ColorMap colorAlphabetMap[] = {
    {'A', CRGB::Black},        // Black
    {'B', CRGB::White},        // White
    {'C', CRGB::Red},          // Red
    {'D', CRGB::Green},        // Green
    {'E', CRGB::Blue},         // Blue
    {'F', CRGB::Yellow},       // Yellow
    {'G', CRGB::Cyan},         // Cyan
    {'H', CRGB::Magenta},      // Magenta
    {'I', CRGB::Orange},       // Orange
    {'J', CRGB::Purple},       // Purple
    {'K', CRGB::Pink},         // Pink
    {'L', CRGB(128, 128, 128)} // Gray
};
const int colorMapSize = sizeof(colorAlphabetMap) / sizeof(ColorMap);
CRGB symbolToColor(char c)
{
  for (int i = 0; i < colorMapSize; i++)
  {
    if (colorAlphabetMap[i].symbol == c)
      return colorAlphabetMap[i].color;
  }
  return CRGB::Black;
}

void initLEDMatrix()
{
  int totalLeds = settings.width * settings.height;
  if (totalLeds > MAX_LEDS)
    totalLeds = MAX_LEDS;

  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, totalLeds);
  FastLED.setBrightness(settings.brightness);
  Serial.printf("💡 LED Matrix initialized: %dx%d (%d LEDs)\n", settings.width, settings.height, totalLeds);

  if (LittleFS.exists("/frame"))
  {
    frameFile = LittleFS.open("/frame", "r");
  }
  else
  {
    Serial.println("⚠️ No /frame file found!");
  }
}
void saveSettings()
{
  File f = LittleFS.open("/settings.json", "w");
  if (!f)
  {
    Serial.println("❌ Failed to open settings file for writing");
    return;
  }

  JsonDocument doc;
  doc["width"] = settings.width;
  doc["height"] = settings.height;
  doc["time"] = settings.time;
  doc["brightness"] = settings.brightness;
  // doc["pattern"] = String(settings.pattern);
  if (serializeJson(doc, f) == 0)
  {
    Serial.println("⚠️ Failed to write JSON to file");
  }
  else
  {
    Serial.println("✅ Settings saved to file");
  }
  f.close();
}

void loadSettings()
{
  if (!LittleFS.exists("/settings.json"))
  {
    Serial.println("⚠️ No settings file found, using defaults");
    settings.width = 16;
    settings.height = 16;
    settings.time = 1000;
    settings.brightness = 128;
    // settings.pattern = 'Z';
    saveSettings();
    return;
  }

  File f = LittleFS.open("/settings.json", "r");
  if (!f)
  {
    Serial.println("❌ Failed to open settings file for reading");
    return;
  }

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, f);
  if (error)
  {
    Serial.println("⚠️ Failed to parse settings file, using defaults");
    settings.width = 16;
    settings.height = 16;
    settings.time = 1000;
    settings.brightness = 128;
    // settings.pattern = 'Z';
    saveSettings();
  }
  else
  {
    settings.width = doc["width"] | 16;
    settings.height = doc["height"] | 16;
    settings.time = doc["time"] | 1000;
    settings.brightness = doc["brightness"] | 128;
    // settings.pattern = doc["pattern"] | 'Z';
    Serial.println("📖 Settings loaded from file");
  }

  f.close();
  Serial.printf("➡️ width:%d height:%d time:%lu brightness:%d\n",
                settings.width, settings.height, settings.time, settings.brightness);
}

void handlePostSettings()
{
  if (server.hasArg("plain") == false)
  {
    server.send(400, "text/plain", "Body not received");
    return;
  }

  String body = server.arg("plain");
  Serial.println("📥 Received settings JSON: " + body);

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, body);
  if (error)
  {
    server.send(400, "text/plain", "Invalid JSON");
    return;
  }

  if (doc["width"].is<const char *>())
    settings.width = atoi(doc["width"]);
  else
    settings.width = doc["width"] | settings.width;

  if (doc["height"].is<const char *>())
    settings.height = atoi(doc["height"]);
  else
    settings.height = doc["height"] | settings.height;

  if (doc["time"].is<const char *>())
    settings.time = atol(doc["time"]);
  else
    settings.time = doc["time"] | settings.time;

  if (doc["brightness"].is<const char *>())
    settings.brightness = atoi(doc["brightness"]);
  else
    settings.brightness = doc["brightness"] | settings.brightness;
  // if (doc["pattern"].is<const char *>())
  // {
  //   settings.pattern = doc["pattern"][0];
  // }
  // else
  // {
  //   settings.pattern = doc["pattern"] | settings.pattern;
  // }

  FastLED.setBrightness(settings.brightness);
  saveSettings();
  // loadSettings();
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", "{\"status\":\"ok\"}");
}

int frames = 0;
void showNextFrame()
{
  if (!frameFile)
    return;

  int frameSize = settings.width * settings.height;
  if (frames + frameSize > frameFile.size())
  {
    frames = 0;
    Serial.println("🔄 Rewinding to start");
  }
  frameFile.seek(frames, SeekSet);

  char buffer[frameSize];
  int bytesRead = frameFile.readBytes(buffer, frameSize);

  for (int i = 0; i < bytesRead; i++)
  {
    leds[i] = symbolToColor(buffer[i]);
  }

  FastLED.show();
  frames += settings.height;
}

void setup()
{
  Serial.begin(115200);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
  // if (!flash.begin())
  // {
  //   Serial.println("❌ Could not init W25Q128 flash");
  //   while (1)
  //     ;
  // }
  // Serial.println("✅ Flash initialized");

  if (!LittleFS.begin())
  {
    Serial.println("⚠️ No LittleFS found, formatting...");
    LittleFS.format();
    LittleFS.begin();
  }
  loadSettings();
  initLEDMatrix();

  const char *headerKeys[] = {"X-Chunk-Index", "X-Total-Chunks"};
  size_t headerKeyCount = sizeof(headerKeys) / sizeof(char *);
  server.collectHeaders(headerKeys, headerKeyCount);

  server.on("/upload", HTTP_OPTIONS, []()
            {
              server.sendHeader("Access-Control-Allow-Origin", "*");
              server.sendHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
              server.sendHeader("Access-Control-Allow-Headers", "Content-Type, X-Chunk-Index, X-Total-Chunks");
              server.send(204); });
  server.on("/upload", HTTP_POST, []()
            {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.sendHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
    server.sendHeader("Access-Control-Allow-Headers", "Content-Type, X-Chunk-Index, X-Total-Chunks");

    // String chunk = server.arg("plain");
    // receivedData += chunk;

    if (server.hasHeader("X-Total-Chunks") && server.hasHeader("X-Chunk-Index")) {
     String chunk = server.arg("plain");
      int totalChunks = server.header("X-Total-Chunks").toInt();
      int chunkIndex = server.header("X-Chunk-Index").toInt();
  if (chunkIndex == 0) {
    // First chunk → reset file
    if (LittleFS.exists("/frame")) {
      LittleFS.remove("/frame");
    }
    uploadFile = LittleFS.open("/frame", "w");
  } else {
    uploadFile = LittleFS.open("/frame", "a");
  }

  if (!uploadFile) {
    server.send(500, "text/plain", "File open failed");
    return;
  }

  uploadFile.print(chunk);
  uploadFile.close();
      if (chunkIndex + 1 == totalChunks) {
        Serial.println("\nAll chunks received successfully. Full data:");
        
        // Serial.println(receivedData);
        // receivedData = ""; 
         if (frameFile) frameFile.close();
  frameFile = LittleFS.open("/frame", "r");
  frames = 0; 
        server.send(200, "text/plain", "Data received and displayed");
      } else {
        // Serial.println(server.arg("plain"));
        server.send(200, "text/plain", "Chunk received");
      }
    } else {
      Serial.println("Chunk received with missing headers.");
      server.send(200, "text/plain", "Chunk received (no headers)");
    } });
  server.on("/settings", HTTP_POST, handlePostSettings);
  server.on("/settings", HTTP_OPTIONS, []()
            {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.sendHeader("Access-Control-Allow-Methods", "POST, GET, OPTIONS");
    server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
    server.send(204); });
  server.begin();
  Serial.println("HTTP server started");
}

void loop()
{
  static unsigned long lastUpdate = 0;
  unsigned long now = millis();

  if (now - lastUpdate >= settings.time)
  {
    showNextFrame();
    lastUpdate = now;
  }

  server.handleClient();
}