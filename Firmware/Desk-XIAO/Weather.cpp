#include "App.h"

#include "Certificates.h"

bool getJSON(
  const String& url,
  JsonDocument& doc
) {
  WiFiClientSecure client;

  // Refuse TLS until NTP provides a plausible date, and verify certificates.
  if (time(nullptr) < 1704067200) return false;
  client.setCACert(WEATHER_CA_PEM);
  client.setHandshakeTimeout(8);

  HTTPClient http;

  http.setConnectTimeout(5500);
  http.setTimeout(5500);
  http.useHTTP10(true);

  if (!http.begin(client, url)) {
    return false;
  }

  int code = http.GET();

  bool success = false;

  if (code == HTTP_CODE_OK) {
    DeserializationError error =
      deserializeJson(
        doc,
        http.getStream()
      );

    success = !error;
  }

  http.end();

  return success;
}

void acceptWeatherOffset(WeatherJob& job, long offset) {
  if (offset < -43200 || offset > 50400) return;
  job.utcOffset = offset;
  job.timezoneReady = true;
  job.timezoneReceived = true;
}

void resolveCity(WeatherJob& job) {
  if (job.geoResolved || job.city.isEmpty() || job.country.isEmpty()) return;
  JsonDocument doc;
  // Open-Meteo searches city names; match region and country in results.
  String query = job.city;
  String url = "https://geocoding-api.open-meteo.com/v1/search?name=" +
    urlEncode(query) + "&count=20&language=en&format=json";

  if (!getJSON(url, doc)) return;
  JsonArray results = doc["results"].as<JsonArray>();
  if (results.isNull()) return;

  for (JsonObject candidate : results) {
    String country = candidate["country"] | "";
    String countryCode = candidate["country_code"] | "";
    String region = candidate["admin1"] | "";
    if (!job.country.isEmpty() &&
        !job.country.equalsIgnoreCase(country) &&
        !job.country.equalsIgnoreCase(countryCode)) continue;
    if (!job.region.isEmpty() && !job.region.equalsIgnoreCase(region)) continue;
    if (candidate["latitude"].isNull() || candidate["longitude"].isNull()) continue;
    float lat = candidate["latitude"].as<float>();
    float lon = candidate["longitude"].as<float>();
    if (!isfinite(lat) || !isfinite(lon) || lat < -90 || lat > 90 || lon < -180 || lon > 180) continue;
    job.latitude = lat;
    job.longitude = lon;
    job.geoResolved = true;
    return;
  }
  // No matching state/country: do not fetch weather using the old coordinates.
  Serial.println("Weather location not resolved; check city, state and country.");
}

bool getOWMCurrent(WeatherJob& job) {
  if (job.weatherKey.isEmpty()) {
    return false;
  }

  JsonDocument doc;

  String url =
    "https://api.openweathermap.org/data/2.5/weather"
    "?lat=" + String(job.latitude, 5) +
    "&lon=" + String(job.longitude, 5) +
    "&units=metric&appid=" +
    urlEncode(job.weatherKey);

  if (!getJSON(url, doc)) return false;

  if (doc["main"]["temp"].isNull()) {
    return false;
  }

  job.weather.temperature =
    doc["main"]["temp"].as<float>();

  job.weather.wind =
    (doc["wind"]["speed"] | 0.0f) * 3.6f;

  job.weather.code =
    doc["weather"][0]["id"] | -1;

  job.weather.usingOWM = true;
  job.weather.currentReady = true;

  job.weather.provider = "OpenWeatherMap";

  if (doc["timezone"].is<long>()) {
    acceptWeatherOffset(job, doc["timezone"].as<long>());
  }

  return true;
}

bool getOWMForecast(WeatherJob& job) {
  if (job.weatherKey.isEmpty()) {
    return false;
  }

  JsonDocument doc;

  String url =
    "https://api.openweathermap.org/data/2.5/forecast"
    "?lat=" + String(job.latitude, 5) +
    "&lon=" + String(job.longitude, 5) +
    "&units=metric&appid=" +
    urlEncode(job.weatherKey);

  if (!getJSON(url, doc)) {
    return false;
  }

  if (!doc["list"].is<JsonArray>()) {
    return false;
  }

  long offset =
    doc["city"]["timezone"] |
    job.utcOffset;

  ForecastDay found[3];
  int foundCount = 0;

  for (
    JsonObject item :
    doc["list"].as<JsonArray>()
  ) {
    time_t epoch = (time_t)(
      item["dt"].as<int64_t>() + offset
    );

    struct tm localDate;

    gmtime_r(&epoch, &localDate);

    char dateText[11];

    strftime(
      dateText,
      sizeof(dateText),
      "%Y-%m-%d",
      &localDate
    );

    String date(dateText);

    int index = -1;

    for (int i = 0; i < foundCount; i++) {
      if (found[i].date == date) {
        index = i;
        break;
      }
    }

    if (index == -1) {
      if (foundCount >= 3) break;

      index = foundCount++;
      found[index].date = date;
    }

    float high =
      item["main"]["temp_max"] | NAN;

    float low =
      item["main"]["temp_min"] | NAN;

    if (
      isfinite(high) &&
      (
        !isfinite(found[index].high) ||
        high > found[index].high
      )
    ) {
      found[index].high = high;
    }

    if (
      isfinite(low) &&
      (
        !isfinite(found[index].low) ||
        low < found[index].low
      )
    ) {
      found[index].low = low;
    }
  }

  if (foundCount < 3) {
    return false;
  }

  for (int i = 0; i < 3; i++) {
    if (
      !isfinite(found[i].high) ||
      !isfinite(found[i].low)
    ) {
      return false;
    }
  }

  for (int i = 0; i < 3; i++) {
    job.weather.days[i] = found[i];
  }

  if (doc["city"]["timezone"].is<long>()) {
    acceptWeatherOffset(job, offset);
  }
  job.weather.forecastReady = true;

  return true;
}

void getOpenMeteo(
  WeatherJob& job,
  bool needCurrent,
  bool needForecast
) {
  JsonDocument doc;

  String url =
    "https://api.open-meteo.com/v1/forecast"
    "?latitude=" + String(job.latitude, 5) +
    "&longitude=" + String(job.longitude, 5) +
    "&current=temperature_2m,weather_code,wind_speed_10m"
    "&daily=temperature_2m_max,temperature_2m_min"
    "&forecast_days=3&timezone=auto";

  if (!getJSON(url, doc)) return;

  if (
    needCurrent &&
    !doc["current"]["temperature_2m"].isNull()
  ) {
    job.weather.temperature =
      doc["current"]["temperature_2m"]
        .as<float>();

    job.weather.wind =
      doc["current"]["wind_speed_10m"] | NAN;

    job.weather.code =
      doc["current"]["weather_code"] | -1;

    job.weather.usingOWM = false;
    job.weather.currentReady = true;
    job.weather.provider = "Open-Meteo";
  }

  if (
    needForecast &&
    doc["daily"]["time"].is<JsonArray>() &&
    doc["daily"]["time"]
      .as<JsonArray>().size() >= 3
  ) {
    for (int i = 0; i < 3; i++) {
      job.weather.days[i].date =
        String(
          (const char*)(
            doc["daily"]["time"][i] | "---"
          )
        );

      job.weather.days[i].high =
        doc["daily"]["temperature_2m_max"][i] |
        NAN;

      job.weather.days[i].low =
        doc["daily"]["temperature_2m_min"][i] |
        NAN;
    }

    job.weather.forecastReady = true;
  }

  if (doc["utc_offset_seconds"].is<long>()) {
    acceptWeatherOffset(job, doc["utc_offset_seconds"].as<long>());
  }
}

// The worker never touches the display, preferences, live settings or alarm
// state. The queue transfers ownership of the result back to the main loop.
void weatherWorker(void* parameter) {
  WeatherJob* job = static_cast<WeatherJob*>(parameter);
  resolveCity(*job);
  if (job->geoResolved) {
    bool currentOK = getOWMCurrent(*job);
    bool forecastOK = getOWMForecast(*job);
    if (!currentOK || !forecastOK || !job->timezoneReceived) {
      getOpenMeteo(*job, !currentOK, !forecastOK);
    }
  }
  // One worker is permitted and the queue has one slot. Ownership transfers
  // only after the successful send; the worker never uses job again.
  xQueueSend(weatherResults, &job, portMAX_DELAY);
  vTaskDelete(nullptr);
}

void requestWeatherRefresh() {
  weatherRefreshRequested = true;
}

void scheduleWeatherRetry(uint32_t delayMs = WEATHER_RETRY_MS) {
  lastWeather = millis() - WEATHER_INTERVAL + delayMs;
}

void refreshWeather() {
  if (!wifiOnline || weatherJobRunning) return;
  weatherRefreshRequested = false;
  lastWeather = millis();
  if (cfg.city.isEmpty() || cfg.country.isEmpty()) return;
  if (time(nullptr) < 1704067200) {
    scheduleWeatherRetry(30000UL);
    return;
  }
  if (!weatherResults) weatherResults = xQueueCreate(1, sizeof(WeatherJob*));
  if (!weatherResults) {
    scheduleWeatherRetry(60000UL);
    return;
  }
  WeatherJob* job = new (std::nothrow) WeatherJob;
  if (!job) {
    scheduleWeatherRetry(60000UL);
    return;
  }
  job->city = cfg.city;
  job->region = cfg.region;
  job->country = cfg.country;
  job->weatherKey = cfg.weatherKey;
  job->latitude = cfg.latitude;
  job->longitude = cfg.longitude;
  job->utcOffset = cfg.utcOffset;
  job->timezoneReady = cfg.timezoneReady;
  job->geoResolved = geoResolved;
  weatherJobRunning = true;
  if (xTaskCreatePinnedToCore(weatherWorker, "desk-weather", 12288,
                             job, 1, nullptr, 0) != pdPASS) {
    weatherJobRunning = false;
    delete job;
    scheduleWeatherRetry(60000UL);
  }
}

void pollWeatherResult() {
  if (!weatherResults || !weatherJobRunning) return;
  WeatherJob* job = nullptr;
  if (xQueueReceive(weatherResults, &job, 0) != pdTRUE) return;
  weatherJobRunning = false;
  lastWeather = millis();

  // Ignore results for changed settings. In normal operation a save reboots.
  if (job->city != cfg.city || job->region != cfg.region ||
      job->country != cfg.country || job->weatherKey != cfg.weatherKey) {
    delete job;
    requestWeatherRefresh();
    return;
  }

  if (job->geoResolved) {
    // A legacy timezone is retained until a trusted API provides the new offset.
    // Only mark coordinates as verified when that response is available.
    if (job->timezoneReceived) {
      const bool changed = !geoResolved || !cfg.timezoneReady ||
        cfg.utcOffset != job->utcOffset ||
        cfg.latitude != job->latitude || cfg.longitude != job->longitude;
      cfg.latitude = job->latitude;
      cfg.longitude = job->longitude;
      cfg.utcOffset = job->utcOffset;
      cfg.timezoneReady = true;
      geoResolved = true;
      if (changed) {
        configTime(cfg.utcOffset, 0, "pool.ntp.org", "time.google.com");
        saveLocation();
      }
    }

    // Preserve the last usable data on transient network failures.
    if (job->weather.currentReady) {
      weather.temperature = job->weather.temperature;
      weather.wind = job->weather.wind;
      weather.code = job->weather.code;
      weather.usingOWM = job->weather.usingOWM;
      weather.provider = job->weather.provider;
      weather.currentReady = true;
    }
    if (job->weather.forecastReady) {
      for (int i = 0; i < 3; ++i) weather.days[i] = job->weather.days[i];
      weather.forecastReady = true;
    }
  }

  if (!geoResolved || !job->weather.currentReady || !job->weather.forecastReady)
    scheduleWeatherRetry();
  else if (!job->timezoneReceived)
    scheduleWeatherRetry();
  delete job;
  mqttDirty = true;
  lastDraw = 0;
}
