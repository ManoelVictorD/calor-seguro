// calor-seguro — rede segura do firmware (lógica pura, sem Arduino.h).
//
// Padrão portado de agua-justa/firmware/src/network.h (auditoria
// quíntupla 14/12/2026): parse ESTRITO de host — nunca prefixo de
// string. "192.168.evil.example", "10.evil.example",
// "localhost.evil.example", userinfo ("192.168.0.1@evil.example" ou
// "192.168.0.1:80@evil.example") e 172 fora de 16–31 (ex.: 172.2.x.x,
// 172.200.x.x, públicos) NÃO são locais. Sem DNS aqui: só IPv4
// privado/loopback literal, "localhost" exato ou *.local conta como
// LAN — hostname que resolve para IP privado via DNS público não passa.
#pragma once

#include <cstddef>
#include <cstdio>
#include <cstring>

namespace calorseguro {

// IPv4 privado/loopback (RFC 1918 + 127/8) em forma canônica estrita:
// 4 octetos decimais, sem sinal/espaço, sem zero à esquerda (forma
// "010.0.0.1" é octal para alguns resolvedores — 8.0.0.1, público —
// e nunca pode contar como privada aqui).
inline bool IsPrivateIpv4(const char* host) {
  if (host == nullptr) return false;
  unsigned int octets[4] = {0, 0, 0, 0};
  const char* p = host;
  for (int i = 0; i < 4; i++) {
    if (*p < '0' || *p > '9') return false;
    const char* start = p;
    unsigned int value = 0;
    int digits = 0;
    while (*p >= '0' && *p <= '9') {
      value = value * 10 + static_cast<unsigned int>(*p - '0');
      p++;
      digits++;
      if (digits > 3 || value > 255) return false;
    }
    if (digits > 1 && start[0] == '0') return false;  // zero à esquerda
    octets[i] = value;
    if (i < 3) {
      if (*p != '.') return false;
      p++;
    }
  }
  if (*p != '\0') return false;
  const unsigned int a = octets[0];
  const unsigned int b = octets[1];
  return a == 10 || a == 127 || (a == 172 && b >= 16 && b <= 31) ||
         (a == 192 && b == 168);
}

inline bool IsLoopbackHost(const char* host) {
  if (host == nullptr) return false;
  if (std::strcmp(host, "localhost") == 0) return true;
  // 127/8 literal canônico (IsPrivateIpv4 já valida a forma).
  return IsPrivateIpv4(host) && std::strncmp(host, "127.", 4) == 0;
}

// Rótulo DNS válido (letras/dígitos/hífen, sem hífen nas pontas)?
inline bool IsDnsLabel(const char* start, std::size_t len) {
  if (len == 0 || len > 63) return false;
  if (start[0] == '-' || start[len - 1] == '-') return false;
  for (std::size_t i = 0; i < len; i++) {
    const char c = start[i];
    const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '-';
    if (!ok) return false;
  }
  return true;
}

inline bool IsLanHost(const char* host) {
  if (host == nullptr || host[0] == '\0') return false;
  if (IsPrivateIpv4(host)) return true;
  if (std::strcmp(host, "localhost") == 0) return true;
  // *.local (mDNS): rótulos válidos + sufixo exato (caixa não importa
  // em DNS). "evil.local.example.com" e ".local" sozinho não passam.
  const std::size_t len = std::strlen(host);
  if (len <= 6 || len > 253) return false;
  const char* suffix = host + len - 6;
  const char expected[] = ".local";
  for (int i = 0; i < 6; i++) {
    char c = suffix[i];
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    if (c != expected[i]) return false;
  }
  std::size_t label_start = 0;
  for (std::size_t i = 0; i < len; i++) {
    if (host[i] == '.') {
      if (!IsDnsLabel(host + label_start, i - label_start)) return false;
      label_start = i + 1;
    }
  }
  return IsDnsLabel(host + label_start, len - label_start);
}

// Extrai o host de uma URL http(s)://host[:porta]/... para `out`.
// A AUTORIDADE inteira é varrida antes: userinfo ("@") em qualquer
// posição reprova — inclusive "192.168.0.1:80@evil.example", em que o
// prefixo antes do ":" parece host local mas é userinfo e o host real
// é o remoto. Barra invertida, espaço e controle também reprovam
// (resolvedores/HTTPClient podem interpretá-los diferente daqui).
// Porta, se presente, tem que ser decimal 1–65535.
inline bool UrlHost(const char* url, char* out, std::size_t out_size) {
  if (url == nullptr || out == nullptr || out_size == 0) return false;
  const char* start = std::strstr(url, "://");
  if (start == nullptr) return false;
  start += 3;
  const char* authority_end = start;
  while (*authority_end != '\0' && *authority_end != '/' &&
         *authority_end != '?' && *authority_end != '#') {
    const unsigned char ch = static_cast<unsigned char>(*authority_end);
    if (ch == '@' || ch == '\\' || ch <= 0x20 || ch == 0x7f) return false;
    authority_end++;
  }
  if (authority_end == start) return false;
  const char* colon = nullptr;
  for (const char* p = start; p < authority_end; p++) {
    if (*p == ':') {
      if (colon != nullptr) return false;  // IPv6/forma ambígua: fora
      colon = p;
    }
  }
  const char* host_end = colon != nullptr ? colon : authority_end;
  if (host_end == start) return false;
  if (colon != nullptr) {
    if (colon + 1 == authority_end) return false;
    unsigned int port = 0;
    for (const char* p = colon + 1; p < authority_end; p++) {
      if (*p < '0' || *p > '9') return false;
      port = port * 10 + static_cast<unsigned int>(*p - '0');
      if (port > 65535) return false;
    }
    if (port == 0) return false;
  }
  const std::size_t n = static_cast<std::size_t>(host_end - start);
  if (n + 1 > out_size) return false;
  std::memcpy(out, start, n);
  out[n] = '\0';
  return true;
}

// Webhook SÓ local: http para host LAN, ou https para host LAN com CA
// configurada (sem CA nunca há setInsecure). Esquema estranho, host
// público e userinfo reprovam — fail-closed.
inline bool IsLocalWebhookUrl(const char* url, bool https_ca_configured) {
  if (url == nullptr) return false;
  const bool https = std::strncmp(url, "https://", 8) == 0;
  const bool http = std::strncmp(url, "http://", 7) == 0;
  if (!http && !https) return false;
  if (https && !https_ca_configured) return false;
  char host[128];
  if (!UrlHost(url, host, sizeof(host))) return false;
  return IsLanHost(host);
}

// Transporte MQTT permitido (ESP-09, 18/12/2026) — decisão pura,
// testada em test_network. Padrão seguro: TLS na 8883 com CA fixada E
// credencial por dispositivo; faltou qualquer peça, recusa (fail-closed,
// sem setInsecure e sem anônimo). Texto claro na 1883 só com a flag
// explícita de bancada local, broker na LAN, SEM credencial (credencial
// real nunca viaja em claro) — e comando MQTT nunca é aceito nesse modo
// (MqttCommandAllowed: sem subscribe de comando na bancada). TLS+bancada
// ao mesmo tempo é contradição: recusa.
enum class MqttTransport { kRefused, kTls, kBenchPlaintext };

inline MqttTransport MqttTransportDecision(bool use_tls,
                                           bool bench_plaintext_local,
                                           bool ca_configured, bool has_user,
                                           bool has_password,
                                           bool broker_is_local, int port) {
  if (use_tls && bench_plaintext_local) return MqttTransport::kRefused;
  if (use_tls) {
    return (ca_configured && has_user && has_password && port == 8883)
               ? MqttTransport::kTls
               : MqttTransport::kRefused;
  }
  if (bench_plaintext_local) {
    return (broker_is_local && port == 1883 && !has_user && !has_password)
               ? MqttTransport::kBenchPlaintext
               : MqttTransport::kRefused;
  }
  return MqttTransport::kRefused;
}

// Comando MQTT só sobre TLS autenticado; na bancada em claro, nunca.
inline bool MqttCommandAllowed(MqttTransport transport) {
  return transport == MqttTransport::kTls;
}

// Escape JSON de string (aspas, barra, controles) — DEVICE_NAME livre
// não quebra nem injeta campos no payload de telemetria/alerta.
inline void JsonEscape(const char* in, char* out, std::size_t out_size) {
  if (in == nullptr || out == nullptr || out_size == 0) return;
  std::size_t n = 0;
  for (std::size_t i = 0; in[i] != '\0' && n + 7 < out_size; i += 1) {
    const unsigned char ch = static_cast<unsigned char>(in[i]);
    if (ch == '"' || ch == '\\') {
      out[n++] = '\\';
      out[n++] = static_cast<char>(ch);
    } else if (ch < 0x20) {
      n += static_cast<std::size_t>(
          std::snprintf(out + n, out_size - n, "\\u%04x", ch));
    } else {
      out[n++] = static_cast<char>(ch);
    }
  }
  out[n] = '\0';
}

}  // namespace calorseguro
