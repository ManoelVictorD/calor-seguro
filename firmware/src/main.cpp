// calor-seguro — firmware ESP32.
//
// Sensor SHT31 (temperatura + umidade, I2C) mede o ambiente onde a pessoa
// está; o índice de calor (Rothfusz/NWS) vira nível de alerta local
// (LED verde/amarelo/vermelho + buzzer) com persistência e histerese,
// histórico de 24 h, MQTT e webhook locais opcionais.
//
// SEGURANÇA (ler antes de ligar — docs/fiacao.md):
// - A decisão é LOCAL: sem Wi-Fi/MQTT o alerta funciona igual.
// - Auxílio de percepção de risco — NÃO é dispositivo médico nem
//   instrumento ocupacional certificado (não mede IBUTG; ver README).
// - Falha de sensor é estado próprio (LED vermelho piscando + buzzer):
//   leitura inválida nunca é tratada como "seguro".
// - Silenciar (botão ou MQTT) só cala o buzzer por até 30 min
//   (10 min em perigo extremo); o LED continua e o silêncio expira.
// - Nenhuma credencial no código: secrets.h (nunca commitado).
// - Webhook só para endereço local (192.168/10/172.16-31/localhost).
// - Alimentação 5 V USB; sensor longe de sol direto e de fonte de calor.
//
// Pinos (docs/fiacao.md):
//   SHT31 SDA -> GPIO 21 | SCL -> GPIO 22 (I2C, endereço 0x44)
//   LED verde -> GPIO 2 | LED amarelo -> GPIO 4 | LED vermelho -> GPIO 5
//   Buzzer -> GPIO 25 | Botão silenciar -> GPIO 0
#include <Arduino.h>
#include <HTTPClient.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <Wire.h>

#include <cstdio>
#include <cstring>

#include "alert.h"
#include "heat.h"
#include "history.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#define WIFI_SSID ""
#define WIFI_PASSWORD ""
#define MQTT_BROKER "192.168.0.100"
#define MQTT_PORT 1883
#define MQTT_USER ""
#define MQTT_PASSWORD ""
#define ALERT_WEBHOOK_URL ""
#define DEVICE_NAME "galpao"
#endif

using namespace calorseguro;

static constexpr uint8_t kPinLedGreen = 2;
static constexpr uint8_t kPinLedYellow = 4;
static constexpr uint8_t kPinLedRed = 5;
static constexpr uint8_t kPinBuzzer = 25;
static constexpr uint8_t kPinButton = 0;
static constexpr uint8_t kSht31Addr = 0x44;

static constexpr const char* kTopicTelemetry = "calor-seguro/telemetria";
static constexpr const char* kTopicAlert = "calor-seguro/alerta";
static constexpr const char* kTopicCommand = "calor-seguro/comando";
static constexpr unsigned long kReadIntervalMs = 10000UL;
static constexpr unsigned long kTelemetryIntervalMs = 60000UL;
static constexpr unsigned long kHistoryIntervalMs = 5UL * 60000UL;
static constexpr unsigned long kBuzzerRepeatMs = 60000UL;

static WiFiClient wifi_client;
static PubSubClient mqtt_client(wifi_client);
static AlertController controller;
static HeatHistory history;
static unsigned long last_read_ms = 0;
static unsigned long last_telemetry_ms = 0;
static unsigned long last_history_ms = 0;
static unsigned long last_buzzer_ms = 0;
static bool button_was_down = false;

static const char* LevelName(HeatLevel level) {
  switch (level) {
    case HeatLevel::kAtencao: return "atencao";
    case HeatLevel::kCautelaExtrema: return "cautela_extrema";
    case HeatLevel::kPerigo: return "perigo";
    case HeatLevel::kPerigoExtremo: return "perigo_extremo";
    default: return "seguro";
  }
}

// CRC-8 (polinômio 0x31, init 0xFF) do datasheet do SHT31.
static uint8_t Sht31Crc(const uint8_t* data, std::size_t len) {
  uint8_t crc = 0xFF;
  for (std::size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; bit++) {
      crc = (crc & 0x80) ? static_cast<uint8_t>((crc << 1) ^ 0x31)
                         : static_cast<uint8_t>(crc << 1);
    }
  }
  return crc;
}

static bool ReadSht31(float* temp_c, float* rh_pct) {
  Wire.beginTransmission(kSht31Addr);
  Wire.write(0x24);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0) return false;
  delay(20);
  if (Wire.requestFrom(kSht31Addr, static_cast<uint8_t>(6)) != 6) return false;
  uint8_t buf[6];
  for (uint8_t& b : buf) b = static_cast<uint8_t>(Wire.read());
  if (Sht31Crc(buf, 2) != buf[2] || Sht31Crc(buf + 3, 2) != buf[5]) return false;
  const uint16_t raw_t = static_cast<uint16_t>((buf[0] << 8) | buf[1]);
  const uint16_t raw_rh = static_cast<uint16_t>((buf[3] << 8) | buf[4]);
  *temp_c = -45.0f + 175.0f * (static_cast<float>(raw_t) / 65535.0f);
  *rh_pct = 100.0f * (static_cast<float>(raw_rh) / 65535.0f);
  return true;
}

static void ApplyLeds(unsigned long now_ms) {
  const bool blink = (now_ms / 500UL) % 2UL == 0UL;
  if (controller.sensor_fault()) {
    digitalWrite(kPinLedGreen, LOW);
    digitalWrite(kPinLedYellow, LOW);
    digitalWrite(kPinLedRed, blink ? HIGH : LOW);
    return;
  }
  switch (controller.level()) {
    case HeatLevel::kSeguro:
      digitalWrite(kPinLedGreen, HIGH); digitalWrite(kPinLedYellow, LOW); digitalWrite(kPinLedRed, LOW); break;
    case HeatLevel::kAtencao:
      digitalWrite(kPinLedGreen, LOW); digitalWrite(kPinLedYellow, HIGH); digitalWrite(kPinLedRed, LOW); break;
    case HeatLevel::kCautelaExtrema:
      digitalWrite(kPinLedGreen, LOW); digitalWrite(kPinLedYellow, blink ? HIGH : LOW); digitalWrite(kPinLedRed, LOW); break;
    case HeatLevel::kPerigo:
      digitalWrite(kPinLedGreen, LOW); digitalWrite(kPinLedYellow, LOW); digitalWrite(kPinLedRed, HIGH); break;
    case HeatLevel::kPerigoExtremo:
      digitalWrite(kPinLedGreen, LOW); digitalWrite(kPinLedYellow, LOW); digitalWrite(kPinLedRed, blink ? HIGH : LOW); break;
  }
}

static void Beep(uint16_t freq_hz, uint16_t ms) {
  tone(kPinBuzzer, freq_hz, ms);
  delay(ms + 80);
}

static void BuzzerPattern() {
  if (controller.sensor_fault()) { Beep(440, 150); Beep(440, 150); return; }
  switch (controller.level()) {
    case HeatLevel::kPerigoExtremo: Beep(880,200); Beep(880,200); Beep(880,200); Beep(880,200); break;
    case HeatLevel::kPerigo: Beep(880,200); Beep(880,200); Beep(880,200); break;
    case HeatLevel::kCautelaExtrema: Beep(660,180); Beep(660,180); break;
    default: break;
  }
}

static bool IsLocalUrl(const char* url) {
  const char* host = std::strstr(url, "://");
  if (host == nullptr) return false;
  host += 3;
  return std::strncmp(host, "192.168.", 8) == 0 || std::strncmp(host, "10.", 3) == 0 ||
         std::strncmp(host, "172.16.", 7) == 0 || std::strncmp(host, "172.17.", 7) == 0 ||
         std::strncmp(host, "172.18.", 7) == 0 || std::strncmp(host, "172.19.", 7) == 0 ||
         std::strncmp(host, "172.2", 5) == 0 || std::strncmp(host, "172.30.", 7) == 0 ||
         std::strncmp(host, "172.31.", 7) == 0 || std::strncmp(host, "localhost", 9) == 0 ||
         std::strncmp(host, "127.", 4) == 0;
}

static void PublishTelemetry() {
  if (!mqtt_client.connected()) return;
  char payload[320];
  std::snprintf(payload, sizeof(payload),
                "{\"deviceId\":\"%s\",\"tempC\":%.1f,\"rhPct\":%.0f,"
                "\"heatIndexC\":%.1f,\"level\":\"%s\",\"sensorFault\":%s,"
                "\"wbgtEstimateC\":%.1f,\"ts\":%lu}",
                DEVICE_NAME, controller.temp_c(), controller.rh_pct(),
                controller.heat_index_c(), LevelName(controller.level()),
                controller.sensor_fault() ? "true" : "false",
                WbgtIndoorEstimateC(controller.temp_c(), controller.rh_pct()),
                static_cast<unsigned long>(millis()));
  mqtt_client.publish(kTopicTelemetry, payload, true);
}

static void SendAlert() {
  char message[256];
  if (controller.sensor_fault()) {
    std::snprintf(message, sizeof(message),
                  "CALOR SEGURO: falha de sensor — sem medicao confiavel. Verifique o SHT31.");
  } else {
    std::snprintf(message, sizeof(message),
                  "CALOR SEGURO: %s — %.1f C, %.0f%% UR, sensacao (indice de calor) %.1f C. Hidrate-se e pause na sombra.",
                  LevelName(controller.level()), controller.temp_c(),
                  controller.rh_pct(), controller.heat_index_c());
  }
  if (mqtt_client.connected()) {
    char payload[384];
    std::snprintf(payload, sizeof(payload),
                  "{\"evento\":\"calor\",\"nivel\":\"%s\",\"falhaSensor\":%s,\"mensagem\":\"%s\"}",
                  LevelName(controller.level()),
                  controller.sensor_fault() ? "true" : "false", message);
    mqtt_client.publish(kTopicAlert, payload, true);
  }
  if (ALERT_WEBHOOK_URL[0] != '\0' && IsLocalUrl(ALERT_WEBHOOK_URL) &&
      WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.setTimeout(3000);
    if (http.begin(ALERT_WEBHOOK_URL)) {
      http.addHeader("Content-Type", "application/json");
      char body[320];
      std::snprintf(body, sizeof(body), "{\"text\":\"%s\"}", message);
      (void)http.POST(reinterpret_cast<uint8_t*>(body), std::strlen(body));
      http.end();
    }
  }
}

// Comandos MQTT (validação estrita — ver simulator/src/telemetry.ts):
// {"action":"silenciar","minutes":15} | {"action":"testar"}
static void OnMqttMessage(char* /*topic*/, uint8_t* payload, unsigned int length) {
  if (length == 0 || length > 512) return;
  char buf[513];
  std::memcpy(buf, payload, length);
  buf[length] = '\0';
  if (std::strstr(buf, "\"silenciar\"") != nullptr) {
    const char* m = std::strstr(buf, "\"minutes\"");
    long minutes = 15;
    if (m != nullptr) minutes = std::strtol(m + 9, nullptr, 10);
    if (minutes > 0 && minutes <= 120) {
      controller.Silence(static_cast<uint16_t>(minutes), millis());
    }
  } else if (std::strstr(buf, "\"testar\"") != nullptr) {
    Beep(660, 150);
    PublishTelemetry();
  }
}

static void ConnectWifi() {
  if (WIFI_SSID[0] == '\0' || WiFi.status() == WL_CONNECTED) return;
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  const unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) delay(500);
}

static void ConnectMqtt() {
  if (MQTT_BROKER[0] == '\0' || mqtt_client.connected()) return;
  if (WiFi.status() != WL_CONNECTED) return;
  mqtt_client.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt_client.setCallback(OnMqttMessage);
  char client_id[32];
  std::snprintf(client_id, sizeof(client_id), "calor-seguro-%06X",
                static_cast<unsigned int>(ESP.getEfuseMac() & 0xFFFFFF));
  if (mqtt_client.connect(client_id, MQTT_USER, MQTT_PASSWORD)) {
    mqtt_client.subscribe(kTopicCommand);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(kPinLedGreen, OUTPUT);
  pinMode(kPinLedYellow, OUTPUT);
  pinMode(kPinLedRed, OUTPUT);
  pinMode(kPinBuzzer, OUTPUT);
  pinMode(kPinButton, INPUT_PULLUP);
  Wire.begin(21, 22);
  digitalWrite(kPinLedGreen, HIGH);
  digitalWrite(kPinLedYellow, HIGH);
  digitalWrite(kPinLedRed, HIGH);
  Beep(660, 120);
  ConnectWifi();
  ConnectMqtt();
}

void loop() {
  const unsigned long now = millis();
  const bool button_down = digitalRead(kPinButton) == LOW;
  if (button_down && !button_was_down) controller.Silence(15, now);
  button_was_down = button_down;

  if (now - last_read_ms >= kReadIntervalMs) {
    last_read_ms = now;
    float temp_c = 0.0f;
    float rh_pct = 0.0f;
    const bool ok = ReadSht31(&temp_c, &rh_pct);
    const bool changed = controller.Feed(ok ? temp_c : -100.0f, ok ? rh_pct : -1.0f, now);
    if (changed) {
      if (controller.sensor_fault() ||
          static_cast<uint8_t>(controller.level()) >= static_cast<uint8_t>(HeatLevel::kAtencao)) {
        SendAlert();
      }
      if (controller.buzzer_active(now)) { BuzzerPattern(); last_buzzer_ms = now; }
      PublishTelemetry();
    }
  }
  if (controller.buzzer_active(now) && now - last_buzzer_ms >= kBuzzerRepeatMs) {
    BuzzerPattern();
    last_buzzer_ms = now;
  }
  ApplyLeds(now);
  if (now - last_history_ms >= kHistoryIntervalMs) {
    last_history_ms = now;
    if (!controller.sensor_fault()) history.Push(controller.heat_index_c());
  }
  if (now - last_telemetry_ms >= kTelemetryIntervalMs) {
    last_telemetry_ms = now;
    ConnectWifi();
    ConnectMqtt();
    PublishTelemetry();
  }
  if (mqtt_client.connected()) mqtt_client.loop();
  delay(50);
}
