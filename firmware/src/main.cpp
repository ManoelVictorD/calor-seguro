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
// - Webhook só para endereço local validado por parse estrito de host
//   (IPv4 privado/loopback literal, localhost exato ou *.local; nunca
//   prefixo de string, nunca userinfo — ver network.h).
// - MQTT no padrão seguro (ESP-09): TLS 8883 com CA (sem setInsecure) e
//   credencial por dispositivo, fail-closed sem CA/credencial; texto
//   claro 1883 só na bancada local explícita, sem credencial e sem
//   comando (sem subscribe). Quem publica no tópico de comando pode
//   silenciar o buzzer por minutos — restrinja o tópico por ACL no
//   broker (ver secrets.h.example).
// - Alimentação 5 V USB; sensor longe de sol direto e de fonte de calor.
//
// Pinos (docs/fiacao.md):
//   SHT31 SDA -> GPIO 21 | SCL -> GPIO 22 (I2C, endereço 0x44)
//   LED verde -> GPIO 2 | LED amarelo -> GPIO 4 | LED vermelho -> GPIO 5
//   Buzzer -> GPIO 25 | Botão silenciar -> GPIO 0
#include <Arduino.h>
#include <esp_task_wdt.h>
#include <Preferences.h>
#include "esp09_guard.h"
#include "esp09_ota.h"
#include <HTTPClient.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <Wire.h>

#include <cstdio>
#include <cstring>

#include "alert.h"
#include "command.h"
#include "heat.h"
#include "history.h"
#include "network.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#define WIFI_SSID ""
#define WIFI_PASSWORD ""
#define MQTT_BROKER "" // padrão seguro: sem broker até configurar em secrets.h
#define MQTT_PORT 8883
#define MQTT_USER ""
#define MQTT_PASSWORD ""
#define MQTT_USE_TLS 1
#define MQTT_CA_CERT ""
#define MQTT_BENCH_PLAINTEXT_LOCAL 0
#define ALERT_WEBHOOK_URL ""
#define WEBHOOK_CA_CERT ""
#define DEVICE_NAME "galpao"
#endif

// secrets.h antigo (sem os campos novos) continua compilando, mas o
// padrão é SEGURO: TLS ligado na 8883; sem CA/credencial o MQTT é
// recusado (fail-closed) e o alerta local continua. Configuração antiga
// em claro (1883 com credencial) também é recusada — ver secrets.h.example.
#ifndef MQTT_USE_TLS
#define MQTT_USE_TLS 1
#endif
#ifndef MQTT_CA_CERT
#define MQTT_CA_CERT ""
#endif
#ifndef MQTT_BENCH_PLAINTEXT_LOCAL
#define MQTT_BENCH_PLAINTEXT_LOCAL 0
#endif
#ifndef WEBHOOK_CA_CERT
#define WEBHOOK_CA_CERT ""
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
static constexpr const char* kTopicStatus = "calor-seguro/status";
// QoS declarado (A127, ESP-09): will e subscribe de comando em QoS 1
// (pelo menos uma vez); publish do PubSubClient é QoS 0 por limite da
// biblioteca, compensado pela telemetria periódica retida.
static constexpr uint8_t kMqttQosWill = 1;
static constexpr uint8_t kMqttQosSubscribe = 1;
static constexpr unsigned long kReadIntervalMs = 10000UL;
static constexpr unsigned long kTelemetryIntervalMs = 60000UL;
static constexpr unsigned long kHistoryIntervalMs = 5UL * 60000UL;
static constexpr unsigned long kBuzzerRepeatMs = 60000UL;

static WiFiClient wifi_client;
static WiFiClientSecure wifi_client_secure;
static PubSubClient mqtt_client(wifi_client);
static bool mqtt_config_ok = false;
static MqttTransport mqtt_transport = MqttTransport::kRefused;
static bool webhook_config_ok = false;
static unsigned long next_wifi_attempt_ms = 0;
static unsigned long next_mqtt_attempt_ms = 0;
static unsigned long mqtt_backoff_ms = 15000UL;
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

// Rede segura (ESP-09): MQTT só TLS 8883 com CA + credencial,
// fail-closed; bancada em claro explícita nunca assina comando.
// Configuração recusada desliga só a rede — o alerta local continua.
static void ValidateNetworkConfig() {
  mqtt_transport = MqttTransportDecision(
      MQTT_USE_TLS != 0, MQTT_BENCH_PLAINTEXT_LOCAL != 0,
      MQTT_CA_CERT[0] != '\0', MQTT_USER[0] != '\0',
      MQTT_PASSWORD[0] != '\0', IsLanHost(MQTT_BROKER), MQTT_PORT);
  mqtt_config_ok = MQTT_BROKER[0] != '\0' &&
                   mqtt_transport != MqttTransport::kRefused;
  if (mqtt_config_ok && mqtt_transport == MqttTransport::kTls) {
    wifi_client_secure.setCACert(MQTT_CA_CERT);
    wifi_client_secure.setHandshakeTimeout(5);
    mqtt_client.setClient(wifi_client_secure);
  }
  if (mqtt_config_ok && mqtt_transport == MqttTransport::kBenchPlaintext) {
    Serial.println("calor-seguro: BANCADA MQTT em texto claro (1883, sem credencial/comando) — modo inseguro, só para teste local.");
  }
  if (!mqtt_config_ok && MQTT_BROKER[0] != '\0') {
    Serial.println("calor-seguro: MQTT recusado — padrão seguro é TLS 8883 com MQTT_CA_CERT e MQTT_USER/MQTT_PASSWORD por dispositivo (sem setInsecure).");
  }
  webhook_config_ok = ALERT_WEBHOOK_URL[0] != '\0' &&
                      IsLocalWebhookUrl(ALERT_WEBHOOK_URL, WEBHOOK_CA_CERT[0] != '\0');
  if (!webhook_config_ok && ALERT_WEBHOOK_URL[0] != '\0') {
    Serial.println("calor-seguro: webhook recusado — só endereço local (https exige WEBHOOK_CA_CERT).");
  }
}

static void PublishTelemetry() {
  if (!mqtt_client.connected()) return;
  char device[128];
  JsonEscape(DEVICE_NAME, device, sizeof(device));
  char payload[384];
  std::snprintf(payload, sizeof(payload),
                "{\"deviceId\":\"%s\",\"tempC\":%.1f,\"rhPct\":%.0f,"
                "\"heatIndexC\":%.1f,\"level\":\"%s\",\"sensorFault\":%s,"
                "\"wbgtEstimateC\":%.1f,\"ts\":%lu}",
                device, controller.temp_c(), controller.rh_pct(),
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
  char escaped[768];
  JsonEscape(message, escaped, sizeof(escaped));
  if (mqtt_client.connected()) {
    char payload[896];
    std::snprintf(payload, sizeof(payload),
                  "{\"evento\":\"calor\",\"nivel\":\"%s\",\"falhaSensor\":%s,\"mensagem\":\"%s\"}",
                  LevelName(controller.level()),
                  controller.sensor_fault() ? "true" : "false", escaped);
    mqtt_client.publish(kTopicAlert, payload, true);
  }
  if (webhook_config_ok && WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.setConnectTimeout(3000);
    http.setTimeout(3000);
    bool begun = false;
    WiFiClientSecure secure;
    if (std::strncmp(ALERT_WEBHOOK_URL, "https://", 8) == 0) {
      secure.setCACert(WEBHOOK_CA_CERT);
      secure.setHandshakeTimeout(5);
      begun = http.begin(secure, ALERT_WEBHOOK_URL);
    } else {
      begun = http.begin(ALERT_WEBHOOK_URL);
    }
    if (begun) {
      http.addHeader("Content-Type", "application/json");
      char body[800];
      std::snprintf(body, sizeof(body), "{\"text\":\"%s\"}", escaped);
      (void)http.POST(reinterpret_cast<uint8_t*>(body), std::strlen(body));
    }
    http.end();
  }
}

// Comandos MQTT (parser estrito em command.h, espelhando o simulador):
// {"action":"silenciar","minutes":15} | {"action":"testar"}
// Chave extra/duplicada, tipo errado ou ação desconhecida = nada acontece.
static void OnMqttMessage(char* /*topic*/, uint8_t* payload, unsigned int length) {
  if (length == 0 || length > 512) return;
  char buf[513];
  std::memcpy(buf, payload, length);
  buf[length] = '\0';
  const ParsedCommand parsed = ParseMqttCommand(buf);
  if (parsed.command == MqttCommand::kSilence) {
    controller.Silence(static_cast<uint16_t>(parsed.minutes), millis());
  } else if (parsed.command == MqttCommand::kTest) {
    Beep(660, 150);
    PublishTelemetry();
  }
}

// Rede NUNCA bloqueia o alerta: Wi-Fi é máquina de estados (1 tentativa
// a cada 30 s, begin assíncrono) e MQTT tem backoff com socket de 2 s.
// O ConnectWifi antigo esperava até 15 s em loop a cada minuto —
// durante a espera, sensor/buzzer/LED ficavam atrasados. Residual
// honesto: o connect do PubSubClient ainda pode bloquear até o timeout
// do socket (2 s) numa tentativa; a amostragem de 10 s não é perdida
// (o próximo ciclo lê o sensor), mas o buzzer pode atrasar até ~2 s.
static void ConnectNetwork() {
  if (WIFI_SSID[0] == '\0') return;  // modo só local
  const unsigned long now = millis();
  if (WiFi.status() != WL_CONNECTED) {
    if (now < next_wifi_attempt_ms) return;
    next_wifi_attempt_ms = now + 30000UL;
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    return;
  }
  if (!mqtt_config_ok || mqtt_client.connected()) return;
  if (now < next_mqtt_attempt_ms) return;
  mqtt_client.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt_client.setCallback(OnMqttMessage);
  mqtt_client.setSocketTimeout(2);
  char client_id[32];
  std::snprintf(client_id, sizeof(client_id), "calor-seguro-%06X",
                static_cast<unsigned int>(ESP.getEfuseMac() & 0xFFFFFF));
  // LWT (A127, ESP-09): queda do aparelho vira "offline" retido no
  // broker; ao conectar, "online" retido substitui.
  const bool connected = MQTT_USER[0] != '\0'
      ? mqtt_client.connect(client_id, MQTT_USER, MQTT_PASSWORD,
                            kTopicStatus, kMqttQosWill, true, "offline")
      : mqtt_client.connect(client_id, kTopicStatus, kMqttQosWill, true,
                            "offline");
  if (connected) {
    mqtt_client.publish(kTopicStatus, "online", true);
    mqtt_backoff_ms = 15000UL;
    // Comando só sobre TLS autenticado: na bancada em claro, sem subscribe.
    if (MqttCommandAllowed(mqtt_transport)) {
      mqtt_client.subscribe(kTopicCommand, kMqttQosSubscribe);
    }
  } else {
    next_mqtt_attempt_ms = now + mqtt_backoff_ms;
    if (mqtt_backoff_ms < 60000UL) mqtt_backoff_ms *= 2;
  }
}

// ESP-09 (2026-12-21): sequencia monotonica de versao persistida em
// NVS (anti-rollback). Downgrade detectado na partida fica registrado
// e sinalizado; a recusa na instalacao exige OTA assinado A/B e
// secure boot em hardware, aberto nomeado em docs/ESPECIALISTAS.md.
// O alerta local nunca e desligado por isto: aparelho de seguranca
// mudo e pior que aparelho em versao antiga sinalizada.
static constexpr uint32_t kFirmwareSeqEsp09 = 2;
static bool g_downgrade_detectado_esp09 = false;
static uint8_t g_medicao_esp09[32] = {};
static void VerificarAntiRollbackEsp09() {
  Preferences prefs_esp09;
  prefs_esp09.begin("esp09", false);
  const uint32_t persistida = prefs_esp09.getUInt("fw_seq", 0);
  if (calorseguro::DecidirVersao(kFirmwareSeqEsp09, persistida) ==
      calorseguro::DecisaoVersao::kDowngradeRecusado) {
    g_downgrade_detectado_esp09 = true;
    Serial.println("ESP-09: downgrade recusado, sequencia persistida maior");
  }
  // A sequencia persistida so avanca na confirmacao de saude da
  // imagem (Esp09OtaSaudeTick no loop): imagem nova que nao
  // confirma retorna a anterior sem virar downgrade.
  prefs_esp09.end();
  Serial.printf("ESP-09: sequencia %u, downgrade detectado: %s\n",
                static_cast<unsigned>(kFirmwareSeqEsp09),
                g_downgrade_detectado_esp09 ? "sim" : "nao");
  char particao_esp09[17] = "desconhecida";
  uint8_t hash_imagem_esp09[32] = {};
  calorseguro::ota_aparelho::ParticaoAtiva(particao_esp09, sizeof(particao_esp09));
  calorseguro::ota_aparelho::HashImagemAtiva(hash_imagem_esp09);
  calorseguro::MedirFirmwareCompleta("calor-seguro", kFirmwareSeqEsp09, "producao",
                              particao_esp09, hash_imagem_esp09,
                              g_medicao_esp09);
  Serial.printf("ESP-09: medicao %02x%02x%02x%02x\n", g_medicao_esp09[0],
                g_medicao_esp09[1], g_medicao_esp09[2], g_medicao_esp09[3]);
}

void setup() {
  // Watchdog de tarefa (ESP-09): loop travado por mais de 30 s
  // reinicia o aparelho em vez de congelar o alerta local.
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  esp_task_wdt_config_t wdt_cfg_esp09 = {.timeout_ms = 30000,
                                         .idle_core_mask = 0,
                                         .trigger_panic = true};
  esp_task_wdt_init(&wdt_cfg_esp09);
#else
  esp_task_wdt_init(30, true);
#endif
  esp_task_wdt_add(nullptr);
  VerificarAntiRollbackEsp09();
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
  ValidateNetworkConfig();
  ConnectNetwork();
}

void loop() {
  calorseguro::ota_aparelho::Esp09OtaSaudeTick(kFirmwareSeqEsp09);
  esp_task_wdt_reset();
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
  ConnectNetwork();
  if (now - last_telemetry_ms >= kTelemetryIntervalMs) {
    last_telemetry_ms = now;
    PublishTelemetry();
  }
  if (mqtt_client.connected()) mqtt_client.loop();
  delay(50);
}
