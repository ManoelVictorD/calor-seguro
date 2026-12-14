# Fiação e montagem — Calor Seguro

## Ligações

| Componente | Pino do componente | ESP32 |
|---|---|---|
| SHT31 (módulo GY-SHT31) | VIN/VCC | 3V3 |
| SHT31 | GND | GND |
| SHT31 | SDA | GPIO 21 |
| SHT31 | SCL | GPIO 22 |
| LED verde (+ resistor 220 Ω) | ânodo | GPIO 2 |
| LED amarelo (+ resistor 220 Ω) | ânodo | GPIO 4 |
| LED vermelho (+ resistor 220 Ω) | ânodo | GPIO 5 |
| Buzzer ativo 5 V | + | GPIO 25 |
| Botão momentâneo (silenciar) | um lado | GPIO 0 |
| Botão / LEDs / buzzer | outro lado / cátodos / − | GND |

O botão usa o pull-up interno do ESP32 (pressionado = LOW) e silencia o
buzzer por 15 min a cada toque (teto do controlador: 30 min; 10 min em
perigo extremo). O LED do nível continua aceso durante o silêncio.

## Posicionamento do sensor (decide a qualidade)

- Na **altura da pessoa** (respiração), no ambiente onde ela fica —
  galpão, quarto, sombra do canteiro.
- **Longe de sol direto**, parede/telhado quente, motor, fogão e da
  saída de ar quente de equipamentos. No sol, o sensor mede o próprio
  aquecimento e superestima; encostado em parede fria, subestima.
- Com **ventilação natural** ao redor (abrigo ventilado, sem caixa
  fechada) e longe do calor do próprio ESP32 (separe fisicamente o
  sensor da placa, alguns centímetros de fio).
- Para idoso em casa: quarto/sala onde ele passa a tarde. Para obra:
  sombra onde a equipe pausa — lembrando que no sol o risco é maior
  que o número (o índice pressupõe sombra e vento leve).

## Alimentação e cuidados

- USB 5 V comum. Sem energia não há alerta — para uso crítico, fonte
  com bateria (power bank com passagem) e rotina humana de conferência.
- Ambiente úmido/poeirento: caixa com respiro para o sensor, placa
  protegida de respingo. Não é equipamento à prova d'água.
- Confira no boot: os 3 LEDs acendem e o buzzer apita uma vez
  (autoteste). Se o LED vermelho piscar sem parar com buzzer, é falha
  de sensor — confira SDA/SCL, alimentação e endereço I2C (0x44; alguns
  módulos usam 0x45 com o pino ADDR em nível alto — ajuste
  `kSht31Addr` em `firmware/src/main.cpp`).

## Configuração opcional de rede

Copie `firmware/src/secrets.h.example` para `firmware/src/secrets.h`
(fora do Git) e preencha Wi-Fi/MQTT/webhook. O webhook só é aceito para
endereço local. Sem esse arquivo, o aparelho roda 100% local.
