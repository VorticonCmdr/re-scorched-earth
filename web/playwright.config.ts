import { defineConfig, devices } from '@playwright/test';

// FFHOME: an empty folder, if Firefox does not find its profile
const home = process.env.FFHOME;
const servers = { dev: 5320, preview: 5321 };
export default defineConfig({
  testDir: 'tests',
  testMatch: '*.spec.ts',
  projects: Object.entries(servers).flatMap(([name, port]) => [
    { name: `chromium-${name}`, use: { ...devices['Desktop Chrome'], baseURL: `http://localhost:${port}` } },
    { name: `firefox-${name}`, use: { ...devices['Desktop Firefox'], baseURL: `http://localhost:${port}`,
      ...(home ? { launchOptions: { env: { ...process.env as Record<string, string>, HOME: home, CFFIXED_USER_HOME: home } } } : {}) } },
    { name: `webkit-${name}`, use: { ...devices['Desktop Safari'], baseURL: `http://localhost:${port}` } },
  ]),
  webServer: [
    { command: `npx vite --port ${servers.dev} --strictPort`, port: servers.dev, timeout: 180_000 },
    { command: `npx vite preview --port ${servers.preview} --strictPort`, port: servers.preview, timeout: 180_000 },
  ],
});
