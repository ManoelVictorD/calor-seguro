// calor-seguro — parser ESTRITO de comando MQTT (lógica pura).
//
// Espelha simulator/src/telemetry.ts (parseCommand): objeto JSON com
// chaves exatas, sem duplicadas/extras, tipos exatos. O parser antigo
// por substring (strstr) aceitava comando embutido em qualquer texto e
// tinha bug funcional: em {"action":"silenciar","minutes":15} o
// strtol apontava para o ":" e devolvia 0 — silêncio com minutos era
// recusado. Aqui "minutes" é lido de verdade e é OBRIGATÓRIO para
// silenciar (1–120), como no simulador; nenhum comando desliga o
// alerta (o teto de silêncio continua no controlador).
//
// Fail-closed: escapes em strings, números não inteiros, lixo antes/
// depois do objeto e chaves fora do conjunto reprovam o comando
// inteiro — comando malformado nunca vira ação parcial.
#pragma once

#include <cstddef>
#include <cstring>

namespace calorseguro {

enum class MqttCommand { kInvalid, kSilence, kTest };

struct ParsedCommand {
  MqttCommand command = MqttCommand::kInvalid;
  int minutes = 0;  // válido só para kSilence (1–120)
};

namespace detail {

inline void SkipWs(const char*& p) {
  while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
}

// String JSON sem escapes/controles: copia para out. Escape reprova
// (fail-closed; os comandos legítimos não usam escape).
inline bool ParsePlainString(const char*& p, char* out, std::size_t out_size) {
  if (*p != '"') return false;
  p++;
  std::size_t n = 0;
  while (*p != '"') {
    const unsigned char ch = static_cast<unsigned char>(*p);
    if (ch == '\0' || ch == '\\' || ch < 0x20) return false;
    if (n + 1 >= out_size) return false;
    out[n++] = *p;
    p++;
  }
  p++;  // aspas de fechamento
  out[n] = '\0';
  return true;
}

}  // namespace detail

inline ParsedCommand ParseMqttCommand(const char* json) {
  ParsedCommand result;
  if (json == nullptr) return result;
  const char* p = json;
  detail::SkipWs(p);
  if (*p != '{') return result;
  p++;

  char action[16] = "";
  bool has_action = false;
  bool has_minutes = false;
  long minutes = 0;

  detail::SkipWs(p);
  if (*p == '}') return result;  // objeto vazio: sem ação
  while (true) {
    detail::SkipWs(p);
    char key[16];
    if (!detail::ParsePlainString(p, key, sizeof(key))) return result;
    detail::SkipWs(p);
    if (*p != ':') return result;
    p++;
    detail::SkipWs(p);
    if (std::strcmp(key, "action") == 0) {
      if (has_action) return result;  // chave duplicada
      has_action = true;
      if (!detail::ParsePlainString(p, action, sizeof(action))) return result;
    } else if (std::strcmp(key, "minutes") == 0) {
      if (has_minutes) return result;
      has_minutes = true;
      // Inteiro decimal estrito: sem sinal, fração, expoente ou zero
      // à esquerda; faixa conferida no fim (1–120).
      if (*p < '0' || *p > '9') return result;
      const char* start = p;
      long value = 0;
      while (*p >= '0' && *p <= '9') {
        value = value * 10 + (*p - '0');
        if (value > 100000) return result;
        p++;
      }
      if (p - start > 1 && start[0] == '0') return result;
      minutes = value;
    } else {
      return result;  // chave extra
    }
    detail::SkipWs(p);
    if (*p == ',') {
      p++;
      continue;
    }
    if (*p == '}') {
      p++;
      break;
    }
    return result;
  }
  detail::SkipWs(p);
  if (*p != '\0') return result;  // lixo depois do objeto
  if (!has_action) return result;

  if (std::strcmp(action, "testar") == 0) {
    if (has_minutes) return result;
    result.command = MqttCommand::kTest;
    return result;
  }
  if (std::strcmp(action, "silenciar") == 0) {
    if (!has_minutes || minutes < 1 || minutes > 120) return result;
    result.command = MqttCommand::kSilence;
    result.minutes = static_cast<int>(minutes);
    return result;
  }
  return result;  // ação desconhecida (ex.: "desligar") nunca executa
}

}  // namespace calorseguro
