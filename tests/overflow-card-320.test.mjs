// Regressao AUD-02 21/12/2026: section.card 20-368px em 320px.
import { readFileSync } from 'node:fs';
import assert from 'node:assert';
const css = readFileSync(new URL('../web/src/styles.css', import.meta.url), 'utf8');
const main = readFileSync(new URL('../web/src/main.ts', import.meta.url), 'utf8');
assert.ok(css.includes('grid-template-columns: minmax(0, 1fr)'));
assert.ok(css.includes('.card { min-width: 0; }'));
assert.ok(css.includes('.tabela-rolavel'));
assert.ok(main.includes('class="tabela-rolavel" tabindex="0" role="region"'));
console.log('ok');
