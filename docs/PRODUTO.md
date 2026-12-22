# Produto - Calor Seguro



## Persona
Quem sente a dor que este projeto resolve, no contexto de uso real
descrito no README. Sem persona inventada além do uso documentado.

## Métrica de sucesso
A tarefa principal conclui sem erro e sem vazamento: suíte verde,
console limpo, demonstração abrindo e fluxo principal executável de
ponta a ponta por um usuário novo seguindo o "Como usar".

## Critérios de aceite
- Fluxo principal funciona como documentado, com estados de erro claros.
- Nenhum dado sai do dispositivo/serviço sem necessidade declarada
  (ver PRIVACY.md quando aplicável).
- Acessível por teclado, com foco visível e movimento reduzido.
- Regressão coberta por teste automatizado no CI.

## Árvore de oportunidade e solução (OST)

Método de Teresa Torres (Product Talk), baseline A131, registrado em
2026-12-22 na passada ESP-01. Este documento ainda não nomeava North
Star; ela fica registrada aqui a partir da métrica de sucesso já
declarada e da dor do README, como definição registrada e sem
telemetria: ambientes monitorados em que o alerta de nível é emitido
antes do mal-estar, com orientação lida ou ouvida no local. Resultado
buscado: quem trabalha ou mora no calor percebe o risco pela
combinação de temperatura e umidade onde está, com LED e buzzer
mesmo sem internet, e sabe se hidrata, pausa ou para.

Oportunidades do cliente, derivadas da dor documentada:

1. O termômetro sozinho engana: 40 graus com 30% de umidade e galpão
   a 33 graus com 75% produzem índices de calor muito diferentes.
2. Quem está no calor percebe o risco só quando passa mal, sem aviso
   local em níveis com orientação prática.
3. Sensor que falha em silêncio passa sensação de segurança justamente
   quando a medição parou.

Soluções comparadas para a oportunidade principal (a primeira):

| Solução | Como atacaria | Decisão e motivo |
|---|---|---|
| ESP32 com SHT31 medindo no local, índice de calor de Rothfusz, 5 níveis das faixas do NWS e alerta local com LED e buzzer (adotada) | Leitura a cada 10 segundos com CRC conferido, decisão no aparelho e orientação em português por nível | Adotada: mede onde a pessoa está, decide sem internet e declara que não é IBUTG nem dispositivo médico |
| Aplicativo de previsão do tempo da cidade | Mostrar temperatura e alerta oficial do município no celular | Descartada como solução única: previsão da cidade não mede o galpão, a cozinha ou o quarto onde o corpo está |
| Termômetro comum com tabela impressa de índice de calor | Cruzar temperatura e umidade na tabela afixada na parede | Descartada como solução única: depende de alguém olhar, calcular e agir; não alerta, não registra falha e some na pressa |

Teste de suposição antes da próxima evolução: a suposição mais
arriscada é que o alerta em níveis com orientação muda a pausa de
quem trabalha, em vez de virar ruído ignorado. Antes de adicionar
registro histórico longo, testar a demonstração sem hardware e o
protótipo em sessões acompanhadas. Limiar declarado como hipótese,
antes do teste: pelo menos 8 de 10 participantes dizem a ação certa
para cautela extrema e para perigo sem reler a tabela. Abaixo disso,
corrige-se a orientação por nível antes de adicionar funcionalidade
nova.

## Classificação de Kano das funcionalidades

Método de Kano e outros (1984), baseline A158. Origem desta
classificação: hipótese registrada com evidência do README e do
código, sem amostra de usuários; nenhum coeficiente de satisfação ou
de insatisfação é afirmado, e coeficientes só entram quando houver
amostra com o par de perguntas funcional e disfuncional. Regra de
decisão: funcionalidade obrigatória incompleta reprova o lançamento;
indiferente e reversa não entram sem justificativa registrada neste
documento.

| Funcionalidade | Classe | Justificativa |
|---|---|---|
| Medição de temperatura e umidade no local com CRC conferido em toda leitura | Obrigatória | Leitura errada ou velha transforma alerta em chute |
| Índice de calor pela regressão de Rothfusz com ajustes do NWS | Obrigatória | É a combinação que decide o risco; temperatura sozinha é a dor |
| Aviso honesto de que não é dispositivo médico, não mede IBUTG e não substitui medição ocupacional nem alerta oficial | Obrigatória | Sem o limite declarado, o auxílio vira falsa certificação |
| Alerta em 5 níveis com LED, buzzer e orientação prática por nível | Desempenho | Quanto mais clara a ação de cada nível, mais cedo a pessoa pausa |
| Persistência e histerese para não piscar nem disparar por pico | Desempenho | Alerta que oscila é ignorado; subida para perigo continua imediata |
| Falha de sensor como alerta, nunca silêncio | Atrativa | Quem espera aparelho mudo na falha descobre que ele avisa a própria cegueira |
| Ponto de orvalho, bulbo úmido, umidade absoluta e WBGT interno estimado rotulado como estimativa | Atrativa | Dá contexto a quem entende, sem apresentar estimativa como IBUTG |
| Diagnóstico de insolação ou recomendação médica individual | Reversa | Ato médico fora do escopo declarado; sintoma é emergência no 192, sem justificativa que supere esse custo |
| Previsão do tempo de outras cidades no painel | Indiferente | Não muda a decisão no ambiente medido; fora até haver evidência de demanda |
