import { defineConfig, loadEnv } from 'vite';
import react from '@vitejs/plugin-react';

// During `vite dev`, /api and /ws are proxied to the ESP32.
// Set VITE_DEVICE in ui/.env to your device's IP (e.g. http://192.168.1.50).
// During `vite build`, output goes to firmware/data/ so PlatformIO can
// pack it into the LittleFS image.

export default defineConfig(({ mode }) => {
  const env = loadEnv(mode, process.cwd(), '');
  const target = env.VITE_DEVICE || 'http://192.168.1.50';
  const wsTarget = target.replace(/^http/, 'ws');

  return {
    plugins: [react()],
    build: {
      outDir: '../data',
      emptyOutDir: true,
      // Inline small assets to keep file count on LittleFS modest.
      assetsInlineLimit: 8192,
    },
    server: {
      proxy: {
        '/api': { target, changeOrigin: true },
        '/ws':  { target: wsTarget, ws: true, changeOrigin: true },
      },
    },
  };
});
