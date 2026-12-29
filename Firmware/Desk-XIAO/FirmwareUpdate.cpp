#include "App.h"
#include "BuildInfo.h"
#include <atomic>
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
#include <strings.h>

namespace {
constexpr char API_URL[] = "https://api.github.com/repos/Robonavigators/Desk-XIAO/releases/latest";
constexpr char ASSET_BASE[] = "https://github.com/Robonavigators/Desk-XIAO/releases/download/";
constexpr uint32_t CHECK_INTERVAL = 6UL * 60 * 60 * 1000;
constexpr uint32_t RETRY_INTERVAL = 5UL * 60 * 1000;
constexpr size_t MAX_JSON = 32768;

struct Release {
  unsigned long build = 0;
  uint32_t size = 0;
  char tag[64] = {};
  char hash[65] = {};
};
struct Job { bool install; Release release; };
struct Result { bool install; bool ok; Release release; char message[100]; };
QueueHandle_t results = nullptr;
Release available;
bool taskRunning = false, installing = false, restartPending = false;
bool requested = false, automaticCheckDue = true, installingRequested = false;
uint32_t lastCheck = 0, checkDelay = CHECK_INTERVAL, restartAt = 0;
const char* state = "waiting";
String message = "Waiting for internet time";
std::atomic<uint32_t> progress{0};

bool trustedUrl(const String& url) {
  return url.startsWith("https://api.github.com/") ||
         url.startsWith("https://github.com/") ||
         url.startsWith("https://release-assets.githubusercontent.com/") ||
         url.startsWith("https://objects.githubusercontent.com/") ||
         url.startsWith("https://github-releases.githubusercontent.com/");
}

// Versions are v1.00, v1.01, ... v1.99, v2.00.
bool parseTag(const char* tag, unsigned long& build) {
  if (!tag || tag[0] != 'v' || tag[1] < '1' || tag[1] > '9') return false;
  const char* p = tag + 1;
  unsigned long major = 0;
  unsigned int digits = 0;
  while (*p >= '0' && *p <= '9') {
    if (++digits > 6) return false;
    major = major * 10 + (*p++ - '0');
  }
  if (*p++ != '.' || strlen(p) != 2 ||
      p[0] < '0' || p[0] > '9' || p[1] < '0' || p[1] > '9') return false;
  build = major * 100 + (p[0] - '0') * 10 + (p[1] - '0');
  return true;
}

struct Transfer {
  String body, location;
  esp_ota_handle_t ota = 0;
  mbedtls_sha256_context* sha = nullptr;
  uint32_t received = 0, expected = 0;
  uint32_t started = 0;
  bool failed = false, binary = false;
};

esp_err_t httpEvent(esp_http_client_event_t* evt) {
  auto* transfer = static_cast<Transfer*>(evt->user_data);
  if (!transfer) return ESP_OK;
  if (millis() - transfer->started > 180000UL) {
    transfer->failed = true;
    return ESP_FAIL;
  }
  if (evt->event_id == HTTP_EVENT_ON_HEADER && evt->header_key &&
      !strcasecmp(evt->header_key, "Location") && evt->header_value) {
    transfer->location = evt->header_value;
  }
  if (evt->event_id != HTTP_EVENT_ON_DATA ||
      esp_http_client_get_status_code(evt->client) != 200) return ESP_OK;
  if (evt->data_len < 0 || transfer->failed) return ESP_FAIL;
  size_t len = evt->data_len;
  if (transfer->binary) {
    if (len > transfer->expected - transfer->received ||
        esp_ota_write(transfer->ota, evt->data, len) != ESP_OK ||
        mbedtls_sha256_update(transfer->sha, static_cast<const unsigned char*>(evt->data), len) != 0) {
      transfer->failed = true;
      return ESP_FAIL;
    }
    transfer->received += len;
    progress.store(transfer->received * 100ULL / transfer->expected);
  } else if (len > MAX_JSON - transfer->body.length() ||
             !transfer->body.concat(static_cast<const char*>(evt->data), len)) {
    transfer->failed = true;
    return ESP_FAIL;
  }
  return ESP_OK;
}

// Follow only HTTPS redirects to known GitHub asset hosts.
bool fetch(String url, Transfer& transfer) {
  transfer.started = millis();
  for (int redirect = 0; redirect < 5; ++redirect) {
    if (!trustedUrl(url) || transfer.failed) return false;
    transfer.location = "";
    esp_http_client_config_t config = {};
    config.url = url.c_str();
    config.crt_bundle_attach = esp_crt_bundle_attach;
    config.event_handler = httpEvent;
    config.user_data = &transfer;
    config.timeout_ms = 8000;
    config.buffer_size = 4096;
    config.disable_auto_redirect = true;
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client) return false;
    esp_http_client_set_header(client, "User-Agent", "Desk-XIAO");
    esp_http_client_set_header(client, "Accept", transfer.binary ? "application/octet-stream" : "application/vnd.github+json");
    esp_err_t result = esp_http_client_perform(client);
    const int code = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);
    if (transfer.failed) return false;
    if (code == 200) return result == ESP_OK;
    if (code != 301 && code != 302 && code != 303 && code != 307 && code != 308) return false;
    if (transfer.location.isEmpty()) return false;
    url = transfer.location;
  }
  return false;
}

bool checkRelease(Release& release, char* error, size_t errorSize) {
  Transfer transfer;
  if (!fetch(API_URL, transfer)) {
    snprintf(error, errorSize, "Could not reach GitHub securely");
    return false;
  }
  JsonDocument filter;
  filter["tag_name"] = true;
  filter["draft"] = true;
  filter["prerelease"] = true;
  filter["assets"][0]["name"] = true;
  filter["assets"][0]["size"] = true;
  filter["assets"][0]["digest"] = true;
  JsonDocument doc;
  if (deserializeJson(doc, transfer.body, DeserializationOption::Filter(filter))) {
    snprintf(error, errorSize, "Invalid release metadata");
    return false;
  }
  const char* tag = doc["tag_name"] | "";
  if ((doc["draft"] | true) || (doc["prerelease"] | true) ||
      !parseTag(tag, release.build) || strlen(tag) >= sizeof(release.tag)) {
    snprintf(error, errorSize, "No compatible OTA release");
    return false;
  }
  strlcpy(release.tag, tag, sizeof(release.tag));
  for (JsonObject asset : doc["assets"].as<JsonArray>()) {
    if (strcmp(asset["name"] | "", "Desk-XIAO-OTA.bin") != 0) continue;
    const char* digest = asset["digest"] | "";
    uint32_t size = asset["size"] | 0UL;
    const esp_partition_t* partition = esp_ota_get_next_update_partition(nullptr);
    if (strncmp(digest, "sha256:", 7) || strlen(digest + 7) != 64 ||
        !partition || size == 0 || size > partition->size) break;
    for (const char* p = digest + 7; *p; ++p) {
      if (!isxdigit((unsigned char)*p)) {
        snprintf(error, errorSize, "Invalid firmware checksum");
        return false;
      }
    }
    release.size = size;
    strlcpy(release.hash, digest + 7, sizeof(release.hash));
    return true;
  }
  snprintf(error, errorSize, "OTA asset missing, unverified, or too large");
  return false;
}

bool installRelease(const Release& release, char* error, size_t errorSize) {
  // Check fresh authenticated release metadata again before writing.
  Release latest;
  if (!checkRelease(latest, error, errorSize) ||
      latest.build <= DESK_XIAO_BUILD_NUMBER ||
      strcmp(release.tag, latest.tag) || strcmp(release.hash, latest.hash) ||
      release.size != latest.size) {
    snprintf(error, errorSize, "Release changed or is not newer; check again");
    return false;
  }
  const esp_partition_t* partition = esp_ota_get_next_update_partition(nullptr);
  if (!partition || partition == esp_ota_get_running_partition() || release.size > partition->size) {
    snprintf(error, errorSize, "No suitable inactive OTA partition");
    return false;
  }
  Transfer transfer;
  transfer.binary = true;
  transfer.expected = release.size;
  if (esp_ota_begin(partition, release.size, &transfer.ota) != ESP_OK) {
    snprintf(error, errorSize, "Could not initialize OTA partition");
    return false;
  }
  mbedtls_sha256_context sha;
  mbedtls_sha256_init(&sha);
  transfer.sha = &sha;
  unsigned char digest[32] = {};
  bool ok = mbedtls_sha256_starts(&sha, 0) == 0 &&
            fetch(String(ASSET_BASE) + release.tag + "/Desk-XIAO-OTA.bin", transfer) &&
            transfer.received == release.size &&
            mbedtls_sha256_finish(&sha, digest) == 0;
  mbedtls_sha256_free(&sha);
  char actual[65] = {};
  for (int i = 0; i < 32; i++) snprintf(actual + i*2, 3, "%02x", digest[i]);
  ok = ok && strcasecmp(actual, release.hash) == 0;
  if (!ok) {
    esp_ota_abort(transfer.ota);
    snprintf(error, errorSize, "Download incomplete or checksum mismatch");
    return false;
  }
  if (esp_ota_end(transfer.ota) != ESP_OK ||
      esp_ota_set_boot_partition(partition) != ESP_OK) {
    snprintf(error, errorSize, "Firmware validation or boot selection failed");
    return false;
  }
  return true;
}

void updateTask(void* arg) {
  Job job = *static_cast<Job*>(arg);
  delete static_cast<Job*>(arg);
  Result result = {};
  result.install = job.install;
  result.ok = job.install ?
    installRelease(job.release, result.message, sizeof(result.message)) :
    checkRelease(result.release, result.message, sizeof(result.message));
  xQueueSend(results, &result, portMAX_DELAY);
  vTaskDelete(nullptr);
}

bool startTask(bool install) {
  if (!results) results = xQueueCreate(1, sizeof(Result));
  if (!results) return false;
  Job* job = new (std::nothrow) Job{install, available};
  if (!job) return false;
  progress.store(0);
  if (xTaskCreate(updateTask, "firmware", 12288, job, 1, nullptr) != pdPASS) {
    delete job;
    return false;
  }
  taskRunning = true;
  installing = install;
  state = install ? "updating" : "checking";
  message = install ? "Downloading and verifying firmware" : "Checking GitHub";
  return true;
}
}

bool firmwareUpdateBusy() { return taskRunning || installingRequested || restartPending; }
bool firmwareInstallBusy() { return installing || installingRequested || restartPending; }
void automaticUpdatesChanged() {
  // Re-enabling causes an immediate check when the device is ready.
  automaticCheckDue = cfg.automaticUpdates;
}

bool requestFirmwareCheck() {
  if (firmwareUpdateBusy() || !wifiOnline) return false;
  requested = true;
  return true;
}

bool requestFirmwareInstall() {
  if (firmwareUpdateBusy() || !wifiOnline || activeAlarm >= 0 || toneTestActive ||
      available.build <= DESK_XIAO_BUILD_NUMBER || available.size == 0 ||
      time(nullptr) < 1704067200) return false;
  installingRequested = true;
  state = "updating";
  message = "Preparing update";
  return true;
}

void firmwareUpdateStatus(JsonDocument& doc) {
  JsonObject ota = doc["firmware"].to<JsonObject>();
  ota["current"] = DESK_XIAO_BUILD_TAG;
  ota["automaticUpdates"] = cfg.automaticUpdates;
  ota["latest"] = available.tag;
  ota["available"] = available.build > DESK_XIAO_BUILD_NUMBER && available.size > 0;
  ota["state"] = state;
  ota["message"] = message;
  ota["progress"] = progress.load();
  ota["busy"] = firmwareUpdateBusy();
  ota["installing"] = firmwareInstallBusy();
}

void serviceFirmwareUpdate() {
  // On bootloaders with rollback enabled, confirm after the loop has operated
  // and the board has either connected or opened its recovery network.
  static bool confirmed = false;
  if (!confirmed && millis() >= 10000 && (wifiOnline || portalActive)) {
    confirmed = true;
    const esp_partition_t* running = esp_ota_get_running_partition();
    esp_ota_img_states_t bootState;
    if (running && esp_ota_get_state_partition(running, &bootState) == ESP_OK &&
        bootState == ESP_OTA_IMG_PENDING_VERIFY) {
      esp_ota_mark_app_valid_cancel_rollback();
    }
  }
  Result result;
  if (results && xQueueReceive(results, &result, 0) == pdTRUE) {
    taskRunning = false;
    installing = false;
    if (!result.ok) {
      state = "error";
      message = result.message;
      available = Release{};
      lastCheck = millis();
      checkDelay = RETRY_INTERVAL;
    } else if (result.install) {
      state = "restarting";
      message = "Update verified; restarting";
      progress.store(100);
      restartPending = true;
      restartAt = millis();
    } else {
      available = result.release;
      bool newer = available.build > DESK_XIAO_BUILD_NUMBER;
      state = newer ? "available" : "current";
      message = newer ? "Update available" : "Firmware is up to date";
      lastCheck = millis();
      checkDelay = CHECK_INTERVAL;
    }
  }
  if (restartPending) {
    if (millis() - restartAt >= 1800UL && activeAlarm < 0) ESP.restart();
    return;
  }
  if (taskRunning || !wifiOnline || time(nullptr) < 1704067200 || weatherJobRunning ||
      activeAlarm >= 0 || toneTestActive) return;
  if (installingRequested) {
    installingRequested = false;
    if (!startTask(true)) { state = "error"; message = "Not enough memory for OTA"; }
    return;
  }
  if (requested || (cfg.automaticUpdates &&
                    (automaticCheckDue || millis() - lastCheck >= checkDelay))) {
    requested = false;
    automaticCheckDue = false;
    lastCheck = millis();
    if (!startTask(false)) {
      state = "error"; message = "Not enough memory to check updates"; checkDelay = RETRY_INTERVAL;
    }
  }
}
