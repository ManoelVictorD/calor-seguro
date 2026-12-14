import { defineConfig } from "vite";

export default defineConfig({
  // Base relativa: o site é servido em https://manoelvictord.github.io/calor-seguro/
  base: "./",
  build: {
    outDir: "dist",
    emptyOutDir: true,
    sourcemap: false,
  },
});
