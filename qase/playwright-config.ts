import { defineConfig } from '@playwright/test';

import e2eConfig from '../e2e/config/playwright-config';

export default defineConfig(e2eConfig, {
  testDir: import.meta.dirname,
  retries: 0,
  timeout: 10 * 60 * 1000,
});
