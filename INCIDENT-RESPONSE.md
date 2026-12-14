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
