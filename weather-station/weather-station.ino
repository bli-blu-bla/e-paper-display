/*
 * ========================================
 * E-Paper Weather Display
 * ========================================
 * ESP32-basierte Wetterstation mit 7.5" E-Paper Display (800x480)
 *
 * Features:
 * - Aktuelle Wetterdaten von OpenWeatherMap API
 * - 5-Stunden Wettervorhersage
 * - Deep Sleep Modus mit konfigurierbaren Weckzeiten
 * - Invertiertes Design (schwarz/weiß)
 * - GothamRnd-Bold Schriftart für einheitliches Design
 *
 * Hardware: GDEW075T7 (7.5" 800x480 b/w)
 * Board: ESP32 Dev Module
 * ========================================
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <GxEPD2_BW.h>

#include <fonts/GothamRnd_Bold24pt7b.h>
#include <fonts/GothamRnd_Bold18pt7b.h>
#include <fonts/GothamRnd_Bold12pt7b.h>
#include "icons.h"
#include <time.h>

// Konfiguration laden
#include "config.h"

// ========================================
// DISPLAY INITIALISIERUNG
// ========================================
// Display initialisieren (7.5 inch 800x480)
// Pins werden aus config.h geladen
GxEPD2_BW<GxEPD2_750_T7, GxEPD2_750_T7::HEIGHT> display(GxEPD2_750_T7(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

// Farben (für invertiertes Design)
const uint16_t COLOR_BACKGROUND = GxEPD_BLACK;
const uint16_t COLOR_FOREGROUND = GxEPD_WHITE;

// ========================================
// DATENSTRUKTUREN
// ========================================
// Wetterdaten Struktur
struct WeatherData {
  float temperature;
  float humidity;
  float pressure;
  float windSpeed;
  int windDeg;
  String description;
  String icon;
  int weatherId;
  String sunrise;
  String sunset;
};

// Stündliche Vorhersage
struct HourlyForecast {
  int hour;
  float temperature;
  int weatherId;
};

WeatherData weather;
HourlyForecast forecast[5];

// Konvertierung von Minuten zu Mikrosekunden für Deep Sleep
// WAKE_SCHEDULE und WAKE_SCHEDULE_SIZE kommen aus config.h
#define uS_TO_S_FACTOR 1000000ULL
#define S_TO_MIN_FACTOR 60

// ========================================
// SETUP & MAIN LOOP
// ========================================
void setup() {
  Serial.begin(115200);
  Serial.println("\n========================================");
  Serial.println("Weather Display aufgewacht!");
  Serial.println("========================================");

  // Display initialisieren
  display.init(115200);
  display.setRotation(1);  // Hochformat
  display.setTextColor(GxEPD_BLACK);

  // WiFi verbinden und Zeit synchronisieren
  connectWiFi();

  // Wetterdaten abrufen und Display aktualisieren
  updateWeather();
  displayWeather();

  // Display in den Sleep-Modus versetzen
  display.hibernate();

  // WiFi trennen um Energie zu sparen
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);

  // Berechne nächste Weckzeit
  uint64_t sleepSeconds = calculateNextWakeTime();

  // ESP32 in Deep Sleep versetzen
  Serial.println("========================================");
  Serial.println("Gehe in Deep Sleep...");
  Serial.println("========================================");
  Serial.flush();  // Warte bis alle Serial-Daten gesendet wurden

  esp_sleep_enable_timer_wakeup(sleepSeconds * uS_TO_S_FACTOR);
  esp_deep_sleep_start();
}

void loop() {
  // Loop wird nie erreicht, da ESP32 in Deep Sleep geht
  // Nach Deep Sleep startet der ESP32 neu und setup() wird erneut ausgeführt
}

// ========================================
// HILFSFUNKTIONEN
// ========================================
void connectWiFi() {
  Serial.print("Verbinde mit WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi verbunden!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());

    // NTP Zeit synchronisieren
    configTzTime(TIME_ZONE, NTP_SERVER);
    Serial.println("NTP Zeit wird synchronisiert...");

    // Warte auf Zeitsynchronisation
    struct tm timeinfo;
    int retry = 0;
    while (!getLocalTime(&timeinfo) && retry < 10) {
      delay(500);
      retry++;
    }
    if (retry < 10) {
      Serial.println("Zeit synchronisiert!");
    } else {
      Serial.println("Zeit-Synchronisation fehlgeschlagen!");
    }
  } else {
    Serial.println("\nWiFi Verbindung fehlgeschlagen!");
  }
}

String formatTime(long timestamp) {
  time_t t = timestamp;
  struct tm* timeinfo = localtime(&t);
  char buffer[6];
  sprintf(buffer, "%02d:%02d", timeinfo->tm_hour, timeinfo->tm_min);
  return String(buffer);
}

String convertUmlautsToAscii(String text) {
  // UTF-8 deutsche Umlaute zu ASCII-lesbaren Zeichen konvertieren
  text.replace("ä", "ae");
  text.replace("ö", "oe");
  text.replace("ü", "ue");
  text.replace("Ä", "Ae");
  text.replace("Ö", "Oe");
  text.replace("Ü", "Ue");
  text.replace("ß", "ss");
  return text;
}

String getWindDirection(int deg) {
  if (deg >= 337 || deg < 23) return "N";
  if (deg >= 23 && deg < 67) return "NO";
  if (deg >= 67 && deg < 113) return "O";
  if (deg >= 113 && deg < 157) return "SO";
  if (deg >= 157 && deg < 203) return "S";
  if (deg >= 203 && deg < 247) return "SW";
  if (deg >= 247 && deg < 293) return "W";
  return "NW";
}

// Berechnet die Sekunden bis zur nächsten geplanten Weckzeit
uint64_t calculateNextWakeTime() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    Serial.println("Zeit konnte nicht abgerufen werden, verwende Fallback (1 Stunde)");
    return 3600; // Fallback: 1 Stunde
  }

  int currentHour = timeinfo.tm_hour;
  int currentMinute = timeinfo.tm_min;
  int currentTotalMinutes = currentHour * 60 + currentMinute;

  Serial.printf("Aktuelle Zeit: %02d:%02d\n", currentHour, currentMinute);

  // Finde die nächste Weckzeit
  int nextWakeMinutes = -1;
  bool foundToday = false;

  for (int i = 0; i < WAKE_SCHEDULE_SIZE; i++) {
    int wakeMinutes = WAKE_SCHEDULE[i].hour * 60 + WAKE_SCHEDULE[i].minute;

    // Prüfe ob diese Weckzeit noch heute kommt (mindestens 1 Minute in der Zukunft)
    if (wakeMinutes > currentTotalMinutes) {
      nextWakeMinutes = wakeMinutes;
      foundToday = true;
      Serial.printf("Naechste Weckzeit heute: %02d:%02d\n",
                    WAKE_SCHEDULE[i].hour, WAKE_SCHEDULE[i].minute);
      break;
    }
  }

  // Wenn keine Weckzeit mehr heute, nehme die erste von morgen
  if (!foundToday) {
    nextWakeMinutes = WAKE_SCHEDULE[0].hour * 60 + WAKE_SCHEDULE[0].minute + (24 * 60);
    Serial.printf("Naechste Weckzeit morgen: %02d:%02d\n",
                  WAKE_SCHEDULE[0].hour, WAKE_SCHEDULE[0].minute);
  }

  // Berechne Differenz in Sekunden
  int minutesUntilWake = nextWakeMinutes - currentTotalMinutes;
  uint64_t secondsUntilWake = minutesUntilWake * 60;

  Serial.printf("Sleep-Dauer: %d Minuten (%llu Sekunden)\n",
                minutesUntilWake, secondsUntilWake);

  return secondsUntilWake;
}

// ========================================
// API DATEN-ABRUF
// ========================================
void updateWeather() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Keine WiFi Verbindung");
    connectWiFi();
    return;
  }

  HTTPClient http;

  // Aktuelles Wetter abrufen
  String url = "http://api.openweathermap.org/data/2.5/weather?q=" +
               String(OWM_CITY) + "," + String(OWM_COUNTRY_CODE) +
               "&appid=" + String(OWM_API_KEY) +
               "&units=metric&lang=de";

  Serial.println("Hole aktuelle Wetterdaten...");
  http.begin(url);
  int httpCode = http.GET();

  if (httpCode == 200) {
    String payload = http.getString();

    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, payload);

    if (!error) {
      weather.temperature = doc["main"]["temp"];
      weather.humidity = doc["main"]["humidity"];
      weather.pressure = doc["main"]["pressure"];
      weather.windSpeed = doc["wind"]["speed"];
      weather.windDeg = doc["wind"]["deg"] | 0;
      weather.description = doc["weather"][0]["description"].as<String>();
      weather.icon = doc["weather"][0]["icon"].as<String>();
      weather.weatherId = doc["weather"][0]["id"];

      // Sonnenaufgang/-untergang
      long sunrise = doc["sys"]["sunrise"];
      long sunset = doc["sys"]["sunset"];
      weather.sunrise = formatTime(sunrise);
      weather.sunset = formatTime(sunset);

      Serial.println("Aktuelle Wetterdaten aktualisiert");
      Serial.printf("Temperatur: %.1f°C\n", weather.temperature);
    } else {
      Serial.print("JSON Parse Fehler: ");
      Serial.println(error.c_str());
    }
  } else {
    Serial.printf("HTTP Fehler (Wetter): %d\n", httpCode);
  }
  http.end();

  // Forecast abrufen
  String forecastUrl = "http://api.openweathermap.org/data/2.5/forecast?q=" +
                       String(OWM_CITY) + "," + String(OWM_COUNTRY_CODE) +
                       "&appid=" + String(OWM_API_KEY) +
                       "&units=metric&lang=de&cnt=5";

  Serial.println("Hole Vorhersage...");
  http.begin(forecastUrl);
  httpCode = http.GET();

  if (httpCode == 200) {
    String payload = http.getString();

    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, payload);

    if (!error) {
      JsonArray list = doc["list"];
      for (int i = 0; i < 5 && i < list.size(); i++) {
        time_t dt = list[i]["dt"];
        struct tm* timeinfo = localtime(&dt);
        forecast[i].hour = timeinfo->tm_hour;
        forecast[i].temperature = list[i]["main"]["temp"];
        forecast[i].weatherId = list[i]["weather"][0]["id"];
      }
      Serial.println("Vorhersage aktualisiert");
    } else {
      Serial.print("JSON Parse Fehler (Forecast): ");
      Serial.println(error.c_str());
    }
  } else {
    Serial.printf("HTTP Fehler (Forecast): %d\n", httpCode);
  }
  http.end();
}

// ========================================
// DISPLAY RENDERING
// ========================================
void displayWeather() {
  display.setFullWindow();
  display.firstPage();

  do {
    display.fillScreen(GxEPD_WHITE);
    int16_t x1, y1;
    uint16_t w, h;

    // ===== HEADER (0-50) =====
    display.fillRect(0, 0, 480, 50, GxEPD_BLACK);
    display.setTextColor(GxEPD_WHITE);
    centerText("WETTER", 38, &GothamRnd_Bold18pt7b);

    // ===== AKTUELLES WETTER (50-180) =====
    display.setTextColor(GxEPD_BLACK);

    // Icon links (bei x=30, y=70)
    const char* icon = getWeatherIcon(weather.weatherId);
    display.drawXBitmap(30, 70, (const uint8_t*)icon, 50, 50, GxEPD_BLACK);

    // Temperatur rechts groß
    display.setFont(&GothamRnd_Bold24pt7b);
    char tempStr[10];
    sprintf(tempStr, "%.0f%cC", weather.temperature, (char)176);
    display.setCursor(120, 115);
    display.print(tempStr);

    // Luftfeuchtigkeit und Druck darunter
    display.setFont(&GothamRnd_Bold12pt7b);
    char humPressStr[30];
    sprintf(humPressStr, "%.0f %%    %.0f hPa", weather.humidity, weather.pressure);
    display.setCursor(120, 145);
    display.print(humPressStr);

    // ===== TRENNLINIE 1 =====
    display.drawLine(20, 175, 460, 175, GxEPD_BLACK);

    // ===== 5-STUNDEN FORECAST (180-340) =====
    int colWidth = 96;  // 480 / 5 = 96
    int forecastY = 205;

    for (int i = 0; i < 5; i++) {
      int colX = i * colWidth;
      int centerX = colX + colWidth / 2;

      // Uhrzeit
      display.setFont(&GothamRnd_Bold12pt7b);
      char hourStr[6];
      sprintf(hourStr, "%02d:00", forecast[i].hour);
      display.getTextBounds(hourStr, 0, 0, &x1, &y1, &w, &h);
      display.setCursor(centerX - w / 2, forecastY);
      display.print(hourStr);

      // Icon (klein, 50x50 skaliert auf Mitte)
      const char* fIcon = getWeatherIcon(forecast[i].weatherId);
      display.drawXBitmap(centerX - 25, forecastY + 10, (const uint8_t*)fIcon, 50, 50, GxEPD_BLACK);

      // Temperatur
      char fTempStr[8];
      sprintf(fTempStr, "%.0f%cC", forecast[i].temperature, (char)176);
      display.getTextBounds(fTempStr, 0, 0, &x1, &y1, &w, &h);
      display.setCursor(centerX - w / 2, forecastY + 80);
      display.print(fTempStr);
    }

    // ===== TRENNLINIE 2 =====
    display.drawLine(20, 300, 460, 300, GxEPD_BLACK);

    // ===== TAGESINFOS (360-700) =====
    display.setFont(&GothamRnd_Bold12pt7b);
    int infoY = 350;
    int lineHeight = 50;
    int leftCol = 40;
    int rightCol = 260;

    // Zeile 1: Sonnenaufgang / Sonnenuntergang
    display.setCursor(leftCol, infoY);
    display.print("^ " + weather.sunrise);
    display.setCursor(rightCol, infoY);
    display.print("v " + weather.sunset);

    // Zeile 2: Wind / Windrichtung
    display.setCursor(leftCol, infoY + lineHeight);
    display.printf("%.1f m/s", weather.windSpeed);
    display.setCursor(rightCol, infoY + lineHeight);
    display.print(getWindDirection(weather.windDeg));

    // Zeile 3: Luftfeuchtigkeit / Druck (detailliert)
    display.setCursor(leftCol, infoY + lineHeight * 2);
    display.printf("%.0f%%", weather.humidity);
    display.setCursor(rightCol, infoY + lineHeight * 2);
    display.printf("%.0f hPa", weather.pressure);

    // Zeile 4: Beschreibung
    display.setFont(&GothamRnd_Bold12pt7b);
    String descriptionAscii = convertUmlautsToAscii(weather.description);
    display.getTextBounds(descriptionAscii.c_str(), 0, 0, &x1, &y1, &w, &h);
    display.setCursor((480 - w) / 2, infoY + lineHeight * 3);
    display.print(descriptionAscii);

    // ===== FOOTER (750-800) =====
    display.setFont(&GothamRnd_Bold12pt7b);

    // Aktualisierungszeit
    String timeStr = getTimeString();
    display.getTextBounds(timeStr.c_str(), 0, 0, &x1, &y1, &w, &h);
    display.setCursor((480 - w) / 2, 770);
    display.print(timeStr);

  } while (display.nextPage());

  Serial.println("Display aktualisiert");
}

const char* getWeatherIcon(int weatherId) {
  // XBM Icon Mapping für OpenWeatherMap IDs
  if (weatherId == 800) return clear_day_bits;              // Sonnig
  if (weatherId == 801) return partly_cloudy_day_bits;      // Leicht bewölkt
  if (weatherId >= 802 && weatherId <= 804) return cloudy_bits;  // Bewölkt
  if (weatherId >= 200 && weatherId < 300) return rain_bits;     // Gewitter -> Regen
  if (weatherId >= 300 && weatherId < 400) return rain_bits;     // Niesel
  if (weatherId >= 500 && weatherId < 600) return rain_bits;     // Regen
  if (weatherId >= 600 && weatherId < 700) return snow_bits;     // Schnee
  if (weatherId >= 700 && weatherId < 800) return fog_bits;      // Nebel/Dunst
  return cloudy_bits;  // Unbekannt
}

void centerText(const char* text, int y, const GFXfont* font) {
  display.setFont(font);
  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((480 - w) / 2, y);
  display.print(text);
}

String getTimeString() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return "Zeit nicht verfügbar";
  }

  char timeStr[30];
  sprintf(timeStr, "%02d.%02d.%04d, %02d:%02d Uhr",
          timeinfo.tm_mday,
          timeinfo.tm_mon + 1,  // tm_mon ist 0-basiert (0-11)
          timeinfo.tm_year + 1900,  // tm_year ist Jahre seit 1900
          timeinfo.tm_hour,
          timeinfo.tm_min);
  return String(timeStr);
}