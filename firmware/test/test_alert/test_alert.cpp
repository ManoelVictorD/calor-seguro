// Testes Unity — máquina de alerta (persistência, histerese, falha, silêncio).
#include <unity.h>

#include "alert.h"

using namespace calorseguro;

void setUp() {}
void tearDown() {}

static void test_config_valida_e_invalida() {
  TEST_ASSERT_TRUE(ValidateAlertConfig(AlertConfig()));
  AlertConfig c; c.fault_after_invalid = 0;
  TEST_ASSERT_FALSE(ValidateAlertConfig(c));
}
static void test_perigo_sobe_imediato() {
  AlertController a;
  TEST_ASSERT_TRUE(a.Feed(40.0f, 30.0f, 0));  // índice ~43 °C = perigo
  TEST_ASSERT_EQUAL_INT(3, static_cast<int>(a.level()));
  TEST_ASSERT_TRUE(a.buzzer_active(0));
}
static void test_atencao_exige_persistencia() {
  AlertController a;
  a.Feed(28.0f, 60.0f, 0);  // índice ~29 °C = atenção (candidata)
  TEST_ASSERT_EQUAL_INT(0, static_cast<int>(a.level()));
  a.Feed(28.0f, 60.0f, 60000);
  TEST_ASSERT_EQUAL_INT(0, static_cast<int>(a.level()));
  TEST_ASSERT_TRUE(a.Feed(28.0f, 60.0f, 120000));
  TEST_ASSERT_EQUAL_INT(1, static_cast<int>(a.level()));
  TEST_ASSERT_FALSE(a.buzzer_active(120000));  // atenção não apita
}
static void test_pico_curto_nao_dispara() {
  AlertController a;
  a.Feed(32.0f, 55.0f, 0);       // cautela extrema candidata
  a.Feed(24.0f, 50.0f, 30000);   // voltou ao seguro antes de persistir
  a.Feed(24.0f, 50.0f, 300000);
  TEST_ASSERT_EQUAL_INT(0, static_cast<int>(a.level()));
}
static void test_descida_com_histerese_e_persistencia() {
  AlertController a;
  a.Feed(40.0f, 30.0f, 0);            // perigo
  a.Feed(24.0f, 50.0f, 60000);        // seguro candidato
  TEST_ASSERT_EQUAL_INT(3, static_cast<int>(a.level()));
  a.Feed(24.0f, 50.0f, 60000 + 299000);
  TEST_ASSERT_EQUAL_INT(3, static_cast<int>(a.level()));
  TEST_ASSERT_TRUE(a.Feed(24.0f, 50.0f, 60000 + 300000));
  TEST_ASSERT_EQUAL_INT(0, static_cast<int>(a.level()));
}
static void test_fronteira_nao_pisca() {
  AlertController a;
  a.Feed(40.0f, 30.0f, 0);  // perigo (limiar 39,4; histerese 1 °C)
  // Índice ~38,8 (abaixo do limiar, acima de 38,4): não desce.
  for (uint32_t t = 60000; t <= 900000; t += 60000) a.Feed(35.0f, 45.0f, t);
  TEST_ASSERT_EQUAL_INT(3, static_cast<int>(a.level()));
}
static void test_falha_sensor_tres_invalidas() {
  AlertController a;
  a.Feed(-100.0f, -1.0f, 0);
  a.Feed(-100.0f, -1.0f, 10000);
  TEST_ASSERT_FALSE(a.sensor_fault());
  TEST_ASSERT_TRUE(a.Feed(-100.0f, -1.0f, 20000));
  TEST_ASSERT_TRUE(a.sensor_fault());
  TEST_ASSERT_TRUE(a.buzzer_active(20000));
}
static void test_falha_limpa_com_leitura_valida() {
  AlertController a;
  for (int i = 0; i < 3; i++) a.Feed(-100.0f, -1.0f, i * 10000);
  TEST_ASSERT_TRUE(a.sensor_fault());
  a.Feed(25.0f, 50.0f, 40000);
  TEST_ASSERT_FALSE(a.sensor_fault());
  TEST_ASSERT_EQUAL_UINT32(0, a.invalid_streak());
}
static void test_silencio_teto_e_expiracao() {
  AlertController a;
  a.Feed(40.0f, 30.0f, 0);
  TEST_ASSERT_EQUAL_UINT16(30, a.Silence(90, 0));  // teto 30 min
  TEST_ASSERT_FALSE(a.buzzer_active(60000));
  TEST_ASSERT_TRUE(a.buzzer_active(31U * 60000U));  // expirou sozinho
}
static void test_silencio_extremo_teto_menor() {
  AlertController a;
  a.Feed(40.0f, 60.0f, 0);  // perigo extremo
  TEST_ASSERT_EQUAL_INT(4, static_cast<int>(a.level()));
  TEST_ASSERT_EQUAL_UINT16(10, a.Silence(30, 0));
}
static void test_exposicao_acumula_por_nivel() {
  AlertController a;
  a.Feed(40.0f, 30.0f, 0);
  a.Feed(40.0f, 30.0f, 10U * 60000U);
  a.Feed(40.0f, 30.0f, 25U * 60000U);
  TEST_ASSERT_EQUAL_UINT32(25, a.exposure_minutes(HeatLevel::kPerigo));
  a.ResetExposure();
  TEST_ASSERT_EQUAL_UINT32(0, a.exposure_minutes(HeatLevel::kPerigo));
}
static void test_relogio_para_tras_nao_quebra() {
  AlertController a;
  a.Feed(25.0f, 50.0f, 100000);
  a.Feed(25.0f, 50.0f, 50000);
  TEST_ASSERT_EQUAL_INT(0, static_cast<int>(a.level()));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_config_valida_e_invalida);
  RUN_TEST(test_perigo_sobe_imediato);
  RUN_TEST(test_atencao_exige_persistencia);
  RUN_TEST(test_pico_curto_nao_dispara);
  RUN_TEST(test_descida_com_histerese_e_persistencia);
  RUN_TEST(test_fronteira_nao_pisca);
  RUN_TEST(test_falha_sensor_tres_invalidas);
  RUN_TEST(test_falha_limpa_com_leitura_valida);
  RUN_TEST(test_silencio_teto_e_expiracao);
  RUN_TEST(test_silencio_extremo_teto_menor);
  RUN_TEST(test_exposicao_acumula_por_nivel);
  RUN_TEST(test_relogio_para_tras_nao_quebra);
  return UNITY_END();
}
