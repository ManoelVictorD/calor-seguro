// Testes Unity — matemática do calor (valores de referência: tabela do
// NWS / Rothfusz; tolerâncias refletem arredondamento da tabela).
#include <unity.h>

#include <cmath>
#include <limits>

#include "heat.h"

using namespace calorseguro;

void setUp() {}
void tearDown() {}

static void test_config_padrao_valida() { TEST_ASSERT_TRUE(ValidateHeatConfig(HeatConfig())); }
static void test_config_desordenada_invalida() {
  HeatConfig c; c.perigo_c = 30.0f; TEST_ASSERT_FALSE(ValidateHeatConfig(c));
}
static void test_config_nan_invalida() {
  HeatConfig c; c.atencao_c = std::numeric_limits<float>::quiet_NaN();
  TEST_ASSERT_FALSE(ValidateHeatConfig(c));
}
static void test_leitura_plausivel() {
  TEST_ASSERT_TRUE(IsPlausibleReading(40.0f, 30.0f));
  TEST_ASSERT_TRUE(IsPlausibleReading(-10.0f, 0.0f));
  TEST_ASSERT_TRUE(IsPlausibleReading(60.0f, 100.0f));
}
static void test_leitura_implausivel() {
  TEST_ASSERT_FALSE(IsPlausibleReading(61.0f, 50.0f));
  TEST_ASSERT_FALSE(IsPlausibleReading(30.0f, 101.0f));
  TEST_ASSERT_FALSE(IsPlausibleReading(-100.0f, -1.0f));
  TEST_ASSERT_FALSE(IsPlausibleReading(std::numeric_limits<float>::quiet_NaN(), 50.0f));
}
static void test_indice_nws_90f_70() {  // 32,2 °C / 70% ≈ 41,0 °C
  TEST_ASSERT_FLOAT_WITHIN(1.0f, 41.0f, HeatIndexC(32.2f, 70.0f));
}
static void test_indice_mg_40c_30() {  // onda de calor MG: 40 °C / 30%
  TEST_ASSERT_FLOAT_WITHIN(1.0f, 43.1f, HeatIndexC(40.0f, 30.0f));
}
static void test_indice_umidade_pesa() {
  TEST_ASSERT_GREATER_THAN(HeatIndexC(35.0f, 40.0f), HeatIndexC(35.0f, 80.0f));
}
static void test_indice_abaixo_80f_formula_simples() {
  TEST_ASSERT_FLOAT_WITHIN(0.6f, 24.9f, HeatIndexC(25.0f, 50.0f));
}
static void test_indice_extremo() {
  TEST_ASSERT_GREATER_THAN(51.7f, HeatIndexC(40.0f, 60.0f));
}
static void test_ponto_orvalho() {
  TEST_ASSERT_FLOAT_WITHIN(0.4f, 18.4f, DewPointC(30.0f, 50.0f));
  TEST_ASSERT_FLOAT_WITHIN(0.4f, 30.0f, DewPointC(30.0f, 100.0f));
}
static void test_bulbo_umido() {
  TEST_ASSERT_FLOAT_WITHIN(0.6f, 22.3f, WetBulbC(30.0f, 50.0f));
  TEST_ASSERT_LESS_THAN(30.0f, WetBulbC(30.0f, 50.0f));
}
static void test_umidade_absoluta() {
  TEST_ASSERT_FLOAT_WITHIN(1.0f, 15.2f, AbsoluteHumidityGM3(30.0f, 50.0f));
}
static void test_wbgt_estimado_entre_bulbo_e_ar() {
  const float w = WbgtIndoorEstimateC(40.0f, 30.0f);
  TEST_ASSERT_GREATER_THAN(WetBulbC(40.0f, 30.0f), w);
  TEST_ASSERT_LESS_THAN(40.0f, w);
  TEST_ASSERT_FLOAT_WITHIN(0.6f, 30.1f, w);
}
static void test_niveis_fronteiras() {
  TEST_ASSERT_EQUAL_INT(0, static_cast<int>(LevelFor(26.6f)));
  TEST_ASSERT_EQUAL_INT(1, static_cast<int>(LevelFor(26.7f)));
  TEST_ASSERT_EQUAL_INT(2, static_cast<int>(LevelFor(32.2f)));
  TEST_ASSERT_EQUAL_INT(3, static_cast<int>(LevelFor(39.4f)));
  TEST_ASSERT_EQUAL_INT(4, static_cast<int>(LevelFor(51.7f)));
}
static void test_nivel_nan_seguro_mas_falha_e_outra_camada() {
  TEST_ASSERT_EQUAL_INT(0, static_cast<int>(LevelFor(std::numeric_limits<float>::quiet_NaN())));
}
static void test_hidratacao_e_pausa_monotonicas() {
  TEST_ASSERT_GREATER_THAN(HydrationIntervalMin(HeatLevel::kPerigo),
                           HydrationIntervalMin(HeatLevel::kSeguro));
  TEST_ASSERT_GREATER_THAN(RestMinutesPerHour(HeatLevel::kSeguro),
                           RestMinutesPerHour(HeatLevel::kPerigoExtremo));
}
static void test_limiares() {
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 39.4f, LevelThresholdC(HeatLevel::kPerigo));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_config_padrao_valida);
  RUN_TEST(test_config_desordenada_invalida);
  RUN_TEST(test_config_nan_invalida);
  RUN_TEST(test_leitura_plausivel);
  RUN_TEST(test_leitura_implausivel);
  RUN_TEST(test_indice_nws_90f_70);
  RUN_TEST(test_indice_mg_40c_30);
  RUN_TEST(test_indice_umidade_pesa);
  RUN_TEST(test_indice_abaixo_80f_formula_simples);
  RUN_TEST(test_indice_extremo);
  RUN_TEST(test_ponto_orvalho);
  RUN_TEST(test_bulbo_umido);
  RUN_TEST(test_umidade_absoluta);
  RUN_TEST(test_wbgt_estimado_entre_bulbo_e_ar);
  RUN_TEST(test_niveis_fronteiras);
  RUN_TEST(test_nivel_nan_seguro_mas_falha_e_outra_camada);
  RUN_TEST(test_hidratacao_e_pausa_monotonicas);
  RUN_TEST(test_limiares);
  return UNITY_END();
}
