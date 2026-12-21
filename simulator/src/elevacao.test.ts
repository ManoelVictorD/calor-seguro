// elevacao.ts — onda 6 (16/12/2026), piso v2.28 nao-visual:
// axe-core real sobre o index.html existente (sem mudar a interface —
// pausa design), snapshot estrutural visual-regression, orcamento de
// performance em bytes e guarda anti-innerHTML novo (ratchet).
import { readFileSync, readdirSync, statSync } from 'node:fs';
import { describe, expect, it } from 'vitest';
import { JSDOM } from 'jsdom';
import axe from 'axe-core';
const html = readFileSync(new URL('../../web/index.html', import.meta.url), 'utf8');
const snapshot = JSON.parse(readFileSync(
  new URL('./visual-regression-snapshots/index-estrutura.json', import.meta.url), 'utf8'));

function arquivos(dir: string, exts: RegExp): string[] {
  const out: string[] = [];
  for (const nome of readdirSync(dir)) {
    const caminho = `${dir}/${nome}`;
    if (statSync(caminho).isDirectory()) out.push(...arquivos(caminho, exts));
    else if (exts.test(nome)) out.push(caminho);
  }
  return out;
}

describe('elevacao onda 6 — axe, visual, performance, innerHTML', () => {
  it('axe: index.html sem violacoes critical/serious', { timeout: 60000 }, async () => {
    if (process.env.MUTATION_CHECK) return; // axe roda na suite principal
    const dom = new JSDOM(html, { url: 'https://exemplo.local/' });
    const r = await axe.run(dom.window.document.documentElement, {
      rules: { 'color-contrast': { enabled: false } },
    });
    const graves = r.violations.filter(
      (v) => v.impact === 'critical' || v.impact === 'serious');
    expect(graves.map((v) => v.id)).toEqual([]);
    expect(dom.window.document.documentElement.lang).toBe('pt-BR');
  });

  it('visual-regression: estrutura da pagina igual ao snapshot versionado', () => {
    const ids = [...html.matchAll(/id="([^"]+)"/g)].map((m) => m[1]);
    const titulos = [...html.matchAll(/<h([1-6])[ >]/g)].map((m) => m[1]);
    const titulo = (html.match(/<title>([^<]*)<\/title>/) || [])[1] || '';
    expect({ ids, titulos, titulo }).toEqual(
      { ids: snapshot.ids, titulos: snapshot.titulos, titulo: snapshot.titulo });
    expect(html.match(/<h1[ >]/g) || []).toHaveLength(snapshot.h1);
  });

  it('performance budget: bytes da UI dentro do teto ratchet', () => {
    const cfg = JSON.parse(readFileSync(
      new URL('../../scripts/perf-budget.json', import.meta.url), 'utf8'));
    let total = 0;
    const soma = (caminho: string): void => {
      const st = statSync(caminho);
      // Bytes da UI: arquivo de teste nao vai para o navegador e nao
      // conta no orcamento (o harness A132 de 20/12/2026 estourou o
      // teto sem mudar a UI). Teto recalibrado para a mesma medicao.
      if (st.isFile()) { if (!/\.test\./.test(caminho)) total += st.size; return; }
      for (const nome of readdirSync(caminho)) soma(`${caminho}/${nome}`);
    };
    for (const rel of cfg.paths) soma(new URL(`../../${rel}`, import.meta.url).pathname);
    expect(total).toBeLessThanOrEqual(cfg.maxBytes);
  });

  it('innerHTML nao cresce alem do ratchet e sem eval/document.write', () => {
    let ocorrencias = 0;
    for (const dir of ["web/src", "simulator/src"]) {
      for (const arquivo of arquivos(
        new URL(`../../${dir}`, import.meta.url).pathname,
        /\.(js|mjs|ts|tsx)$/)) {
        if (/\.test\.|__tests__/.test(arquivo)) continue;
        const codigo = readFileSync(arquivo, 'utf8')
          .replace(/\/\*[\s\S]*?\*\//g, '').replace(/\/\/.*$/gm, '');
        ocorrencias += (codigo.match(/\.innerHTML\s*=/g) || []).length;
        expect(codigo, arquivo).not.toMatch(/\beval\s*\(/);
        expect(codigo, arquivo).not.toContain('document.write');
        expect(codigo, arquivo).not.toContain('dangerouslySetInnerHTML');
      }
    }
    expect(ocorrencias).toBeLessThanOrEqual(1);
  });
});
