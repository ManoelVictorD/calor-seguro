import { defineConfig } from "vitest/config";

export default defineConfig({
  test: {
    coverage: {
      provider: 'v8',
      reporter: ['text', 'text-summary'],
      include: ['src/**'],
      exclude: ['**/*.test.*', '**/__tests__/**'],
      // Onda 6: medido 96,9/92,9/100/99,2; threshold ratchet, meta >=90/85.
      thresholds: { statements: 93, branches: 89, functions: 95, lines: 96 },
    },
    environment: "node",
    globals: true,
    include: ["src/**/*.test.ts"],
  },
});
