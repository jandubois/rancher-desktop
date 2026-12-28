import { once } from 'events';
import fs from 'fs';
import path from 'path';
import { Readable } from 'stream';

import { expect, test } from '@playwright/test';
import electron from 'electron';
import _ from 'lodash';

import { closeErrorBox, readErrorBox } from './dialogs/dialogs';
import { isCI, resetData } from './utils';

import { clearUserProfile, verifyNoSystemProfile } from '@/e2e/utils/ProfileUtils';
import { reportAsset } from '@/e2e/utils/TestUtils';
import packageMeta from '@/package.json' with { type: 'json' };
import { ChildProcess, spawn, spawnFile } from '@pkg/utils/childProcess';
import paths from '@pkg/utils/paths';

/**
 * Replaces the manual QASE cases RD-80 and RD-83.  The tests check that the app
 * shows a native error box when a deployment profile is broken, and that it quits
 * when the user closes the box.  The tests of broken user profiles in
 * e2e/startup-profiles.e2e.spec.ts turn off modal dialogs, and check the errors in
 * the log.  On Linux, the tests here can't read the text in the box, so they don't
 * check which error it shows.
 */

type Scope = 'system' | 'user';
type ProfileType = 'defaults' | 'locked';

const truncatedPlist = `<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
  <dict>
    <key>kubernetes</key>
    <dict>
      <key>version</key>
      <array>
        <string>str`;
const truncatedJSON = `{"kubernetes":{"version":["str`;

function getProfilePath(scope: Scope, type: ProfileType): string {
  const dir = scope === 'system' ? paths.deploymentProfileSystem : paths.deploymentProfileUser;

  if (process.platform === 'darwin') {
    return path.join(dir, `io.rancherdesktop.profile.${ type }.plist`);
  }

  return path.join(dir, scope === 'system' ? `${ type }.json` : `rancher-desktop.${ type }.json`);
}

/** Create a registry profile where a value has the wrong type, and return the path of that value. */
async function createBrokenRegistryProfile(scope: Scope, type: ProfileType): Promise<string> {
  const base = `${ scope === 'system' ? 'HKLM' : 'HKCU' }\\SOFTWARE\\Policies\\Rancher Desktop\\${ _.capitalize(type) }`;

  for (const [key, valueType, value] of [
    [base, 'REG_DWORD', '10'],
    [`${ base }\\kubernetes`, 'REG_MULTI_SZ', 'strawberries\\0limes'],
  ]) {
    await spawnFile('reg', ['add', key, '/v', 'version', '/f', '/t', valueType, '/d', value], { stdio: ['ignore', 'ignore', 'inherit'] });
  }

  return `${ base }\\kubernetes\\version`;
}

/** Create a broken profile, and return its path as shown in the error message. */
async function createBrokenProfile(scope: Scope, type: ProfileType): Promise<string> {
  if (process.platform === 'win32') {
    return await createBrokenRegistryProfile(scope, type);
  }

  const profilePath = getProfilePath(scope, type);
  const contents = process.platform === 'darwin' ? truncatedPlist : truncatedJSON;

  if (scope === 'system') {
    await spawnFile('sudo', ['mkdir', '-p', path.dirname(profilePath)], { stdio: 'inherit' });
    await spawnFile('sudo', ['tee', profilePath], { stdio: [Readable.from(contents), 'ignore', 'inherit'] });
  } else {
    await fs.promises.mkdir(path.dirname(profilePath), { recursive: true });
    await fs.promises.writeFile(profilePath, contents);
  }

  return profilePath;
}

async function removeProfiles() {
  await clearUserProfile();
  if (process.platform !== 'win32') {
    await spawnFile('sudo', ['rm', '-f', getProfilePath('system', 'defaults'), getProfilePath('system', 'locked')], { stdio: 'inherit' });
  }
  // On Windows, this also removes the system profile.
  expect(await verifyNoSystemProfile()).toEqual([]);
}

/**
 * Start the app with modal dialogs.  Playwright's own launch function would wait
 * for the main process, and the error box blocks that.
 */
function startApp(logsDir: string): ChildProcess {
  // Outside of Electron, the package exports the path of the executable.
  const executable = electron as unknown as string;
  const args = [
    // Playwright adds this option too.  The sandbox needs a helper that belongs to
    // root, and yarn doesn't install it that way.
    ...process.platform === 'linux' ? ['--no-sandbox'] : [],
    path.join(import.meta.dirname, '..', packageMeta.main),
    '--disable-gpu',
    '--whitelisted-ips=',
    // The app parses only the options after this one, so keep it last.
    '--disable-dev-shm-usage',
  ];

  return spawn(executable, args, {
    env: {
      ...process.env,
      RD_LOGS_DIR:     logsDir,
      // If the app starts in spite of the broken profile, don't start a VM.
      RD_MOCK_BACKEND: '1',
    },
    stdio: ['ignore', 'inherit', 'inherit'],
  });
}

const isRunning = (app: ChildProcess) => app.exitCode === null && app.signalCode === null;

test.skip(!isCI, 'These tests delete all Rancher Desktop data and deployment profiles, so they only run in CI.');

test.describe('Error box for a broken deployment profile', () => {
  let app: ChildProcess | undefined;

  test.beforeAll(async() => {
    await resetData();
  });

  test.beforeEach(async() => {
    await removeProfiles();
  });

  test.afterEach(async() => {
    try {
      if (app && isRunning(app)) {
        const exited = once(app, 'exit');

        // On macOS, SIGTERM doesn't end the app while the box is open.
        app.kill('SIGKILL');
        await exited;
      }
    } finally {
      app = undefined;
      await removeProfiles();
    }
  });

  async function checkErrorBox(logsDir: string, scope: Scope, type: ProfileType) {
    const brokenPath = await createBrokenProfile(scope, type);
    const child = app = startApp(logsDir);
    let text = '';

    await once(child, 'spawn');
    await expect(async() => {
      // Stop waiting if the app has exited.  The check below then fails.
      if (isRunning(child)) {
        text = await readErrorBox(child.pid!);
      }
    }).toPass({ timeout: 120_000 });
    expect({ exitCode: child.exitCode, signal: child.signalCode }, 'The app must not exit before the box is closed')
      .toEqual({ exitCode: null, signal: null });
    if (process.platform !== 'linux') {
      // The box can split its text into several elements, and the scripts print each
      // one on its own line.  Join the lines, so that a line break can't hide a match.
      text = text.replace(/\s+/g, ' ');
      expect(text).toContain('Failed to load the deployment profile');
      expect(text).toContain(brokenPath);
    }

    await closeErrorBox(child.pid!);
    await expect.poll(() => child.exitCode, { timeout: 60_000 }).toBe(0);
  }

  for (const type of ['defaults', 'locked'] as const) {
    // https://app.qase.io/case/RD-80
    test(`system profile: ${ type }`, async({ colorScheme }, testInfo) => {
      await checkErrorBox(path.join(reportAsset(testInfo, 'log'), `system-${ type }`), 'system', type);
    });

    // https://app.qase.io/case/RD-83
    test(`user profile: ${ type }`, async({ colorScheme }, testInfo) => {
      await checkErrorBox(path.join(reportAsset(testInfo, 'log'), `user-${ type }`), 'user', type);
    });
  }
});
