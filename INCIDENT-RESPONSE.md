# Resposta a incidente — calor-seguro (baseline A26/A64)

## Se algo der errado
1. **Conter**: revogar o que vazou (token/sessão/chave) antes de investigar;
   segredo exposto é tratado como comprometido, sem exceção.
2. **Preservar evidência**: logs do CI, alertas (Dependabot/secret/code
   scanning), horário e HEAD afetado — sem apagar nada.
3. **Corrigir**: commit próprio com a correção + teste de regressão que
   falha se o problema voltar (A69); CI verde no novo HEAD antes de declarar
   resolvido.
4. **Comunicar**: se houver dado de terceiro envolvido, avaliar dever de
   comunicação LGPD/ANPD (B7) e registrar a decisão com data.
5. **Aprender**: lição entra na baseline/checklist/CI na mesma passada
   (baseline viva); tabletop trimestral registrado (A64/A68).

## Contatos e canais
- Reporte privado de vulnerabilidade: aba Security do repositório (A44).
- SECURITY.md na raiz traz o canal e o prazo de resposta.
- Canário A49 no README/THREAT-MODEL avisa sondagem silenciosa (nunca
  acessar a URL do canário para testar).

Último exercício: tabletop da auditoria quíntupla 14/12/2026 (cenários:
segredo vazado, conta GitHub roubada, phishing/deepfake — decisão, dono e
tempo registrados no relatório da auditoria). Próximo: até 2027-03-14.

## Comando de incidente (ESP-10, 2026-12-25)

Referencia: Google SRE Workbook, gestao de incidente com papeis nomeados.
Cenario deste projeto: alerta de calor suprimido no aparelho, credencial vazada ou firmware adulterado em galpao ou residencia.

- **Comandante do incidente:** Manoel Victor Duarte, mantenedor. Decide
  conter, reverter ou despublicar, e declara o fim do incidente. Se ele
  estiver indisponivel, ninguem publica correcao em nome do projeto: o
  estado seguro e conter e aguardar, nunca improvisar publicacao.
- **Operacoes:** quem executa a contencao e a correcao, hoje o proprio
  mantenedor com apoio da Poti. Registra cada acao com horario e HEAD.
- **Comunicacao:** quem avisa quem reportou e, se houver dado de terceiro
  envolvido, prepara a comunicacao devida. Hoje o mantenedor, pelo canal
  do `SECURITY.md`, sem prometer prazo que nao possa cumprir.
- **Documento vivo do estado:** uma unica nota do incidente com sintoma,
  alcance, decisoes, horarios e HEAD afetado e corrigido, atualizada a
  cada mudanca de estado ate o encerramento. Sem documento vivo, o
  incidente nao esta sob comando.
