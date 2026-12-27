# SLO e recuperação — Calor Seguro

- **Objetivo:** demonstração/serviço disponível e íntegro; orçamento
  de erro mensal de 1% das verificações de uptime (quando há uptime).
- **Detecção:** workflow de uptime/console do CI; falha abre alerta e
  só fecha com recuperação verificada, nunca por silêncio.
- **Recuperação:** rollback pela release anterior (docs/ROLLBACK.md);
  dado local do usuário não é tocado pela recuperação.
- **Revisão:** SLO e orçamento revistos a cada rotação de especialistas.

## Quando chamar uma pessoa (2026-12-27)

Chama-se uma pessoa quando a pagina do indice de calor cai ou classifica
como seguro um nivel que o calculo de Rothfusz marca como perigo, ha
providencia imediata (republicar a versao anterior ou corrigir a faixa)
e o impacto e alguem subestimar o risco de passar mal no calor.
Indisponibilidade momentanea sem classificacao errada fica na issue.
