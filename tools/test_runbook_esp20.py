#!/usr/bin/env python3
"""Gate ESP-20 (observabilidade/incidente, 2026-12-22).

O runbook de operacao precisa existir com as secoes obrigatorias, a taxa
de queima numerica do orcamento de erro e o link a partir de
ESPECIALISTAS.md. Se uma secao sumir ou o limiar virar texto vago, o CI
reprova.
"""
import os
import unittest

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def ler(*partes):
    with open(os.path.join(RAIZ, *partes), encoding="utf-8") as arq:
        return arq.read()


SECOES = [
    "## Sintomas e primeiros sinais",
    "## Onde olhar: logs, métricas e health",
    "## Diagnóstico passo a passo",
    "## Mitigação",
    "## Rollback",
    "## Alerta por taxa de queima do orçamento de erro",
    "## Escalação",
    "## Pós-incidente",
]


class TestRunbookEsp20(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.runbook = ler("docs", "RUNBOOK.md")
        cls.especialistas = ler("docs", "ESPECIALISTAS.md")

    def test_secoes_obrigatorias(self):
        for secao in SECOES:
            self.assertIn(secao, self.runbook)

    def test_aponta_rollback_e_slo(self):
        self.assertIn("docs/ROLLBACK.md", self.runbook)
        self.assertIn("docs/SLO.md", self.runbook)

    def test_taxa_de_queima_numerica(self):
        for trecho in ["14,4x", "6x", "1 h", "5 min", "6 h", "30 min"]:
            self.assertIn(trecho, self.runbook)

    def test_alcancavel_de_especialistas(self):
        self.assertIn("RUNBOOK.md", self.especialistas)

    def test_sem_travessao(self):
        self.assertNotIn("\u2014", self.runbook)


if __name__ == "__main__":
    unittest.main()
