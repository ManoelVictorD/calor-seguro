// ESP-14 (2026-12-25): tabela de decisao do nivel de alerta por indice
// de calor. Condicoes: leitura nao finita e faixas abaixo de 26,7, de
// 26,7 a 32,1, de 32,2 a 39,3, de 39,4 a 51,6, de 51,7 em diante.
// Colunas viaveis: 6, com as fronteiras exatas. Cobertura: 6 de 6.
import { describe, expect, it } from "vitest";
import { levelFor } from "./heat.js";

describe("tabela de decisao: levelFor", () => {
  const colunas: Array<[number, number]> = [
    [Number.NaN, 0], [20, 0], [26.6, 0],
    [26.7, 1], [32.1, 1],
    [32.2, 2], [39.3, 2],
    [39.4, 3], [51.6, 3],
    [51.7, 4], [60, 4],
  ];
  for (const [indice, esperado] of colunas) {
    it(`indice ${indice} da nivel ${esperado}`, () => {
      expect(levelFor(indice)).toBe(esperado);
    });
  }
});
