// Testes Unity da rede segura + comando MQTT (firmware/src/network.h e
// command.h) — auditoria quíntupla 14/12/2026 (A69): regressão do
// bypass "webhook só local" por prefixo de string, MQTT TLS/credencial,
// parser estrito com o bug do "minutes" e escape JSON do DEVICE_NAME.
#include <unity.h>

#include <cstring>

#include "command.h"
#include "network.h"

using namespace calorseguro;

void setUp() {}
void tearDown() {}

void test_lan_hosts_validos() {
  TEST_ASSERT_TRUE(IsLanHost("192.168.0.100"));
  TEST_ASSERT_TRUE(IsLanHost("10.0.0.5"));
  TEST_ASSERT_TRUE(IsLanHost("172.16.1.1"));
  TEST_ASSERT_TRUE(IsLanHost("172.31.255.1"));
  TEST_ASSERT_TRUE(IsLanHost("127.0.0.1"));
  TEST_ASSERT_TRUE(IsLanHost("localhost"));
  TEST_ASSERT_TRUE(IsLanHost("broker.local"));
  TEST_ASSERT_TRUE(IsLanHost("casa-1.local"));
}

void test_lan_hosts_adversariais() {
  // Os hostnames do bypass original (prefixo de string aceitava todos).
  TEST_ASSERT_FALSE(IsLanHost("192.168.evil.example"));
  TEST_ASSERT_FALSE(IsLanHost("10.evil.example"));
  TEST_ASSERT_FALSE(IsLanHost("127.evil.example"));
  TEST_ASSERT_FALSE(IsLanHost("localhost.evil.example"));
  TEST_ASSERT_FALSE(IsLanHost("172.2.0.1"));    // público (prefixo 172.2)
  TEST_ASSERT_FALSE(IsLanHost("172.200.0.1"));  // público
  TEST_ASSERT_FALSE(IsLanHost("172.15.0.1"));
  TEST_ASSERT_FALSE(IsLanHost("172.32.0.1"));
  TEST_ASSERT_FALSE(IsLanHost("8.8.8.8"));
  TEST_ASSERT_FALSE(IsLanHost("192.169.0.1"));
  TEST_ASSERT_FALSE(IsLanHost("evil.local.example.com"));
  TEST_ASSERT_FALSE(IsLanHost(".local"));
  TEST_ASSERT_FALSE(IsLanHost("-casa.local"));
  TEST_ASSERT_FALSE(IsLanHost("192.168.0.999"));
  TEST_ASSERT_FALSE(IsLanHost("192.168.0.1.evil.example"));
  TEST_ASSERT_FALSE(IsLanHost("010.0.0.1"));  // octal p/ resolvedor: 8.0.0.1
  TEST_ASSERT_FALSE(IsLanHost(" 10.0.0.1"));
  TEST_ASSERT_FALSE(IsLanHost("+10.0.0.1"));
  TEST_ASSERT_FALSE(IsLanHost("10.0.0.1 "));
  TEST_ASSERT_FALSE(IsLanHost("localhost."));
  TEST_ASSERT_FALSE(IsLanHost(""));
  TEST_ASSERT_FALSE(IsLanHost(nullptr));
}

void test_webhook_so_local() {
  TEST_ASSERT_TRUE(IsLocalWebhookUrl("http://192.168.0.10/hook", false));
  TEST_ASSERT_TRUE(IsLocalWebhookUrl("http://10.0.0.5:8123/hook", false));
  TEST_ASSERT_TRUE(IsLocalWebhookUrl("http://172.31.0.5/hook", false));
  TEST_ASSERT_TRUE(IsLocalWebhookUrl("http://localhost:8123/hook", false));
  TEST_ASSERT_TRUE(IsLocalWebhookUrl("http://casa.local/hook", false));
  TEST_ASSERT_TRUE(IsLocalWebhookUrl("https://192.168.0.10/hook", true));
  // https sem CA reprova (nunca setInsecure).
  TEST_ASSERT_FALSE(IsLocalWebhookUrl("https://192.168.0.10/hook", false));
  // Bypass original, um por um:
  TEST_ASSERT_FALSE(IsLocalWebhookUrl("http://192.168.evil.example/hook", false));
  TEST_ASSERT_FALSE(IsLocalWebhookUrl("http://10.evil.example/hook", false));
  TEST_ASSERT_FALSE(IsLocalWebhookUrl("http://127.evil.example/hook", false));
  TEST_ASSERT_FALSE(IsLocalWebhookUrl("http://localhost.evil.example/hook", false));
  TEST_ASSERT_FALSE(IsLocalWebhookUrl("http://172.2.0.1/hook", false));
  TEST_ASSERT_FALSE(IsLocalWebhookUrl("http://172.200.0.1/hook", false));
  // Userinfo: host conferido tem que ser o host real da conexão.
  TEST_ASSERT_FALSE(IsLocalWebhookUrl("http://" "192.168.0.1" "@evil.example/hook", false));
  TEST_ASSERT_FALSE(IsLocalWebhookUrl("http://192.168.0.1:80" "@evil.example/hook", false));
  TEST_ASSERT_FALSE(IsLocalWebhookUrl("http://usuario" ":senha@192.168.0.1/hook", false));
  TEST_ASSERT_FALSE(IsLocalWebhookUrl("https://example.com/hook", true));
  TEST_ASSERT_FALSE(IsLocalWebhookUrl("file:///etc/passwd", false));
  TEST_ASSERT_FALSE(IsLocalWebhookUrl("http://192.168.0.1:99999/hook", false));
  TEST_ASSERT_FALSE(IsLocalWebhookUrl("http://192.168.0.1:abc/hook", false));
  TEST_ASSERT_FALSE(IsLocalWebhookUrl("http:///hook", false));
  TEST_ASSERT_FALSE(IsLocalWebhookUrl("192.168.0.1/hook", false));
}

void test_mqtt_config() {
  // LAN sem TLS: aceito (broker doméstico), com ou sem credencial.
  TEST_ASSERT_TRUE(MqttConfigAllowed("192.168.0.100", false, false, "", ""));
  TEST_ASSERT_TRUE(MqttConfigAllowed("broker.local", false, false, "dev1", "segredo"));
  // Remoto sem TLS: recusado mesmo com credencial.
  TEST_ASSERT_FALSE(MqttConfigAllowed("broker.example.com", false, false, "dev1", "segredo"));
  TEST_ASSERT_FALSE(MqttConfigAllowed("8.8.8.8", false, false, "dev1", "segredo"));
  TEST_ASSERT_FALSE(MqttConfigAllowed("192.168.evil.example", false, false, "", ""));
  // TLS: exige CA E credencial por dispositivo (nunca anônimo remoto).
  TEST_ASSERT_TRUE(MqttConfigAllowed("broker.example.com", true, true, "dev1", "segredo"));
  TEST_ASSERT_FALSE(MqttConfigAllowed("broker.example.com", true, false, "dev1", "segredo"));
  TEST_ASSERT_FALSE(MqttConfigAllowed("broker.example.com", true, true, "", ""));
  TEST_ASSERT_FALSE(MqttConfigAllowed("broker.example.com", true, true, "dev1", ""));
  TEST_ASSERT_FALSE(MqttConfigAllowed("", false, false, "", ""));
}

void test_comando_mqtt_estrito() {
  // O caso do bug: minutes tem que ser lido (antes virava 0 e recusava).
  ParsedCommand p = ParseMqttCommand("{\"action\":\"silenciar\",\"minutes\":15}");
  TEST_ASSERT_EQUAL_INT(static_cast<int>(MqttCommand::kSilence), static_cast<int>(p.command));
  TEST_ASSERT_EQUAL_INT(15, p.minutes);
  p = ParseMqttCommand("{ \"minutes\" : 30 , \"action\" : \"silenciar\" }");
  TEST_ASSERT_EQUAL_INT(static_cast<int>(MqttCommand::kSilence), static_cast<int>(p.command));
  TEST_ASSERT_EQUAL_INT(30, p.minutes);
  p = ParseMqttCommand("{\"action\":\"testar\"}");
  TEST_ASSERT_EQUAL_INT(static_cast<int>(MqttCommand::kTest), static_cast<int>(p.command));
  // Adversariais: nada disso pode virar ação.
  const char* invalidos[] = {
      "{\"action\":\"desligar\"}",
      "{\"action\":\"silenciar\"}",                       // minutes obrigatório
      "{\"action\":\"silenciar\",\"minutes\":0}",
      "{\"action\":\"silenciar\",\"minutes\":121}",
      "{\"action\":\"silenciar\",\"minutes\":-5}",
      "{\"action\":\"silenciar\",\"minutes\":15.5}",
      "{\"action\":\"silenciar\",\"minutes\":\"15\"}",
      "{\"action\":\"silenciar\",\"minutes\":015}",
      "{\"action\":\"testar\",\"minutes\":5}",
      "{\"action\":\"testar\",\"extra\":1}",
      "{\"action\":\"testar\",\"action\":\"silenciar\",\"minutes\":5}",
      "{\"minutes\":15}",
      "{}",
      "silenciar",
      "xx{\"action\":\"testar\"}",
      "{\"action\":\"testar\"}lixo",
      "{\"action\":\"silenciar\",\"minutes\":15",  // truncado
      "{\"action\":\"silenciar\",\"minutes\":15,}",
      "{'action':'testar'}",
      "",
  };
  for (const char* invalido : invalidos) {
    TEST_ASSERT_EQUAL_INT(static_cast<int>(MqttCommand::kInvalid),
                          static_cast<int>(ParseMqttCommand(invalido).command));
  }
}

void test_json_escape_device_name() {
  char out[128];
  JsonEscape("galpao \"1\"\\fundo", out, sizeof(out));
  TEST_ASSERT_EQUAL_STRING("galpao \\\"1\\\"\\\\fundo", out);
  JsonEscape("linha\nnova\t", out, sizeof(out));
  TEST_ASSERT_EQUAL_STRING("linha\\u000anova\\u0009", out);
  JsonEscape("galpao", out, sizeof(out));
  TEST_ASSERT_EQUAL_STRING("galpao", out);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_lan_hosts_validos);
  RUN_TEST(test_lan_hosts_adversariais);
  RUN_TEST(test_webhook_so_local);
  RUN_TEST(test_mqtt_config);
  RUN_TEST(test_comando_mqtt_estrito);
  RUN_TEST(test_json_escape_device_name);
  return UNITY_END();
}
