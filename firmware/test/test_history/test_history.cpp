// Testes Unity — histórico em anel de 24 h.
#include <unity.h>

#include <limits>

#include "history.h"

using namespace calorseguro;

void setUp() {}
void tearDown() {}

static void test_vazio() {
  HeatHistory h;
  TEST_ASSERT_EQUAL_UINT(0, h.size());
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, h.Max());
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, h.TrendPerHour());
}
static void test_push_e_ordem() {
  HeatHistory h;
  h.Push(30.0f); h.Push(35.0f); h.Push(28.0f);
  TEST_ASSERT_EQUAL_UINT(3, h.size());
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 30.0f, h.At(0));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 28.0f, h.At(2));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 35.0f, h.Max());
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 28.0f, h.Min());
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 31.0f, h.Mean());
}
static void test_anel_sobrescreve_mais_antiga() {
  HeatHistory h;
  for (int i = 0; i < 300; i++) h.Push(static_cast<float>(i));
  TEST_ASSERT_EQUAL_UINT(288, h.size());
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 12.0f, h.At(0));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 299.0f, h.At(287));
}
static void test_amostras_acima_limiar() {
  HeatHistory h;
  h.Push(30.0f); h.Push(40.0f); h.Push(39.4f); h.Push(20.0f);
  TEST_ASSERT_EQUAL_UINT(2, h.SamplesAtOrAbove(39.4f));
}
static void test_tendencia_subindo() {
  HeatHistory h;
  for (int i = 0; i < 13; i++) h.Push(30.0f + static_cast<float>(i) * 0.5f);
  // +0,5 °C a cada 5 min = +6 °C/h.
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 6.0f, h.TrendPerHour());
}
static void test_nan_ignorado_e_clear() {
  HeatHistory h;
  h.Push(std::numeric_limits<float>::quiet_NaN());
  TEST_ASSERT_EQUAL_UINT(0, h.size());
  h.Push(30.0f);
  h.Clear();
  TEST_ASSERT_EQUAL_UINT(0, h.size());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_vazio);
  RUN_TEST(test_push_e_ordem);
  RUN_TEST(test_anel_sobrescreve_mais_antiga);
  RUN_TEST(test_amostras_acima_limiar);
  RUN_TEST(test_tendencia_subindo);
  RUN_TEST(test_nan_ignorado_e_clear);
  return UNITY_END();
}
