// Testes antecipatórios (A109): metamórfico + golden + combinatorial.
import { describe, expect, it } from "vitest";
import { heatIndexC, levelFor } from "./heat.js";

describe("antecipatórios calor", () => {
  it("metamórfico: mais umidade nunca reduz o índice de calor no calor forte", () => {
    for (const t of [32, 36, 40]) {
      expect(heatIndexC(t, 80)).toBeGreaterThanOrEqual(heatIndexC(t, 30));
    }
  });
  it("golden: 40 °C/30% cai em perigo ou acima", () => {
    expect(levelFor(heatIndexC(40, 30))).toBeGreaterThanOrEqual(3);
  });
  it("combinatorial: grade temperatura×umidade sempre finita e ordenada", () => {
    for (const t of [20, 25, 30, 35, 40, 45]) {
      let anterior = -Infinity;
      for (const rh of [10, 30, 50, 70, 90]) {
        const hi = heatIndexC(t, rh);
        expect(Number.isFinite(hi)).toBe(true);
        if (t >= 30) expect(hi).toBeGreaterThanOrEqual(anterior - 0.01);
        anterior = hi;
      }
    }
  });
});
