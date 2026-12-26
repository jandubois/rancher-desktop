# Deep Review: 20261225-221610-review-qase-playwright

| | |
|---|---|
| **Date** | 2026-12-25 22:16 |
| **Repo** | [rancher-sandbox/rancher-desktop](https://github.com/rancher-sandbox/rancher-desktop) |
| **Round** | 1 (of target) |
| **Author** | Jan Dubois |
| **Branch** | `review-qase-playwright` |
| **Commits** | `dbd8b46df` Set up a separate Playwright suite for the QASE test cases<br>`9b01ff467` BATS: Let a run from a checkout use the tests in bats/qase<br>`3b7dafd52` Replace the QASE cases for the reset and snapshot dialogs<br>`20ceacfd8` Replace the QASE cases for bulk image delete and snapshots<br>`352596d23` Replace the QASE cases for Kubernetes versions and pulls<br>`e86894449` Replace the QASE cases for muting and rerunning diagnostics<br>`9f061ec73` Replace the QASE cases for port forwarding and containers<br>`d6fe5fbe1` Replace the QASE cases for the Preferences window<br>`0931a50cd` Replace the QASE cases for network status, help and snapshot names<br>`87ffb1084` Replace the QASE cases for image scans and extensions<br>`26c3281b7` Replace the QASE cases for the sudo prompt and engine switch<br>and nine merge commits |
| **Review SHA** | `ae9db9c956d32444ec76a7a0a89aeb4b470c58af` |
| **Reviewers** | Claude Opus 5.6 (effort: high), Codex GPT 6.3 Astra (effort: high), Gemini 3.1 Pro (effort: default), Gemini 3.5 Flash (effort: default) |
| **Verdict** | **Merge with fixes** — the directory can't run as a whole, and six specs claim checks that they don't make |
| **Human review** | **Report triage** — adds tests and a workflow started by hand; nothing in the shipped app changes |
| **Wall-clock time** | `42 min 20 s (excludes 0 min 23 s waiting on 1 question)` |

---

## Executive Summary

Nine Playwright specs replace manual QASE cases. They caught all three bugs planted in a first trial, but missed three that I aimed at suspected gaps. `images-and-snapshots` fails on every retry when the extension spec runs before it, as it does in a run of the whole directory. Five other gaps let a feature named by a manual case break without failing a test. The patches below fix the order problem and four gaps, and make the last one explicit.

## Code changed since this review

The fixes were folded into the reviewed commits, and all the `qase/` branches were rebased onto the new `qase/base` (`109eb6595`). The excerpts and line numbers below show the reviewed commits.

---

## Critical Issues

None.

---

## Important Issues

I1. **The images spec fails when it runs after the extension spec** — `qase/images-and-snapshots.e2e.spec.ts:127-132` [Claude Opus 5.6] [Codex GPT 6.3 Astra]

```ts
    fs.rmSync(paths.snapshots, { recursive: true, force: true });
    fs.rmSync(lockFile, { force: true });
    [electronApp, page] = await startSlowerDesktop(testInfo, {
      kubernetes:      { enabled: false },
      containerEngine: { name: ContainerEngine.MOBY, allowedImages: { enabled: false } },
    });
```

This spec keeps the VM of the file before it. In a run of the whole directory, that is `image-scan-and-extensions`, which installs and uninstalls Newman. Uninstalling an extension leaves its image behind (`pkg/rancher-desktop/main/extensions/extensions.ts:518`).

The Images page protects only the images of installed extensions (`pkg/rancher-desktop/pages/Images.vue:68-78`), so three images can be deleted instead of two. Retries use the same VM and fail too, and the last seven tests never run.

This hasn't shown up before because every earlier run had only one spec file.

```bash repro
# Save as probe-order.sh; run on a disposable Linux machine with KVM: bash probe-order.sh
# Playwright runs the files in this order when it runs all of them.
CI=true xvfb-run --auto-servernum yarn test:e2e:qase \
  image-scan-and-extensions images-and-snapshots
```

```text repro-output
$ bash probe-order.sh   # GitHub run 51903715066 ran these two files and a third
  ✘ images-and-snapshots: selecting all images shows how many can be deleted (5.2s)
  ✘ images-and-snapshots: selecting all images shows how many can be deleted (retry #1) (5.2s)
  ✘ images-and-snapshots: selecting all images shows how many can be deleted (retry #2) (5.2s)
    Locator: getByText('Available for 2 of the 6 selected')
# joycelin79/newman-extension is the sixth image in images.log, and the third that can be deleted

$ bash probe-order.sh   # with the patch below, run 51903718340
  ✓ images-and-snapshots: selecting all images shows how many can be deleted (498ms)
  ✓ images-and-snapshots: a bulk delete skips the protected images (290ms)
```

Fix: Reset the app first, as the other specs with a real backend do.

```diff patch
diff --git a/qase/images-and-snapshots.e2e.spec.ts b/qase/images-and-snapshots.e2e.spec.ts
index 3f45400ac..728a7d76c 100644
--- a/qase/images-and-snapshots.e2e.spec.ts
+++ b/qase/images-and-snapshots.e2e.spec.ts
@@ -7,6 +7,7 @@ import { NavPage } from '@/e2e/pages/nav-page';
 import { getFullPathForTool, startSlowerDesktop, teardown, tool } from '@/e2e/utils/TestUtils';
 import { ContainerEngine } from '@pkg/config/settings';
 import { spawnFile } from '@pkg/utils/childProcess';
+import { reopenLogs } from '@pkg/utils/logging';
 import paths from '@pkg/utils/paths';
 
 import type { ElectronApplication, Locator, Page } from '@playwright/test';
@@ -126,6 +127,9 @@ test.describe.serial('Images and Snapshots pages', () => {
   test.beforeAll(async({ colorScheme }, testInfo) => {
     fs.rmSync(paths.snapshots, { recursive: true, force: true });
     fs.rmSync(lockFile, { force: true });
+    // Images from an earlier test file would change the number of images to delete.
+    await tool('rdctl', 'reset', '--factory');
+    reopenLogs();
     [electronApp, page] = await startSlowerDesktop(testInfo, {
       kubernetes:      { enabled: false },
       containerEngine: { name: ContainerEngine.MOBY, allowedImages: { enabled: false } },
```

**Outcome:** fixed in `d02674d3e`: every spec now starts with the same reset.

I2. **The scan test passes when the page never gets the result** — `qase/image-scan-and-extensions.e2e.spec.ts:158-160` [Claude Opus 5.6]

```ts
    // The page shows the table only if the scan succeeded.  The table can be
    // empty, because the image may not have any known vulnerabilities.
    await expect(page.getByRole('columnheader', { name: 'Vulnerability ID' })).toBeVisible();
```

The test is named "scanning an image shows its vulnerabilities", but it checks only a column header. The page shows that header whenever Trivy exits with 0. If the result gets lost on the way (`pkg/rancher-desktop/pages/images/scans/_image-name.vue:130-132`), the user sees an empty table and may think that the image is safe.

The test can ask for more than the header. The scanned image is from April 2026, and the trace of run 51869083720 shows 96 issues for it.

```bash repro
# Save as probe-scan.sh; run on a disposable Linux machine with KVM: bash probe-scan.sh
# The page drops the scan result. The scan test should fail.
perl -pi -e 's/this\.jsonOutput = data;/console.log(`Dropped \${ data.length } bytes`);/' \
  pkg/rancher-desktop/pages/images/scans/_image-name.vue
CI=true xvfb-run --auto-servernum yarn test:e2e:qase image-scan-and-extensions
git checkout --quiet -- pkg
```

```text repro-output
$ bash probe-scan.sh   # GitHub run 51903715066 ran the spec with this edit
  ✓ image-scan-and-extensions: scanning an image shows its vulnerabilities (19.6s)

$ bash probe-scan.sh   # with the patch below, run 51903721539
  ✘ image-scan-and-extensions: scanning an image shows its vulnerabilities (20.8s)
  ✘ image-scan-and-extensions: scanning an image shows its vulnerabilities (retry #1) (20.3s)
  ✘ image-scan-and-extensions: scanning an image shows its vulnerabilities (retry #2) (20.3s)
    Locator: getByRole('link', { name: /^CVE-\d+-\d+$/ }).first()
    Expected: visible

# the patch and the unchanged app, run 51903718340
  ✓ image-scan-and-extensions: scanning an image shows its vulnerabilities (19.7s)
```

Fix: Require at least one CVE in the table. If a rebuilt image ever has none, the test fails and needs an older image.

```diff patch
diff --git a/qase/image-scan-and-extensions.e2e.spec.ts b/qase/image-scan-and-extensions.e2e.spec.ts
index 40c62c190..3f37f5aef 100644
--- a/qase/image-scan-and-extensions.e2e.spec.ts
+++ b/qase/image-scan-and-extensions.e2e.spec.ts
@@ -155,9 +155,9 @@ test.describe.serial('Image scan and extensions', () => {
     await expect(scanOutput).toBeHidden({ timeout: scanTimeout });
     expect((await getNativeCalls()).messageBoxes).toEqual([]);
     await expect(page.locator('.banner')).toHaveCount(0);
-    // The page shows the table only if the scan succeeded.  The table can be
-    // empty, because the image may not have any known vulnerabilities.
-    await expect(page.getByRole('columnheader', { name: 'Vulnerability ID' })).toBeVisible();
+    // The page shows an empty table if it doesn't get the scan result, so look
+    // for a vulnerability.  This old Alpine image has many.
+    await expect(page.getByRole('link', { name: /^CVE-\d+-\d+$/ }).first()).toBeVisible();
   });
 
   // https://app.qase.io/case/RD-151
```

**Outcome:** fixed in `045456d01`.

I3. **No test clicks a published port, although RD-184 and RD-185 do** — `qase/port-forwarding-and-containers.e2e.spec.ts:199-201` [Claude Opus 5.6] [Codex GPT 6.3 Astra]

```ts
      await expect(cells.nth(4)).toHaveText(`${ publishedPort }:80`);
      await expect(cells.nth(5)).toHaveText(/\w/);
      await expect.poll(() => fetchPage(publishedPort)).toContain(welcome);
```

Steps 4 and 8 of both cases click the port link. The test reads the link's text and then fetches the port itself, here and at line 211. The header says that the spec replaces both cases and doesn't mention the click.

If the link stopped working (`pkg/rancher-desktop/pages/Containers.vue:79`), these tests would still pass. The Jest spec calls the click handler directly, so it can't notice that either.

```bash repro
# Save as probe-link.sh; run on a disposable Linux machine with KVM: bash probe-link.sh
# A click on a published port does nothing. The Containers page tests should fail.
perl -pi -e 's/this\.openUrl\(hostPort\);/console.log(`Not opening \${ hostPort }`);/' \
  pkg/rancher-desktop/pages/Containers.vue
CI=true xvfb-run --auto-servernum yarn test:e2e:qase port-forwarding
git checkout --quiet -- pkg
```

```text repro-output
$ bash probe-link.sh   # GitHub run 51903715066 ran the spec with this edit
  ✓ port-forwarding-and-containers: the Containers page shows a container with a published port (334ms)
  ✓ port-forwarding-and-containers: the row menu stops and starts a container (1.3s)

$ bash probe-link.sh   # with the patch below, run 51903721539
  ✘ port-forwarding-and-containers: the Containers page shows a container with a published port (59.9s)
  ✘ port-forwarding-and-containers: the Containers page shows a container with a published port (retry #1) (59.8s)
  ✘ port-forwarding-and-containers: the Containers page shows a container with a published port (retry #2) (59.7s)
    - Expected  - 3
    + Received  + 1

    - Array [
    -   "http://localhost:5500",
    - ]
    + Array []

# the patch and the unchanged app, run 51903718340
  ✓ port-forwarding-and-containers: the Containers page shows a container with a published port (341ms)
  ✓ port-forwarding-and-containers: the row menu stops and starts a container (852ms)
```

Fix: Click the link and check the URL that the app opens.

```diff patch
diff --git a/qase/port-forwarding-and-containers.e2e.spec.ts b/qase/port-forwarding-and-containers.e2e.spec.ts
index 5517617ef..498f7367d 100644
--- a/qase/port-forwarding-and-containers.e2e.spec.ts
+++ b/qase/port-forwarding-and-containers.e2e.spec.ts
@@ -94,6 +94,25 @@ async function openContainers(namespace?: string) {
   }
 }
 
+/** Click the published port, and check that the app opens its page in the browser. */
+async function checkPortLink() {
+  // The page calls Electron's shell itself, so replace it in the page.
+  const getOpenedUrls = () => page.evaluate(() => (window as any).openedUrls);
+
+  await page.evaluate(() => {
+    const urls: string[] = (window as any).openedUrls = [];
+
+    (window as any).require('electron').shell.openExternal = (url: string) => {
+      urls.push(url);
+
+      return Promise.resolve();
+    };
+  });
+  await publishedRow().getByText(`${ publishedPort }:80`, { exact: true }).click();
+  await expect.poll(getOpenedUrls).toEqual([`http://localhost:${ publishedPort }`]);
+  await expect.poll(() => fetchPage(publishedPort)).toContain(welcome);
+}
+
 /** Open the menu of a row, check its items, and choose one of them. */
 async function chooseAction(row: Locator, items: string[], action: string) {
   const menu = page.getByTestId('actionmenu');
@@ -198,7 +217,7 @@ for (const engine of [ContainerEngine.MOBY, ContainerEngine.CONTAINERD]) {
       await expect(cells.nth(3)).toContainText(image);
       await expect(cells.nth(4)).toHaveText(`${ publishedPort }:80`);
       await expect(cells.nth(5)).toHaveText(/\w/);
-      await expect.poll(() => fetchPage(publishedPort)).toContain(welcome);
+      await checkPortLink();
     });
 
     // https://app.qase.io/case/RD-184
@@ -208,7 +227,7 @@ for (const engine of [ContainerEngine.MOBY, ContainerEngine.CONTAINERD]) {
       await expect(stateCell(publishedRow())).toHaveText('exited');
       await chooseAction(publishedRow(), stoppedActions, 'Start');
       await expect(stateCell(publishedRow())).toHaveText('running');
-      await expect.poll(() => fetchPage(publishedPort)).toContain(welcome);
+      await checkPortLink();
     });
 
     if (isContainerd) {
```

**Outcome:** fixed in `45b299772`.

I4. **Tests named "blocks the app" pass when the dialog doesn't block it** — `qase/reset-and-snapshot-dialogs.e2e.spec.ts:235-237` [Codex GPT 6.3 Astra]

```ts
    await expect(dialog.getByRole('heading', { name: 'Creating snapshot "other"' })).toBeVisible();
    await expect(dialog.getByRole('button')).toHaveCount(0);
    expect(JSON.parse(await tool('rdctl', 'api', '/v1/backend_state'))).toEqual({ vmState: 'STOPPED', locked: true });
```

RD-173, RD-174 and RD-178 ask that the main window is locked during a snapshot operation. RD-177 asks that the user can't start a second one there. Three tests have "blocks the app" in their names. They check what the dialog shows, but not that it is modal (`background.ts:1199`).

One is quoted above, and the reproducer runs only that one. The other two are in `qase/images-and-snapshots.e2e.spec.ts`, at lines 166 and 240. The restore test in that file has the same gap at line 229.

```bash repro
# Save as probe-modal.sh; run on a disposable Linux machine: bash probe-modal.sh
# The snapshot dialogs stop blocking the main window. A test should fail.
perl -0pi -e 's/modal:   true,(\s+parent: .*?\s+frame:   false)/modal:   false,$1/' background.ts
git diff --unified=0 -- background.ts | grep '^[-+] '
CI=true xvfb-run --auto-servernum yarn test:e2e:qase --retries=0 \
  --grep 'a dialog blocks the app' 2>&1 | grep -E '^ +([0-9]+ (passed|failed)|Expected|Received)'
git checkout --quiet -- background.ts
```

```text repro-output
$ bash probe-modal.sh
-      modal:   true,
+      modal:   false,
  1 passed (25.9s)
$ bash probe-modal.sh   # with the patch below
-      modal:   true,
+      modal:   false,
    Expected: true
    Received: false
  1 failed
```

Fix: Check that the dialog is modal and has a parent window.

```diff patch
diff --git a/qase/images-and-snapshots.e2e.spec.ts b/qase/images-and-snapshots.e2e.spec.ts
index 3f45400ac..e085a9e0d 100644
--- a/qase/images-and-snapshots.e2e.spec.ts
+++ b/qase/images-and-snapshots.e2e.spec.ts
@@ -107,12 +107,19 @@ test.describe.serial('Images and Snapshots pages', () => {
     return await openDialog(page.locator('button.create'));
   }
 
+  async function expectModal(dialog: Page) {
+    const window = await electronApp.browserWindow(dialog);
+
+    expect(await window.evaluate((window: Electron.BrowserWindow) => window.isModal() && !!window.getParentWindow())).toBe(true);
+  }
+
   /**
    * Check the dialog that blocks the app during a snapshot operation. Wait until
    * it closes and the backend is ready again.
    */
   async function waitForOperation(dialog: Page, title: string) {
     await expect(dialog.getByRole('heading', { name: title, exact: true })).toBeVisible();
+    await expectModal(dialog);
     await expect(dialog.locator('.progress')).toBeVisible();
     await expect(dialog.getByRole('button')).toHaveText(['Cancel']);
     await waitForClose(dialog);
@@ -244,6 +251,7 @@ test.describe.serial('Images and Snapshots pages', () => {
     const dialog = await electronApp.waitForEvent('window', window => dialogURL.test(window.url()));
 
     await expect(dialog.getByRole('heading', { name: 'Creating snapshot "Snap2"' })).toBeVisible();
+    await expectModal(dialog);
     await expect(dialog.getByRole('button')).toHaveCount(0);
     // tool() would fail the test when the command fails.
     await expect(spawnFile(getFullPathForTool('rdctl'), ['snapshot', 'restore', 'Snap1'], { stdio: 'pipe' }))
diff --git a/qase/reset-and-snapshot-dialogs.e2e.spec.ts b/qase/reset-and-snapshot-dialogs.e2e.spec.ts
index 058727d76..e57ebd3fc 100644
--- a/qase/reset-and-snapshot-dialogs.e2e.spec.ts
+++ b/qase/reset-and-snapshot-dialogs.e2e.spec.ts
@@ -233,6 +233,10 @@ test.describe.serial('Startup with a snapshot lock, and Factory Reset', () => {
     const dialog = electronApp.windows().find(isLockDialog) ?? await electronApp.waitForEvent('window', isLockDialog);
 
     await expect(dialog.getByRole('heading', { name: 'Creating snapshot "other"' })).toBeVisible();
+
+    const dialogWindow = await electronApp.browserWindow(dialog);
+
+    expect(await dialogWindow.evaluate((window: Electron.BrowserWindow) => window.isModal() && !!window.getParentWindow())).toBe(true);
     await expect(dialog.getByRole('button')).toHaveCount(0);
     expect(JSON.parse(await tool('rdctl', 'api', '/v1/backend_state'))).toEqual({ vmState: 'STOPPED', locked: true });
 
```

**Outcome:** fixed in `5094fae6e` and `0d0213500`.

I5. **The snapshot named `""` is never created through the UI** — `qase/status-help-and-snapshot-names.e2e.spec.ts:47` [Claude Opus 5.6] [Codex GPT 6.3 Astra]

```ts
  seedSnapshot('00000000-0000-4000-8000-000000000002', quotesName);
```

Step 4 of RD-186 creates this snapshot in the form and checks the name in the progress dialog. The test writes the finished snapshot to disk instead, so it notices neither a form that refuses the name nor a dialog that shows it wrongly.

The header claims all of RD-186. For this case, the commit message of `0931a50cd` names only the "Created" banner as left out.

```bash repro
# Save as probe-quotes.sh; run on a disposable Linux machine: bash probe-quotes.sh
# The form refuses to create a snapshot named "". A test should fail.
perl -pi -e 's/return !!this\.name &&/return !!this.name && this.name !== `""` &&/' \
  pkg/rancher-desktop/pages/snapshots/create.vue
git diff --unified=0 -- pkg | grep '^[-+] '
CI=true xvfb-run --auto-servernum yarn test:e2e:qase --retries=0 \
  --grep 'HTML in snapshot names' 2>&1 | grep -E '^ +([0-9]+ (passed|failed)|TimeoutError|- element is not enabled)' | uniq
git checkout --quiet -- pkg
```

```text repro-output
$ bash probe-quotes.sh
-      return !!this.name && !this.snapshots.find((s: Snapshot) => s.name === this.name);
+      return !!this.name && this.name !== `""` && !this.snapshots.find((s: Snapshot) => s.name === this.name);
  3 passed (25.1s)
$ bash probe-quotes.sh   # with the patch below
-      return !!this.name && !this.snapshots.find((s: Snapshot) => s.name === this.name);
+      return !!this.name && this.name !== `""` && !this.snapshots.find((s: Snapshot) => s.name === this.name);
    TimeoutError: electronApplication.waitForEvent: Timeout 30000ms exceeded while waiting for event "window"
  1 failed
  2 passed (1.1m)
```

Fix: Use the form and check the dialog for this name too. Creating the snapshot successfully needs a real backend, so the header now says that it isn't tested. Say the same in the commit message.

```diff patch
diff --git a/qase/status-help-and-snapshot-names.e2e.spec.ts b/qase/status-help-and-snapshot-names.e2e.spec.ts
index 169995195..44b145563 100644
--- a/qase/status-help-and-snapshot-names.e2e.spec.ts
+++ b/qase/status-help-and-snapshot-names.e2e.spec.ts
@@ -10,7 +10,8 @@ import paths from '@pkg/utils/paths';
 import type { ElectronApplication, Locator, Page } from '@playwright/test';
 
 /**
- * Replaces the manual QASE cases RD-47, RD-48, RD-70 and RD-186.
+ * Replaces the manual QASE cases RD-47, RD-48, RD-70 and RD-186.  The mock
+ * backend can't create a snapshot, so the tests for RD-186 check only its dialog.
  */
 
 const settingsFile = path.join(paths.config, 'settings.json');
@@ -200,6 +201,25 @@ test.describe('HTML in snapshot names', () => {
     await expectNoInjectedImage(snapshot.page());
   }
 
+  /** Try to create a snapshot, and check that the dialog shows its name as text. */
+  async function expectNameInCreateDialog(name: string) {
+    const { createSnapshotButton, createSnapshotNameInput } = await navPage.navigateTo('Snapshots');
+
+    await createSnapshotButton.click();
+    await createSnapshotNameInput.fill(name);
+    // Creating a snapshot fails without the settings file.  The dialog then stays
+    // open, so the test has time to check it.
+    fs.rmSync(settingsFile, { force: true });
+
+    const dialog = await openWindow('SnapshotsDialog', page.locator('button.create'));
+
+    await expect(dialog.locator('.banner.error')).toContainText('settings.json', { timeout: 60_000 });
+    await expect(dialog.locator('.message b')).toHaveText(name);
+    await expectNoInjectedImage(dialog);
+    await closeWindow(dialog, 'Close');
+    await navPage.progressBecomesReady();
+  }
+
   // https://app.qase.io/case/RD-186
   test('the page and its dialogs show HTML as text', async() => {
     const card = snapshotCard(htmlName);
@@ -222,7 +242,7 @@ test.describe('HTML in snapshot names', () => {
   });
 
   // https://app.qase.io/case/RD-186
-  test('the page shows a name made of quotes', async() => {
+  test('the page and the dialog for creating a snapshot show a name made of quotes', async() => {
     const card = snapshotCard(quotesName);
 
     await navPage.navigateTo('Snapshots');
@@ -230,24 +250,10 @@ test.describe('HTML in snapshot names', () => {
     await closeWindow(await openWindow('SnapshotsDialog', card.getByRole('button', { name: 'Delete' })), 'Delete');
     await expect(deletedBanner()).toContainText(`Deleted ${ quotesName }`);
     await expect(card).toHaveCount(0);
+    await expectNameInCreateDialog(quotesName);
   });
 
   // https://app.qase.io/case/RD-186
-  test('the dialog for creating a snapshot does not run HTML in the name', async() => {
-    const { createSnapshotButton, createSnapshotNameInput } = await navPage.navigateTo('Snapshots');
-
-    await createSnapshotButton.click();
-    await createSnapshotNameInput.fill(shortHtmlName);
-    // Creating a snapshot fails without the settings file.  The dialog then stays
-    // open, so the test has time to check it.
-    fs.rmSync(settingsFile);
-
-    const dialog = await openWindow('SnapshotsDialog', page.locator('button.create'));
-
-    await expect(dialog.locator('.banner.error')).toContainText('settings.json', { timeout: 60_000 });
-    await expect(dialog.locator('.message b')).toHaveText(shortHtmlName);
-    await expectNoInjectedImage(dialog);
-    await closeWindow(dialog, 'Close');
-    await navPage.progressBecomesReady();
-  });
+  test('the dialog for creating a snapshot does not run HTML in the name',
+    () => expectNameInCreateDialog(shortHtmlName));
 });
```

**Outcome:** fixed in `63f175e46`. The dialog is tested with the name `""`. The mock backend can't create a snapshot, so a successful one is still untested, and the commit message and the decision list say so.

I6. **The Preferences header claims RD-65, but no test pulls an image with containerd** — `qase/preferences.e2e.spec.ts:20-23` [Claude Opus 5.6] [Codex GPT 6.3 Astra]

```ts
 * Replaces the UI checks of the manual QASE cases RD-20, RD-23 to RD-26, RD-29,
 * RD-31, RD-32, RD-64 to RD-68, RD-71, RD-74, RD-75, RD-159, RD-162 and RD-188.
 * The tests check that each control changes its setting.  The mock backend
 * ignores the settings, so tests in bats/tests check what they do to the VM.
```

RD-65 is RD-64 with containerd. Steps 3 to 7 pull images from the Images page, and steps 4, 6 and 7 expect nerdctl to refuse. Only `kubernetes-version-and-image-pull` pulls from that page, and it uses moby. BATS pulls with the command line.

The header also claims RD-67, whose step 5 creates a duplicate by editing a pattern. The tests create duplicates only with a new pattern, which StringList checks in different code.

```bash repro
# Save as probe-rd65.sh; run: bash probe-rd65.sh
# For each spec: the cases it links to, and the engine it uses to pull from the Images page.
for spec in qase/*.e2e.spec.ts; do
  cases=$(grep --only-matching --extended-regexp 'case/RD-6[4-6]$' "$spec" | sort --unique | tr '\n' ' ')
  if [[ -z $cases ]]; then continue; fi
  engine=none
  if grep --quiet '\.image-input' "$spec"; then
    engine=$(grep --only-matching 'ContainerEngine\.[A-Z]*' "$spec" | sort --unique | tr '\n' ' ')
  fi
  echo "$(basename "$spec" .e2e.spec.ts): $cases-> pulls with: $engine"
done
```

```text repro-output
$ bash probe-rd65.sh
kubernetes-version-and-image-pull: case/RD-64 case/RD-66 -> pulls with: ContainerEngine.MOBY 
preferences: case/RD-64 case/RD-65 case/RD-66 -> pulls with: none
```

Fix: Name the missing pulls in the header, and test the edited duplicate. Add the pulls to the commit message of `d6fe5fbe1`. To close the gap instead, run the pull tests with containerd too.

```diff patch
diff --git a/qase/preferences.e2e.spec.ts b/qase/preferences.e2e.spec.ts
index 37f7c39bb..83e493371 100644
--- a/qase/preferences.e2e.spec.ts
+++ b/qase/preferences.e2e.spec.ts
@@ -21,6 +21,7 @@ import type { ElectronApplication, Locator, Page, TestInfo } from '@playwright/t
  * RD-31, RD-32, RD-64 to RD-68, RD-71, RD-74, RD-75, RD-159, RD-162 and RD-188.
  * The tests check that each control changes its setting.  The mock backend
  * ignores the settings, so tests in bats/tests check what they do to the VM.
+ * No test pulls images with containerd from the Images page, as RD-65 asks.
  */
 
 const kubernetesVersion = '1.33.3';
@@ -335,6 +336,10 @@ test.describe('Preferences', () => {
     test('patterns can be edited and deleted', async() => {
       await openTab();
       await patternRow('busybox').dblclick();
+      await preferences.page.getByTestId('item-edit-busybox').fill('NGINX');
+      await preferences.page.getByTestId('item-edit-busybox').press('Enter');
+      await expect(duplicateError()).toBeVisible();
+      await expect(applyButton()).toBeDisabled();
       await preferences.page.getByTestId('item-edit-busybox').fill('alpine');
       await preferences.page.getByTestId('item-edit-busybox').press('Enter');
       await expect(patternRow('alpine')).toBeVisible();
```

**Outcome:** fixed in `df30f79e4`: it now also pulls with containerd.

---

## Suggestions

S1. **Three expected failures also accept other failures** — `qase/images-and-snapshots.e2e.spec.ts:282-286` [Claude Opus 5.6] [Codex GPT 6.3 Astra]

```ts
  test.fail('the backend restarts after the snapshot was cancelled', async() => {
    const getState = async() => JSON.parse(await tool('rdctl', 'api', '/v1/backend_state')).vmState;

    // DISABLED means that the backend is running without Kubernetes.
    await expect.poll(getState, { timeout: 120_000 }).toBe('DISABLED');
```

This test also "fails as expected" when `rdctl` fails or the backend ends in `ERROR`. A later fix of the bug could then go unnoticed.

The other two are in `qase/port-forwarding-and-containers.e2e.spec.ts`. Line 308 accepts any banner, such as a failed container listing. Line 325 also accepts a Delete that the app never sent.

Fix: Check the symptom in a normal test first, such as the state `STOPPED` or the banner's text, and leave only the last check in `test.fail`.

**Outcome:** fixed in `0d0213500` and `45b299772`.

S2. **Checks after Cancel run before the app could have acted** — `qase/images-and-snapshots.e2e.spec.ts:148-151` [Claude Opus 5.6] [Codex GPT 6.3 Astra] [Gemini 3.1 Pro] [Gemini 3.5 Flash]

```ts
    await bulkDelete('Cancel');
    for (const name of images) {
      await expect(imageRow(name)).toBeVisible();
    }
```

The rows are still there at this moment even if the app ignores Cancel. Line 191 would notice the missing images later, but under another test's name.

Three other checks after Cancel have the same problem. They are at line 219, `qase/kubernetes-version-and-image-pull.e2e.spec.ts:150` and `qase/reset-and-snapshot-dialogs.e2e.spec.ts:250-251`. A fourth check, at `qase/kubernetes-version-and-image-pull.e2e.spec.ts:107-108`, doesn't involve Cancel. With the allowed-images list disabled, it expects the notice about patterns to be hidden, but the notice is also hidden before the page has read the settings.

Fix: Check `docker images` here, as line 203 does. Elsewhere, wait for something that happens after the app has handled the answer.

**Outcome:** fixed in `0d0213500`, `df30f79e4` and `5094fae6e`.

S3. **A missing digest with moby skips the test** — `qase/port-forwarding-and-containers.e2e.spec.ts:283` [Claude Opus 5.6] [Codex GPT 6.3 Astra]

```ts
      test.skip(!shownName.includes('sha256:'), `${ engine } shows the image as ${ shownName }, without a digest`);
```

RD-184 requires the shortened digest with moby. Only RD-185 allows a name without one. If moby stopped showing it, this test would be skipped.

Fix: Skip only with containerd, and expect `/sha256:[0-9a-f]{3}\.\.[0-9a-f]{3}$/` otherwise.

**Outcome:** fixed in `45b299772`.

S4. **Swapped Behavior checkboxes go unnoticed** — `qase/preferences.e2e.spec.ts:210-217` [Codex GPT 6.3 Astra]

```ts
      await applyAndExpect(preferences, {
        application: {
          autoStart:            checked,
          startInBackground:    checked,
          window:               { quitOnClose: checked },
          hideNotificationIcon: checked,
        },
      });
```

All four settings always have the same value. With "Automatically start at login" and "Start in the background" swapped in the app, the test still passed in the Linux VM.

Fix: Give the settings different values in at least one pass.

**Outcome:** fixed in `1931f3804`.

S5. **Error dialogs between extensions are recorded but not checked** — `qase/image-scan-and-extensions.e2e.spec.ts:244-247` [Codex GPT 6.3 Astra]

```ts
    for (const id of [newman, tachometer, newman]) {
      await openExtension(id);
    }
    expect(await getWindowCount()).toBe(windowCount);
```

Step 9 of RD-90 asks that no error dialog shows up. The stub from line 57 answers every message box and records it in `messageBoxes`, but only the scan test checks that list.

Fix: Save `messageBoxes` before the loop, and expect the same list after it.

**Outcome:** fixed in `045456d01`.

S6. **No test clicks "Show logs"** — `qase/reset-and-snapshot-dialogs.e2e.spec.ts:197` [Codex GPT 6.3 Astra]

```ts
    await expect(dialog.getByText('Show logs')).toBeVisible();
```

RD-180 and RD-181 both click the link and expect the logs directory to open. The restore test at line 213 doesn't look for the link at all.

Fix: Replace `shell.openPath` with a stub that returns an empty string, click the link, and check the path.

**Outcome:** fixed in `5094fae6e`.

S7. **The PATH test needs an existing `.bashrc`** — `qase/preferences.e2e.spec.ts:172` [Codex GPT 6.3 Astra]

```ts
    const readBashrc = () => fs.readFileSync(path.join(os.homedir(), '.bashrc'), 'utf-8');
```

"Manual" removes the file if Rancher Desktop's lines were its only content (`pkg/rancher-desktop/integrations/manageLinesInFile.ts:103-107`). The read then throws ENOENT, although the app is right. The test failed that way in the Linux VM after I moved `.bashrc` away. GitHub's Ubuntu runner has the file. The macOS runners weren't checked.

Fix: Treat a missing file as empty.

**Outcome:** fixed in `1931f3804`.

S8. **On Windows, the cache checks can't pass (latent)** — `qase/reset-and-snapshot-dialogs.e2e.spec.ts:95-97` [Codex GPT 6.3 Astra]

```ts
  await expect.poll(() => fs.existsSync(paths.appHome), { timeout: 60_000 }).toBe(false);
  expect(fs.existsSync(settingsFile)).toBe(false);
  await expect.poll(() => fs.existsSync(cacheMarker), { timeout: 60_000 }).toBe(keepCache);
```

The cache is inside `appHome` there, so a reset that keeps the cache can't remove `appHome`. It also keeps only `k3s` and `k3s-versions.json` (`src/go/rdctl/pkg/factoryreset/factory_reset_windows.go:154`), so the marker goes too. The first Windows run would fail here, so this can't hide a bug.

Fix: In the Windows port, put the marker in `cache/k3s` and check `appHome` only on the other platforms.

**Outcome:** declined for now: the fix waits for the Windows port, when a run can confirm it.

S9. **The docker CLI plugin links stay behind** — `qase/sudo-prompt-and-engine-switch.e2e.spec.ts:98` [Codex GPT 6.3 Astra] [Gemini 3.5 Flash]

```ts
  test.afterAll(({ colorScheme }, testInfo) => teardown(electronApp, testInfo));
```

Step 10 of RD-51 removes the wrong links. The spec leaves `docker-buildx` linked to an empty file, and it doesn't delete its temporary directory. It is the last file in the directory today, so this affects only a later spec or a runner that is used again.

Fix: Remove both links and `tempDir` after `teardown()`, in a `finally` block.

**Outcome:** fixed in `3cfe56eda`.

S10. **`CI=false` runs the destructive tests** — `qase/preferences.e2e.spec.ts:32` [Codex GPT 6.3 Astra]

```ts
test.skip(!process.env.CI, 'These tests delete all Rancher Desktop data and edit shell startup files, so they only run in CI.');
```

Any non-empty value turns the guard off, in all nine specs. A developer would have to set `CI` to `false` or `0` and start `yarn test:e2e:qase`, so this is unlikely, but it would delete their data.

Fix: Compare with `'true'`, which GitHub sets, in the shared file from S11.

**Outcome:** fixed in `d02674d3e`.

S11. **Several helpers are copied between the specs** — `qase/preferences.e2e.spec.ts:46-55` [Claude Opus 5.6] [Codex GPT 6.3 Astra] [Gemini 3.5 Flash]

```ts
async function clickAndWait<T>(button: Locator, event: Promise<T>): Promise<T> {
  const [result] = await Promise.all([event, button.click().catch(() => event)]);

  return result;
}
```

`clickAndWait` is identical in five specs, and `sudo-prompt-and-engine-switch` has it inline. The message box stub is in three specs, with a variant in a fourth. `snapshotCard` is in three. `seedSnapshot`, `setAllowedImages` and `closeDialog` are in two each. When a click fails, `clickAndWait` also drops the error, so the report shows only a missing event.

Fix: Move them to `qase/utils.ts` in `dbd8b46df`, so that every branch has them. Add a function that removes snapshots and the lock, resets the app and reopens the logs, which would also have prevented I1.

**Outcome:** fixed in `d02674d3e`: the helpers are in `qase/utils.ts`.

S12. **For the BATS review: both workflow examples match no test** — `.github/workflows/qase-e2e.yaml:7` [Claude Opus 5.6] [Codex GPT 6.3 Astra]

```yaml
        description: Test files to run, separated by spaces (e.g. "reset-dialogs"); leave empty for all.
```

Playwright answers "No tests found" for `reset-dialogs`. The example `../qase/reset` at `.github/workflows/bats.yaml:15` has the same problem, since the file on the BATS branch is `reset-and-snapshots.bats`.

Fix: Use `reset-and-snapshot-dialogs` and `../qase/reset-and-snapshots`.

**Outcome:** fixed in `d02674d3e` and `109eb6595`.

---

## Design Observations

### Concerns

- **Each spec decides on its own how to start** (in-scope). Six specs do a factory reset first and three don't. I1 is the one that breaks. The four specs with only a mock backend passed one after another in the VM. [Claude Opus 5.6] [Codex GPT 6.3 Astra] **Outcome:** fixed in `d02674d3e`: `resetData()` in `qase/utils.ts` does the same reset for every spec.
- **Nothing maps the steps of a case to its tests** (future). I3, I5 and I6 are all steps that a header claims and no test makes. The list of decisions for each case is the place to name the steps that were left out. [Codex GPT 6.3 Astra] **Outcome:** fixed: the notes in the decision list for all QASE cases now name each step without a test.

### Strengths

- The specs notice real defects. In the first trial (see Testing Assessment), a Delete that ignores Cancel, an unescaped snapshot name and a lock that doesn't lock each made a test fail.
- `test.fail` works as intended. Fixing the Apply bug in the app made its test report an unexpected pass. [Gemini 3.1 Pro]
- The network test goes online, offline and online again, so a status that never changes can't pass. [Claude Opus 5.6]
- The port-forwarding tests load the page through the forward, and check that the port refuses connections after Cancel. [Codex GPT 6.3 Astra]

---

## Testing Assessment

I ran the specs myself in two places.

**A throwaway arm64 Linux VM, mock backend.** The reviewed `diagnostics`, `preferences`, `reset-and-snapshot-dialogs` and `status-help-and-snapshot-names` specs passed 31 of 31 tests. With the patches, the last three passed 29 of 29.

I also planted bugs in the app there and ran tests from the last three specs again. In a first trial, the reviewed specs caught all three bugs. A second trial had four bugs, each aimed at a suspected gap. The reviewed specs missed three of them: a dialog that isn't modal (I4), a form that refuses the name `""` (I5) and swapped checkboxes (S4). The patches catch the first two. The trial didn't settle the fourth, a dead "Show logs" link (S6), because my test filter skipped a test that the "Show logs" test depends on.

**GitHub's `ubuntu-latest`, real backend.** Three runs on temporary branches of the fork, each with `image-scan-and-extensions`, `images-and-snapshots` and `port-forwarding-and-containers`:

| Run | Specs | App | Result |
|---|---|---|---|
| 51903715066 | reviewed | scan result dropped, port link dead | I1 on all three attempts; the scan and port link tests pass; the containerd half of the port spec fails |
| 51903718340 | patched | unchanged | no failure left after retries |
| 51903721539 | patched | scan result dropped, port link dead | the scan and port link tests fail on all three attempts; the images spec passes |

The containerd half of `port-forwarding-and-containers` failed all three attempts in the first run and passed on the third attempt in the second. In the third run, it never got past the port link. It already failed in run 51692765641, before this review, and passed in run 51732773236 with the pending fix for the Containers page.

`kubernetes-version-and-image-pull` and `sudo-prompt-and-engine-switch` weren't run again, and the whole directory has still never run in one go. After the fixes, a run with an empty `tests` input would settle that.

Missing tests, most important first: containerd pulls from the Images page (I6), a successful snapshot named `""` (I5), and the "Show logs" link (S6).

---

## Documentation Assessment

The headers of three specs claim more than they test (I3, I5, I6), and both workflow examples need a real file name (S12). The other references hold: the cited BATS files check what the headers say, and the known-bug comments describe the bugs correctly.

---

## Commit Structure

Each spec has one commit that stands alone. The messages of `0931a50cd` (I5) and `d6fe5fbe1` (I6) need the omissions named there.

---

## Acknowledged Limitations

- **The tray menu, real notifications and the focus of a reopened window** aren't tested. The commit messages say so.
- **Newman and Tachometer replace Epinio, and the allowed-images list replaces a cut network.** The tests still check the sidebar item and the error banner.
- **Serial groups share state on purpose.** After a failure, Playwright retries the whole group from its first test, as the log of run 51692765641 shows. Do not re-suggest that each test in a `test.describe.serial` group set up its own state.
- **The mute test reads the settings without polling** at `qase/diagnostics.e2e.spec.ts:106` and `:111`. The page changes the row only after the settings request has returned. Do not re-suggest polling there.
- **`${{ env.EXEC_COMMAND }}` in the workflow** has to be expanded before the shell parses the line, because its value contains quotes. Do not re-suggest `${EXEC_COMMAND}`.

---

## Agent Performance Retro

### [Claude Opus 5.6]

Found the hole in the scan test, which nobody else saw, and predicted the exact failure of I1, down to the "3 of" count. It also judged for every `test.fail` whether it fails only for its stated reason, but it cleared two of the three in S1. It rated the port link and the quoted name as suggestions; both turned out to be steps that a header claims, so they went up. All its findings were true.

### [Codex GPT 6.3 Astra]

The widest review. It alone noticed that no test checks that the dialogs are modal, that swapped checkboxes pass, and that the PATH test needs a `.bashrc`, and all three held up when run. It executed isolated probes instead of arguing from memory, and marked what it couldn't run. It rated severity too high. Seven of its twelve important findings are suggestions here. It accepted the scan test's comment about an empty table as a limitation and so missed I2.

### [Gemini 3.1 Pro]

I kept one of its four findings. It quoted a comment about a cookie from `diagnostics.e2e.spec.ts` that doesn't exist in any spec. Its claim about the cancelled snapshot delete is wrong, because that test fails when the app ignores Cancel. The catalog that it called slow is bundled with the app. It marked four specs with important findings as having no issues.

### [Gemini 3.5 Flash]

Its three main findings assume that Playwright retries a single test of a serial group. The CI logs in its prompt disprove that. Its line numbers were off in six of its eight findings. It did find the leftover plugin links and the copied helpers. Its agreement with the other Gemini model on S2 counts as one opinion.

### Summary

| | Claude Opus 5.6 | Codex GPT 6.3 Astra | Gemini 3.1 Pro | Gemini 3.5 Flash |
|---|---|---|---|---|
| Duration | 7m 18s | 12m 43s | 7m 21s | 10m 07s |
| Findings | 5I 5S | 5I 12S | 1S | 3S |
| Tool calls | 46 (Bash 35, Read 11) | 57 (shell 56, exec 1) | 55 (run_shell_command 54, read_file 1) | 76 (run_shell_command 41, read_file 24, update_topic 11) |
| Design observations | 6 | 7 | 3 | 2 |
| False positives | 0 | 0 | 3 | 5 |
| Unique insights | 1 | 7 | 0 | 0 |
| Files reviewed | 15 | 15 | 15 | 15 |
| Coverage misses | 0 | 1 | 4 | 1 |
| **Totals** | **5I 5S** | **5I 12S** | **1S** | **3S** |
| Downgraded | 0 | 7 | 1 | 2 |
| Dropped | 0 | 0 | 3 | 5 |


**Reconciliation**: Codex I1 (CI guard): important → suggestion S10. Codex I2 (plugin links): important → S9. Codex I4 (`.bashrc`): important → S7. Codex I5 (Windows cache): important → S8. Codex I6 and I7 (expected failures): important → S1. Codex I9 (extension dialogs): important → S5. Claude S4 (port link): suggestion → important I3. Claude S5 (quoted name): suggestion → important I5. Gemini Pro I1 and Flash I5 (cancelled image delete): important → S2. Flash I4 (plugin links): important → S9.

Codex and Claude provided almost all of the value. Codex covered more ground, and Claude judged severity better.

---

## Review Process Notes

### Skill improvements

- When a change adds several test files that share a machine or an installation, run them together in the runner's own order before launching agents, and put the result in the prompt. Each file passing alone doesn't show what one file leaves behind for the next.
- When tests replace manual test cases, have reviewers go through each case step by step and name the assertion that makes the step fail. A header that lists a case number reads like coverage, and only the comparison of steps shows what was left out.

### Repo context updates

- [repo] The Playwright specs that use the mock backend run in a throwaway arm64 Linux VM without KVM. Set `M1=1`, install with `yarn install --mode=skip-build`, drop the QEMU, ISO and VM dependencies from `scripts/postinstall.ts` before running it, and install the distribution's QEMU packages, because `rdctl reset --factory` calls `limactl`, which fails without a QEMU binary. A reviewer can then break the app on purpose and see whether a spec notices. Specs with a real backend still need KVM.
- [repo] Uninstalling an extension keeps its image in the container engine, and the Images page protects only the images of installed extensions. A spec that counts images or deletable images needs a factory reset first. Flag one that starts on whatever VM the previous spec left.

---

## Appendix: Original Reviews

### [Claude Opus 5.6]

###### Executive Summary

The change adds nine Playwright specs that replace manual QASE cases, plus a manually dispatched workflow. Most assertions would catch the regression they name, and the `test.fail` markers mostly fail for the stated reason. The headline problem is that `images-and-snapshots` starts on the VM that `image-scan-and-extensions` leaves behind. The default "run all files" dispatch should therefore fail there, on every retry. The image scan test also passes when no scan result reaches the page.

###### Findings

###### Critical Issues

None.

###### Important Issues

I1. **Images spec fails when it runs after the image-scan spec** — `qase/images-and-snapshots.e2e.spec.ts:127-132` (important, new-feature)

```ts
    fs.rmSync(paths.snapshots, { recursive: true, force: true });
    fs.rmSync(lockFile, { force: true });
    [electronApp, page] = await startSlowerDesktop(testInfo, {
      kubernetes:      { enabled: false },
      containerEngine: { name: ContainerEngine.MOBY, allowedImages: { enabled: false } },
    });
```

This `beforeAll` keeps the previous VM. Playwright sorts files by name, so `image-scan-and-extensions` runs just before it. That spec uninstalls Newman at its line 254, but `uninstall()` (`pkg/rancher-desktop/main/extensions/extensions.ts:518-563`) never removes the image. The page protects only images of installed extensions (`pkg/rancher-desktop/pages/Images.vue:68-78`), so Newman becomes a third deletable image. "Available for 2 of the …" (line 191) and "Delete 2 images?" (line 93) then see 3. Retries reuse the same VM, so all three attempts fail.

Unproven: this needs the real backend. Dispatch the workflow with `tests` set to `image-scan-and-extensions images-and-snapshots`. I expect line 191 to fail with "Available for 3 of the …".

Fix: reset first, as the other real-backend specs do. Import `reopenLogs` from `@pkg/utils/logging`. Keep the snapshot removal, because a factory reset preserves snapshots.

```diff
     fs.rmSync(paths.snapshots, { recursive: true, force: true });
     fs.rmSync(lockFile, { force: true });
+    await tool('rdctl', 'reset', '--factory');
+    reopenLogs();
     [electronApp, page] = await startSlowerDesktop(testInfo, {
```

I2. **The scan test passes when no scan result reaches the page** — `qase/image-scan-and-extensions.e2e.spec.ts:158-160` (important, gap)

```ts
    // The page shows the table only if the scan succeeded.  The table can be
    // empty, because the image may not have any known vulnerabilities.
    await expect(page.getByRole('columnheader', { name: 'Vulnerability ID' })).toBeVisible();
```

The test is named "scanning an image shows its vulnerabilities", but it checks only a column header. The table appears whenever the process exits with 0. `jsonOutput` starts as `'null'` (`pkg/rancher-desktop/pages/images/scans/_image-name.vue:69`). If the `ok:images-process-output` message (line 130) never arrives, or Trivy renames `Results` (line 91), `vulnerabilities` is `undefined`. The table then falls back to an empty list (`pkg/rancher-desktop/components/ImagesScanResults.vue:36-39`) with the same header. The comment admits the table can be empty, but the choice of image causes that.

To prove it, delete the listener at `_image-name.vue:130-132`. I expect this test to stay green.

Fix: scan an image pinned to an old tag or digest with known vulnerabilities, and require at least one row whose ID matches `/CVE-\d+/`. I haven't checked which mirrored image qualifies, so I offer no diff.

I3. **The Preferences spec claims RD-65, but no spec pulls through the UI with containerd** — `qase/preferences.e2e.spec.ts:20-23` (important, gap)

```ts
 * Replaces the UI checks of the manual QASE cases RD-20, RD-23 to RD-26, RD-29,
 * RD-31, RD-32, RD-64 to RD-68, RD-71, RD-74, RD-75, RD-159, RD-162 and RD-188.
 * The tests check that each control changes its setting.  The mock backend
 * ignores the settings, so tests in bats/tests check what they do to the VM.
```

RD-65 is the containerd variant of RD-64. Its steps 3 to 7 pull from the Images page and expect `nerdctl`'s refusal message there. This spec uses the mock backend. The only spec that pulls through the page uses moby (`qase/kubernetes-version-and-image-pull.e2e.spec.ts:120`) and doesn't claim RD-65. `allowed-images.bats` pulls with the CLI. Retiring RD-65 therefore loses the containerd UI check, and neither the header nor the commit message says so.

RD-67 step 5 also asks for a duplicate made by editing an existing pattern. Lines 305-318 try duplicates only through the new-item field.

Fix: run the two pull tests with containerd as well, or drop RD-65 from this header and the commit message. For RD-67, edit `rancher/[^/]+` to `busybox` and expect the duplicate error.

###### Suggestions

S1. **The state-filter and error-banner markers differ: any banner satisfies this one** — `qase/port-forwarding-and-containers.e2e.spec.ts:308-310` (suggestion, gap)

```ts
      test.fail('stopping the container of a pod does not show an error', async() => {
        await expect(page.locator('.containers .banner')).toHaveCount(0, { timeout: 10_000 });
      });
```

The same banner also shows errors from listing containers and namespaces (`pkg/rancher-desktop/pages/Containers.vue:267-279`). Once #7952 is fixed, an unrelated listing error would keep this test "failing as expected" and hide the fix.

Fix: filter the banner by the text of the #7952 error. That text isn't in the CI logs I have, so take it from a trace.

S2. **Several negative checks run before the app could have acted** — `qase/images-and-snapshots.e2e.spec.ts:148-151` (suggestion, gap)

```ts
    await bulkDelete('Cancel');
    for (const name of images) {
      await expect(imageRow(name)).toBeVisible();
    }
```

`bulkDelete()` returns once the stub has recorded the message box. The rows are still visible at that moment, even if the app ignores "Cancel". The same pattern appears at:

- `images-and-snapshots.e2e.spec.ts:219`: reads the setting right after the dialog closes.
- `kubernetes-version-and-image-pull.e2e.spec.ts:107-108`: with the list disabled, the notice is also absent before `settings-read` arrives (`pkg/rancher-desktop/pages/images/add.vue:57,76`).
- `kubernetes-version-and-image-pull.e2e.spec.ts:150`: reads the version while the answer is still on its way.
- `reset-and-snapshot-dialogs.e2e.spec.ts:250-251`: checks the page and the settings file right after "Cancel".

Later tests would catch some of these, but under the wrong name.

Fix: check after something that proves the app moved on. For the images, run `docker images`. For the notice, check again after the pull succeeds.

S3. **A moby regression in the image name is reported as a skip** — `qase/port-forwarding-and-containers.e2e.spec.ts:283` (suggestion, gap)

```ts
      test.skip(!shownName.includes('sha256:'), `${ engine } shows the image as ${ shownName }, without a digest`);
```

RD-184 step 10 requires a shortened hash with moby, and the CI log shows the moby variant running. If moby stopped showing it, this test would skip instead of failing. Only RD-185 allows for names that aren't shortened.

Fix: skip only for containerd.

```diff
-      test.skip(!shownName.includes('sha256:'), `${ engine } shows the image as ${ shownName }, without a digest`);
+      test.skip(isContainerd && !shownName.includes('sha256:'), `${ engine } shows the image as ${ shownName }, without a digest`);
+      expect(shownName).toContain('sha256:');
```

S4. **RD-184 and RD-185 are "replaced" without clicking the port link** — `qase/port-forwarding-and-containers.e2e.spec.ts:199-201` (suggestion, gap)

```ts
      await expect(cells.nth(4)).toHaveText(`${ publishedPort }:80`);
      await expect(cells.nth(5)).toHaveText(/\w/);
      await expect.poll(() => fetchPage(publishedPort)).toContain(welcome);
```

Steps 4 and 8 of both cases click the port link. The test checks the link's text, then fetches the port from Node. The jest spec `Containers.spec.ts:238` calls the click handler directly, so nothing checks that the rendered link reaches it. The header (lines 14-15) says the cases are replaced and doesn't mention this.

Fix: stub `shell.openExternal`, click the link, and expect `http://localhost:5500`. The page calls Electron's `shell` from the renderer, so first confirm that a stub in the main process intercepts it. Otherwise, name the omission in the header.

S5. **RD-186 step 4 is only half covered** — `qase/status-help-and-snapshot-names.e2e.spec.ts:225-229` (suggestion, gap)

```ts
  test('the page shows a name made of quotes', async() => {
    const card = snapshotCard(quotesName);

    await navPage.navigateTo('Snapshots');
    await expect(card.getByRole('heading')).toHaveText(quotesName);
```

The case creates a snapshot named `""` through the UI and expects the progress dialog to show that name. Here the snapshot is written to disk at line 47, so neither the dialog nor the `rdctl snapshot create` argument sees the quotes. BATS creates `@#$%`, but never quotes. The commit message names only the "Created" banner as left out.

Fix: run the last test (lines 236-252) for `quotesName` too, with `fs.rmSync(settingsFile, { force: true })`. Mention in the header that a successful creation with that name stays untested.

S6. **Five identical copies of `clickAndWait`, and more shared helpers** — `qase/preferences.e2e.spec.ts:46-55` (suggestion, enhancement)

```ts
async function clickAndWait<T>(button: Locator, event: Promise<T>): Promise<T> {
  const [result] = await Promise.all([event, button.click().catch(() => event)]);

  return result;
}
```

The function is byte-identical in five specs, and `sudo-prompt-and-engine-switch.e2e.spec.ts:123-127` inlines it again. Other repeated helpers:

- The message-box stub is in three specs, and a fourth variant is in `image-scan-and-extensions`.
- `snapshotCard` is in three specs.
- `seedSnapshot`, `setAllowedImages`, `closeDialog` and `openPreferences` are in two each.

The helper also drops the click's own error. When a click fails, the report shows only that the event never arrived.

Fix: put them in `qase/utils.ts` in the setup commit `dbd8b46df`, so each branch can import them. Log the click error before waiting for the event.

S7. **The workflow's example matches no file** — `.github/workflows/qase-e2e.yaml:7` (suggestion, new-feature)

```yaml
        description: Test files to run, separated by spaces (e.g. "reset-dialogs"); leave empty for all.
```

Playwright treats the argument as a regular expression on the file path. The file is `reset-and-snapshot-dialogs.e2e.spec.ts`, so `reset-dialogs` selects nothing. The run fails with an error, but only after the full build.

Fix: use `"diagnostics"` or `"reset-and-snapshot-dialogs"` as the example.

###### Design Observations

**Concerns**

- **Each spec's starting state depends on the file before it** (in-scope). Six specs start with a factory reset, and three don't: `images-and-snapshots`, `reset-and-snapshot-dialogs` and `status-help-and-snapshot-names`. I1 is the case that breaks. The other two use the mock backend, and I found no leftover that would fail them. A shared `freshStart()` helper that removes snapshots and the lock file, resets, and reopens the logs would remove this class of problem.
- **The 9p options have no effective VM check** (future). The Preferences header says that BATS checks what the settings do to the VM. `bats.yaml` never sets `RD_MOUNT_TYPE`, and `volumes.bats` marks its 9p cases as known failures. CI therefore never checks the RD-159 options beyond `settings.json`.

**Strengths**

- The Kubernetes reset test records the IPC modes and compares the whole list. A "Cancel" that triggered a reset would add an entry and fail it.
- Seeding snapshots on disk and deleting `settings.json` gives fast failure paths that repeat reliably with the mock backend.
- The network test goes online, offline and online again, so a status that never changes can't pass.
- Splitting each known bug into its own `test.fail` keeps the surrounding checks strict.

###### Testing Assessment

I ran none of the specs, because the prompt forbids it. Gaps, most important first:

1. **I2**: a scan whose result never arrives. Users would see an empty table, which reads as "no vulnerabilities". The jest spec for `_image-name.vue` covers only the parsing.
2. **I3**: refused and allowed pulls through the Images page with containerd, and a duplicate pattern made by editing.
3. **S5**: creating a snapshot named `""` through the UI.
4. **S4**: the wiring of the port link. Jest already covers its handler.

The `test.fail` tests, checked by reading:

| Test | Fails only for the stated reason? |
|---|---|
| Snapshot "Created" message | Yes |
| Snapshot "Cancelled creation" message | Yes; it stays red until both bugs named in its comment are fixed |
| Backend restart after a cancelled snapshot | Yes; the 120 s limit leaves room, since a full restore and restart took 50 s in CI |
| Apply stays disabled for a second duplicate | Yes |
| Filter by state | Yes |
| No error after stopping a pod's container | No, see S1 |
| Deleting a pod's stopped container | Yes |

###### Documentation Assessment

- The headers of `preferences` (I3), `port-forwarding-and-containers` (S4) and `status-help-and-snapshot-names` (S5) claim more than the tests do.
- The workflow input's example needs a file name that exists (S7).
- The other cross-references I checked are accurate: `up-downgrade-k8s.bats`, `allowed-images.bats` and `bats/qase/reset-and-snapshots.bats` cover what the headers say.

###### Commit Structure

Each spec commit is one self-contained concept. The message of `d6fe5fbe1` needs the same correction as the header in I3. The message of `0931a50cd` should name the omission in S5.

###### Acknowledged Limitations

- **Code comment**: "QASE disconnects the network to make the installation fail. A CI runner can't do that, so the test turns on the allowed-images list" (`qase/image-scan-and-extensions.e2e.spec.ts:219-221`). The substitute still exercises the error banner.
- **Code comment**: "Playwright can't click "Open main window" in the tray menu. Start the app a second time instead." (`qase/preferences.e2e.spec.ts:418-420`). I confirmed that the tray menu and the `second-instance` handler both call `openMain()`.
- **Code comment**: "Port forwarding goes through the Kubernetes API, so one engine is enough." (`qase/port-forwarding-and-containers.e2e.spec.ts:178`).
- **Code comment**: "Creating a snapshot fails without the settings file. The dialog then stays open, so the test has time to check it." (`qase/status-help-and-snapshot-names.e2e.spec.ts:241-242`).
- **Commit messages**: the tray menu, window focus, real notifications and the Epinio extension are named as untested or replaced.

###### Coverage Summary

| File | Result |
|---|---|
| `.github/workflows/bats.yaml` | Reviewed, no issues |
| `.github/workflows/qase-e2e.yaml` | S7 |
| `bats/tests/helpers/load.bash` | Reviewed, no issues |
| `jest.config.js` | Trivial |
| `package.json` | Trivial |
| `qase/diagnostics.e2e.spec.ts` | Reviewed, no issues. Lines 106 and 111 read settings without polling, but the store redraws the row only after the settings request returns |
| `qase/image-scan-and-extensions.e2e.spec.ts` | I2, S6; its leftover state causes I1 |
| `qase/images-and-snapshots.e2e.spec.ts` | I1, S2, S6 |
| `qase/kubernetes-version-and-image-pull.e2e.spec.ts` | S2, S6; related to I3 |
| `qase/playwright-config.ts` | Reviewed, no issues. The nine files took about 21 minutes in total in the CI logs, against a 120-minute limit |
| `qase/port-forwarding-and-containers.e2e.spec.ts` | S1, S3, S4, S6 |
| `qase/preferences.e2e.spec.ts` | I3, S6 |
| `qase/reset-and-snapshot-dialogs.e2e.spec.ts` | S2, S6 |
| `qase/status-help-and-snapshot-names.e2e.spec.ts` | S5, S6 |
| `qase/sudo-prompt-and-engine-switch.e2e.spec.ts` | S6 |

**Verification record**

- **Executed:**
  - Sorted the spec names with `localeCompare`, the call in Playwright's file collector. `image-scan-and-extensions` comes directly before `images-and-snapshots`.
  - Matched `reset-dialogs` against the spec names as a regular expression. It matched none.
  - Ran a copy of the page's result parsing in Node. A renamed `Results` key and `null` output both gave `undefined`. This was a reproduction, not the component itself.
  - Hashed the five `clickAndWait` functions. All five hashes were equal.
  - Searched `bats/`, `e2e/` and `qase/` for containerd pulls through the UI, port-link clicks and quoted snapshot names. I found none.
- **Reasoned from source:** I1, the effect of a missing scan message in I2, all of S1 to S5, and the `test.fail` table.
- **Supplied by the prompt:** the `eslint` and `tsc` results, and the pass or fail result of each CI run.
- **Blocked:** running any spec, because they start Rancher Desktop and delete its data.

### [Codex GPT 6.3 Astra]

###### Executive Summary

The branch adds a separate, manually dispatched Playwright suite covering nine groups of QASE cases. The main concerns are destructive tests enabled by an ambiguous environment variable, incomplete isolation between specs, and assertions that accept failures unrelated to the documented product bugs. Several manual UI operations also remain untested despite the replacement claims. The supplied single-file Linux runs do not establish that the complete suite works together.

| Review | Assessment |
|---|---|
| Verdict | Request changes |
| Coverage | 15 of 15 changed files reviewed |
| Critical | 0 |
| Important | 12 |
| Suggestions | 7 |
| Human review | Required for destructive host-file fixtures, combined execution and platform-specific reset behavior |
| Verification | Source inspection, isolated Node probes and supplied CI logs |

###### Findings

###### Critical Issues

None.

###### Important Issues

I1. **A false-valued CI variable enables every destructive spec** — `qase/status-help-and-snapshot-names.e2e.spec.ts:29` (important, new-feature)

```ts
test.skip(!process.env.CI, 'These tests delete all Rancher Desktop data, so they only run in CI.');
```

The guard accepts `CI=false` and `CI=0`. Both are nonempty strings. Once enabled, lines 43–45 delete settings, the backend lock and snapshots. The same guard appears in diagnostics:29, image-scan-and-extensions:31, images-and-snapshots:30, kubernetes-version-and-image-pull:28, port-forwarding-and-containers:33, preferences:32, reset-and-snapshot-dialogs:27 and sudo-prompt-and-engine-switch:34. The new entry point at `package.json:56` makes this reachable outside the workflow. The worst outcome is silent loss of local data.

```js repro
// Save as .scratch/guards.cjs and run node .scratch/guards.cjs
const fs = require('node:fs');
const specs = fs.readdirSync('qase').filter(f => f.endsWith('.spec.ts'));
for (const CI of [undefined, '', 'false', '0', 'true']) {
  const allowed = specs.filter(f => {
    const guard = fs.readFileSync('qase/'+f,'utf8').match(/test.skip\((!process.env.CI),/)[1];
    return !Function('process','return '+guard)({env:{CI}});
  });
  console.log(JSON.stringify(CI),allowed.length);
}
```

```text repro-output
undefined 0
"" 0
"false" 9
"0" 9
"true" 9
```

Fix: Require an explicit disposable-environment opt-in, set only in `.github/workflows/qase-e2e.yaml:49-51`, and centralize the check for all nine specs.

```diff
- test.skip(!process.env.CI, 'These tests delete all Rancher Desktop data, so they only run in CI.');
+ test.skip(process.env.RD_QASE_DISPOSABLE !== '1', 'Requires a disposable Rancher Desktop installation.');
```

I2. **The plugin fixture destroys existing plugins and leaves its replacements behind** — `qase/sudo-prompt-and-engine-switch.e2e.spec.ts:57-58` (important, new-feature)

```ts
  fs.rmSync(link, { force: true });
  fs.symlinkSync(target, link);
```

The destination at line 24 is the user's Docker plugin directory. Lines 77–78 replace both plugin entries, including regular files and unrelated symlinks. Teardown at line 98 restores neither entry and leaves the temporary directory from line 71. Rancher Desktop deliberately ignores foreign targets in `pkg/rancher-desktop/integrations/unixIntegrationManager.ts:142-144,206-208`. RD-51 explicitly requires cleanup at `.scratch/stage/qase-cases.md:555`.

The following executed probe also demonstrates I4.

```js repro
// Save as .scratch/fixtures.cjs and run node .scratch/fixtures.cjs
const fs = require('node:fs'), path = require('node:path');
const { stripTypeScriptTypes } = require('node:module');
const isEqual = require('node:util').isDeepStrictEqual;
const dir = fs.mkdtempSync('.scratch/fixtures-');
const read = (f,a,b) => fs.readFileSync(f,'utf8').split('\n').slice(a-1,b).join('\n');
const pluginDir = dir;
const replace = eval('('+stripTypeScriptTypes(read('qase/sudo-prompt-and-engine-switch.e2e.spec.ts',54,59))+')');
const name = 'docker-buildx', file = path.join(dir,name);
fs.writeFileSync(file,'original');
replace(name,'foreign-file');
console.log('plugin now points to',fs.readlinkSync(file));
const source = 'pkg/rancher-desktop/integrations/manageLinesInFile.ts';
const code = [[9,11],[68,149],[187,249]].map(r=>read(source,...r)).join('\n').replaceAll(/export (default )?/g,'');
const manage = eval(stripTypeScriptTypes(code)+'\nmanageLinesInFile');
(async()=>{
  const rc = path.join(dir,'.bashrc');
  await manage(rc,['export PATH="demo:$PATH"'],true);
  console.log('Automatic',fs.existsSync(rc));
  await manage(rc,[],false);
  try { fs.readFileSync(rc,'utf8'); } catch(e) { console.log('Manual',e.code); }
})();
```

```text repro-output
plugin now points to foreign-file
Automatic true
Manual ENOENT
```

Fix: Use a disposable home directory or preserve existing entries before setup. Restore them in a `finally` block that also covers partial setup failures. Remove only fixture-owned links and clean up their temporary targets afterwards.

I3. **The preceding extension spec can invalidate the bulk-delete fixture** — `qase/images-and-snapshots.e2e.spec.ts:127-132` (important, new-feature)

```ts
    fs.rmSync(paths.snapshots, { recursive: true, force: true });
    fs.rmSync(lockFile, { force: true });
    [electronApp, page] = await startSlowerDesktop(testInfo, {
      kubernetes:      { enabled: false },
      containerEngine: { name: ContainerEngine.MOBY, allowedImages: { enabled: false } },
    });
```

The setup keeps the existing VM. `qase/image-scan-and-extensions.e2e.spec.ts:207,254-265` installs and uninstalls Newman. Uninstallation removes containers, files and registration at `pkg/rancher-desktop/main/extensions/extensions.ts:541-565,577-583`, leaving the image. Shutdown at `e2e/utils/TestUtils.ts:201,241-242` also preserves it. The image becomes deletable under `pkg/rancher-desktop/pages/Images.vue:63-77`, contradicting the exact count at lines 93 and 191. Playwright discovers the extension spec first under its filename ordering at `.scratch/stage/node_modules/playwright/lib/runner/index.js:2392`.

```js repro
// Save as .scratch/images.cjs and run node .scratch/images.cjs
const fs = require('node:fs');
const read = (f,a,b) => fs.readFileSync('pkg/rancher-desktop/'+f,'utf8')
  .split('\n').slice(a-1,b).join('\n');
const p = eval('({'+read('pages/Images.vue',63,78).replaceAll(': string[]','')
  +read('components/Images.vue',392,394).replace(': Image','')+'})');
const installed = ['ghcr.io/rancher-sandbox/rancher-desktop/rdx-host-api-test','julianb90/tachometer'];
for (const extra of [[],['joycelin79/newman-extension']]) {
  p.images = ['ghcr.io/rancher-sandbox/rancher-desktop/rdx-proxy','ghcr.io/rancher-sandbox/bats/alpine',
    'ghcr.io/rancher-sandbox/bats/busybox',...installed,...extra].map(imageName=>({imageName}));
  const protectedImages = p.protectedImages.call({rancherImages:p.rancherImages(), installedExtensionImages:installed});
  console.log(p.images.filter(row=>p.isDeletable.call({protectedImages},row)).length);
}
```

```text repro-output
2
3
```

Unproven: The probe executes the actual image predicates with modeled VM contents. Confirm the combined run on a disposable VM, including a retry.

Fix: Reset the VM before this spec, following `qase/image-scan-and-extensions.e2e.spec.ts:127-128`. Retain explicit snapshot cleanup and import `reopenLogs`.

```diff
     fs.rmSync(paths.snapshots, { recursive: true, force: true });
     fs.rmSync(lockFile, { force: true });
+    await tool('rdctl', 'reset', '--factory');
+    reopenLogs();
     [electronApp, page] = await startSlowerDesktop(testInfo, {
```

I4. **Removing the managed PATH can legitimately remove `.bashrc`** — `qase/preferences.e2e.spec.ts:172,183-186` (important, new-feature)

```ts
    const readBashrc = () => fs.readFileSync(path.join(os.homedir(), '.bashrc'), 'utf-8');
```

On a clean home, Automatic creates `.bashrc` through `pkg/rancher-desktop/integrations/pathManagerImpl.ts:136-142` and `manageLinesInFile.ts:75-81`. Manual removes the resulting empty file at `manageLinesInFile.ts:103-107`. The read at line 186 then throws `ENOENT` despite correct application behavior. Playwright evaluates the polling callback outside the matcher retry block at `.scratch/stage/node_modules/playwright/lib/matchers/expect.js:13427-13433`.

The executed filesystem probe in I2 reproduced this result. This is a loud failure on runners without an existing `.bashrc`.

Fix: Treat only a missing file as empty content.

```diff
-    const readBashrc = () => fs.readFileSync(path.join(os.homedir(), '.bashrc'), 'utf-8');
+    const readBashrc = () => {
+      try {
+        return fs.readFileSync(path.join(os.homedir(), '.bashrc'), 'utf-8');
+      } catch (error: any) {
+        if (error.code === 'ENOENT') {
+          return '';
+        }
+        throw error;
+      }
+    };
```

I5. **The keep-cache assertions contradict Windows factory-reset behavior** — `qase/reset-and-snapshot-dialogs.e2e.spec.ts:95-97` (important, new-feature)

```ts
  await expect.poll(() => fs.existsSync(paths.appHome), { timeout: 60_000 }).toBe(false);
  expect(fs.existsSync(settingsFile)).toBe(false);
  await expect.poll(() => fs.existsSync(cacheMarker), { timeout: 60_000 }).toBe(keepCache);
```

On Windows, `src/go/rdctl/pkg/paths/paths_windows.go:35-40` puts the cache inside `appHome`. Keeping cached images preserves the parent and only retains `cache/k3s` and `cache/k3s-versions.json` at `src/go/rdctl/pkg/factoryreset/factory_reset_windows.go:143-164`. The marker at line 20 sits outside both retained entries. The `true` case at line 258 therefore expects two impossible results. This is a latent, loud failure on the planned Windows run.

Unproven: Windows execution requires a disposable Windows installation. The Windows deletion list establishes the conflicting expectations.

Fix: Place the marker inside `cache/k3s`, create its parent at line 83, and poll for removal of settings and disposable application data. Require removal of the entire application directory only where the platform contract permits it.

I6. **The expected backend failure also accepts an inaccessible API or a crashed backend** — `qase/images-and-snapshots.e2e.spec.ts:282-286` (important, new-feature)

```ts
  test.fail('the backend restarts after the snapshot was cancelled', async() => {
    const getState = async() => JSON.parse(await tool('rdctl', 'api', '/v1/backend_state')).vmState;

    // DISABLED means that the backend is running without Kubernetes.
    await expect.poll(getState, { timeout: 120_000 }).toBe('DISABLED');
```

Issue 7950 concerns a stopped backend. At lines 283–286, an API error, malformed JSON, or a persistent `ERROR` state also produces an accepted failure. Playwright 1.66.0 sets the expected status at `.scratch/stage/node_modules/playwright/lib/common/index.js:2909-2910` and compares status alone at lines 2647–2656. The supplied two-minute failure at `.scratch/stage/ci/51670000941.log:7126` establishes a timeout without identifying the final state.

```js repro
// Save as .scratch/outcomes.cjs and run node .scratch/outcomes.cjs
const fs = require('node:fs');
const lib = fs.readFileSync('.scratch/stage/node_modules/playwright/lib/common/index.js','utf8').split('\n');
const outcome = eval('('+lib.slice(2633,2660).join('\n')+')');
for (const error of ['STOPPED','ERROR','invalid JSON','rm not sent']) {
  console.log(error, outcome({expectedStatus:'failed',results:[{status:'failed',error}]}));
}
```

```text repro-output
STOPPED expected
ERROR expected
invalid JSON expected
rm not sent expected
```

Fix: Perform API reads and state validation in an ordinary test. After the restart allowance expires, verify the specific `STOPPED` outcome before applying an expected-failure annotation to the final restart assertion. Propagate transport and parsing errors.

I7. **The pod expected failures accept unrelated errors and missing delete commands** — `qase/port-forwarding-and-containers.e2e.spec.ts:308-309,315-326` (important, new-feature)

```ts
      test.fail('stopping the container of a pod does not show an error', async() => {
        await expect(page.locator('.containers .banner')).toHaveCount(0, { timeout: 10_000 });
```

The banner at line 309 can represent container-list and namespace failures as well as command failures, per `pkg/rancher-desktop/pages/Containers.vue:267-277`. Lines 315–318 establish that confirmation appeared. Line 326 accepts a remaining `created` row even if the confirmed removal at `Containers.vue:257-258` never executes. Both silently disguise unrelated regressions as issue 7952.

The outcome probe in I6 demonstrates the classification problem.

Unproven: On a disposable VM, suppress the removal call at `Containers.vue:258`. The confirmation should still pass and the expected failure should remain accepted.

Fix: Record the selected container ID, verify the command and its specific failure from `Containers.vue:486-520`, and distinguish the expected error from unrelated banners before marking the final assertion as expected to fail.

I8. **The published-port tests never exercise the port link** — `qase/port-forwarding-and-containers.e2e.spec.ts:199-201,211` (important, new-feature)

```ts
      await expect(cells.nth(4)).toHaveText(`${ publishedPort }:80`);
      await expect(cells.nth(5)).toHaveText(/\w/);
      await expect.poll(() => fetchPage(publishedPort)).toContain(welcome);
```

RD-184 and RD-185 explicitly require clicking the link before and after restarting the container at `.scratch/stage/qase-cases.md:1847,1859,1918,1930`. Lines 201 and 211 fetch a constant directly. Removing the click handler at `pkg/rancher-desktop/pages/Containers.vue:79` or breaking its URL construction at lines 453–458 and 565–570 leaves those requests unaffected.

Unproven: Disable the click handler in a disposable renderer build. Both current HTTP assertions should still succeed against a running nginx container.

Fix: Intercept the renderer's `shell.openExternal`, click the actual port anchor, assert the requested URL contains `localhost:5500`, and retain the HTTP response checks for both states.

I9. **The extension-switch test silently dismisses the errors RD-90 asks it to detect** — `qase/image-scan-and-extensions.e2e.spec.ts:244-247` (important, new-feature)

```ts
    for (const id of [newman, tachometer, newman]) {
      await openExtension(id);
    }
    expect(await getWindowCount()).toBe(windowCount);
```

RD-90 step 9 requires no error dialogs at `.scratch/stage/qase-cases.md:1229-1230`. Lines 57–61 record and automatically dismiss every message box. The only assertion on that recording is the earlier scan check at line 156. Lines 118–119 check body text and a specific renderer heading, while line 247 counts browser windows. A native error dialog during navigation satisfies all those checks.

Unproven: Inject a `showMessageBox` call when navigating between extensions. The recorder should receive the call without failing the current test.

Fix: Capture the message-box count immediately before switching, then verify it after each extension becomes ready.

```diff
     const windowCount = await getWindowCount();
+    const messages = (await getNativeCalls()).messageBoxes;

     for (const id of [newman, tachometer, newman]) {
       await openExtension(id);
+      expect((await getNativeCalls()).messageBoxes).toEqual(messages);
     }
```

I10. **Snapshot tests do not establish that the main window is blocked** — `qase/images-and-snapshots.e2e.spec.ts:115-119,246-250` (important, new-feature)

```ts
    await expect(dialog.getByRole('heading', { name: title, exact: true })).toBeVisible();
    await expect(dialog.locator('.progress')).toBeVisible();
    await expect(dialog.getByRole('button')).toHaveText(['Cancel']);
    await waitForClose(dialog);
```

RD-173, RD-174 and RD-177 require preventing user interaction during operations at `.scratch/stage/qase-cases.md:1453,1510,1616-1620`. Lines 115–119 verify dialog contents. Lines 246–250 verify CLI locking. The startup-lock assertion at `qase/reset-and-snapshot-dialogs.e2e.spec.ts:235-237` has the same gap. Neither establishes native modality or main-window blocking.

Unproven: Set `modal: false` at `background.ts:1199` and retain the dialog and lock. The current assertions should still pass. `pkg/rancher-desktop/window/index.ts:541,544` supplies the default and applies overrides.

Fix: Assert the dialog's native modality and parent window, verify the non-macOS blur transition from `background.ts:1228-1230,1244-1245`, and verify interaction resumes after closure.

I11. **The quoted snapshot case bypasses creation entirely** — `qase/status-help-and-snapshot-names.e2e.spec.ts:47,225-232` (important, new-feature)

```ts
  seedSnapshot('00000000-0000-4000-8000-000000000002', quotesName);
```

RD-186 step 4 requires creating `""` through the UI, verifying its in-progress dialog and confirming successful creation at `.scratch/stage/qase-cases.md:2005-2006`. Lines 32–39 manufacture completed snapshot metadata. Lines 225–232 subsequently check display and deletion. The separate creation test at lines 240–248 uses a different name and deliberately fails. A rejection of quoted names in the creation path would escape both tests.

Unproven: Reject `""` before the creation dispatch at `pkg/rancher-desktop/pages/snapshots/create.vue:80`. The seeded snapshot should still pass its existing checks.

Fix: Exercise quoted-name creation in the real-backend snapshot spec using its `createSnapshot` helper at lines 100–107. Check the in-progress name and resulting card, then delete that additional snapshot without disturbing the existing count assertions.

I12. **The containerd allowed-image UI case has no real-backend coverage** — `qase/preferences.e2e.spec.ts:287-301` (important, new-feature)

```ts
    // https://app.qase.io/case/RD-64
    // https://app.qase.io/case/RD-65
    // https://app.qase.io/case/RD-67
    test('patterns can be added once the list is enabled', async() => {
```

RD-65 specifies containerd and requires successful and refused UI pulls at `.scratch/stage/qase-cases.md:866,889-915`. Preferences uses the mock backend at lines 40–41. The real pull tests explicitly select moby at `qase/kubernetes-version-and-image-pull.e2e.spec.ts:118-120,157-173`. The delegated BATS tests use `ctrctl` at `bats/tests/containers/allowed-images.bats:15-33,46-52`, bypassing the renderer and its nerdctl error display.

Unproven: Suppress the refused-pull error presentation for containerd only. The current QASE pull assertions should remain green.

Fix: Exercise the pull cases with both engines, including a changed or deleted pattern. Keep the Kubernetes upgrade tests in their existing single-engine group to avoid unnecessary repetition.

###### Suggestions

S1. **Require the shortened digest on moby before testing its tooltip** — `qase/port-forwarding-and-containers.e2e.spec.ts:283-285` (suggestion, new-feature)

```ts
      test.skip(!shownName.includes('sha256:'), `${ engine } shows the image as ${ shownName }, without a digest`);
      await imageName.hover();
      await expect(page.getByText(new RegExp(shownName.replace('..', '[0-9a-f]{58}')))).toBeVisible();
```

RD-184 requires truncation at `.scratch/stage/qase-cases.md:1873-1874`. RD-185 permits an image without a digest at line 1960. Line 283 applies that exception to both. A full digest also matches its own visible cell at line 285 because the replacement changes nothing. The isolated regex probe confirmed both cases.

Fix: Limit the skip to containerd, require the abbreviated shape produced by `pkg/rancher-desktop/pages/Containers.vue:524-534`, and scope the full-name assertion to the tooltip.

```diff
-      test.skip(!shownName.includes('sha256:'), `${ engine } shows the image as ${ shownName }, without a digest`);
+      test.skip(isContainerd && !shownName.includes('sha256:'), 'No digest to abbreviate');
+      expect(shownName).toMatch(/sha256:[0-9a-f]{3}\.\.[0-9a-f]{3}$/);
```

S2. **Check the cancellation result after the image deletion handler settles** — `qase/images-and-snapshots.e2e.spec.ts:148-151` (suggestion, new-feature)

```ts
    await bulkDelete('Cancel');
    for (const name of images) {
      await expect(imageRow(name)).toBeVisible();
    }
```

The rows were visible before the click. `bulkDelete` finishes when the native request is recorded at lines 86–96. The renderer decides whether to send the deletion request later at `pkg/rancher-desktop/components/Images.vue:341-350`. Immediate visibility can therefore pass after a broken cancellation. The later select-all test at lines 186–191 provides some indirect coverage, reducing the impact.

Fix: Record the deletion IPC and allow the renderer to finish processing the response. Assert that no deletion was requested and verify both images through a fresh engine read, following the existing read at line 203.

S3. **Exercise the separate duplicate-edit path** — `qase/preferences.e2e.spec.ts:308-314,337-339` (suggestion, new-feature)

```ts
      await patternRow('busybox').dblclick();
      await preferences.page.getByTestId('item-edit-busybox').fill('alpine');
      await preferences.page.getByTestId('item-edit-busybox').press('Enter');
```

The duplicate cases at lines 308–314 use the creation input. The existing-row edit at lines 337–339 changes to a unique value. RD-67 additionally requires editing into a duplicate and deleting and retyping the last character at `.scratch/stage/qase-cases.md:960-965`. The component has separate validation branches for creation and editing at `.scratch/stage/node_modules/@rancher/components/dist/@rancher/components.common.js:29222-29229,29237-29245`.

Fix: Attempt an existing-row edit to a case-insensitive duplicate. Check its error and disabled Apply state. Restore the original final character and verify a blur commits a valid subsequent edit.

S4. **Verify that Show logs opens the correct directory** — `qase/reset-and-snapshot-dialogs.e2e.spec.ts:197,213-215` (suggestion, new-feature)

```ts
    await expect(dialog.getByText('Show logs')).toBeVisible();
    await closeDialog(dialog, 'Close');
```

RD-180 and RD-181 require clicking Show logs at `.scratch/stage/qase-cases.md:1714-1715,1757-1758`. Line 197 checks visibility only. Lines 213–215 omit the link check altogether. The renderer sends `show-logs` at `pkg/rancher-desktop/pages/snapshots/dialog.vue:111-112,240`, and `background.ts:1035-1036` opens the directory. A broken handler would remain undetected.

Fix: Stub `shell.openPath` in the main process, click the link in both dialogs, and assert the configured log directory from `e2e/utils/TestUtils.ts:366,376`. Return an empty error string from the stub to avoid opening a GUI.

S5. **Changing every Behavior checkbox together conceals swapped bindings** — `qase/preferences.e2e.spec.ts:199-216` (suggestion, new-feature)

```ts
          autoStart:            checked,
          startInBackground:    checked,
          window:               { quitOnClose: checked },
          hideNotificationIcon: checked,
```

Every persisted field has the same expected value at lines 212–215. Swapping two complete checkbox bindings at `pkg/rancher-desktop/components/preferences/ApplicationBehavior.vue:52-55,65-68,72-74,83-85` would still produce the expected settings after each pass. RD-188 uses distinct combinations at `.scratch/stage/qase-cases.md:2038-2055`.

Fix: Toggle one checkbox per application of settings, checking that the other three retain their previous values. Alternatively use distinct combinations across several passes so each field has a unique sequence.

S6. **Both workflow dispatch examples select nonexistent tests** — `.github/workflows/qase-e2e.yaml:7` (suggestion, new-feature)

```yaml
        description: Test files to run, separated by spaces (e.g. "reset-dialogs"); leave empty for all.
```

Playwright interprets the input as a regular expression at `.scratch/stage/node_modules/playwright/lib/common/index.js:378-382,2226-2229`. The example matches no spec. The BATS example at `.github/workflows/bats.yaml:15` similarly names `../qase/reset`, while the supplied counterpart is `reset-and-snapshots.bats`. `.github/workflows/bats/get-tests.py:85-92` requires an actual file. Both errors fail loudly.

Fix: Use the real filenames in the dispatch descriptions.

```diff
-        description: Test files to run, separated by spaces (e.g. "reset-dialogs"); leave empty for all.
+        description: Test files to run, separated by spaces (e.g. "reset-and-snapshot-dialogs"); leave empty for all.
```

Apply the corresponding change to `../qase/reset-and-snapshots` in the BATS workflow.

S7. **Share the repeated window and native-dialog helpers** — `qase/images-and-snapshots.e2e.spec.ts:37-41` (suggestion, enhancement)

```ts
async function clickAndWait<T>(button: Locator, event: Promise<T>): Promise<T> {
  const [result] = await Promise.all([event, button.click().catch(() => event)]);

  return result;
}
```

The same workaround appears in kubernetes-version-and-image-pull:35–39, preferences:51–55, reset-and-snapshot-dialogs:49–53 and status-help-and-snapshot-names:68–72, with an inline variant in sudo-prompt-and-engine-switch:123–127. The native confirmation recorder is also repeated in images-and-snapshots:80–90, kubernetes-version-and-image-pull:61–72 and port-forwarding-and-containers:51–64.

Fix: Put these helpers in a shared QASE utility. Preserve the ability to register the wait before clicking, bound the wait, and retain the original click error if the expected event never arrives. Extend `e2e/pages/images-page.ts:12-13` for shared image-row selection.

###### Design Observations

###### Concerns

- **(in-scope) Fixture ownership.** A shared setup layer should establish the disposable-environment requirement, reset policy, log reopening and cleanup ownership. I1–I4 illustrate the consequences of implementing those decisions independently.
- **(in-scope) Expected failures.** Separate ordinary prerequisite assertions from narrowly scoped expected failures. Record the observed state or error alongside each known bug. I6 and I7 otherwise allow a green result with an entirely different diagnosis.
- **(future) Case traceability.** Maintain a compact mapping of automated steps, delegated BATS checks and remaining manual steps. This would distinguish coverage of an individual control from replacement of a complete QASE case.

###### Strengths

- The separate Playwright configuration preserves the existing PR suite's discovery boundaries.
- The port-forwarding checks exercise actual HTTP responses and verify connection refusal after cancellation at `qase/port-forwarding-and-containers.e2e.spec.ts:139-144`.
- The diagnostics test restores the edited login-file contents in `finally` at `qase/diagnostics.e2e.spec.ts:146-152`.
- The namespace test waits for a Kubernetes-specific image before checking nginx at `qase/port-forwarding-and-containers.e2e.spec.ts:242-246`, avoiding a misleading match from the previous namespace.

###### Testing Assessment

###### Required coverage

| Finding | Deciding check from Testing #11 |
|---|---|
| I1, I2 | Silent, lasting damage to files outside the intended test fixture |
| I3 | Cross-file state and retry dependence, absent from individual CI runs |
| I4, I5 | Valid initial filesystem states and currently untested platform behavior |
| I6, I7 | Existing tests accept unrelated failures without identifying the actual cause |
| I8 | A broken user-facing link survives the direct HTTP checks |
| I9 | An unexpected native error is silently dismissed |
| I10 | Dialog presence and CLI locking do not establish user interaction blocking |
| I11 | Manufacturing completed metadata bypasses the required creation path |
| I12 | Existing CLI coverage bypasses the engine-specific renderer behavior |

###### Optional coverage

| Finding | Deciding check from Testing #11 |
|---|---|
| S1 | The tooltip test can skip or match its own input |
| S2 | A later test indirectly detects deletion of the selected images |
| S3 | Creation and editing use separate validation paths |
| S4 | An existing visible link does not establish its click behavior |
| S5 | Identical expected values conceal incorrectly connected controls |

###### Verification record

| Verification | Method | Result |
|---|---|---|
| Changed-file inventory and attribution | Executed `git diff`, `git log` and `git blame` | All 15 files examined. Flagged spec lines belong to their respective introducing commits. |
| Diff integrity | Executed `git diff --check d036a7903..HEAD` and Python comparison against `.scratch/diff.patch` | No whitespace errors. All ten new QASE files matched the patch additions. |
| CI guard evaluation | Executed isolated Node probe in I1 | Both false-valued strings enabled all nine files. |
| Plugin and PATH fixtures | Executed isolated Node probe in I2 | Existing regular file replaced by a symlink. Removing the managed-only `.bashrc` produced `ENOENT`. |
| Image protection | Executed isolated Node probe in I3 | Two deletable images became three with an uninstalled Newman image. The first extraction attempt retained a TypeScript annotation and failed to parse. The corrected probe produced the reported counts. |
| Expected-failure classification | Executed extracted Playwright 1.66.0 outcome function in I6 | All four modeled failure causes classified as expected. |
| Digest matcher | Executed Node probe using `Containers.vue:524-535` and the spec's regex | Abbreviated digest did not match itself, full digest matched itself, plain image name selected the skip branch. |
| Discovery and workflow examples | Executed Node filename sorting and regex checks, plus Python file checks | Extension spec precedes image/snapshot spec. `reset-dialogs` matched zero files. The corrected name matched one. The staged BATS counterpart exists only under the longer name. |
| Working tree | Executed tracked-file status check | No tracked changes. The filesystem fixture was confined to `.scratch/fixtures-PqI5Ug`. |
| ESLint and TypeScript | Supplied by prompt | Passed. Not repeated. |

###### Supplied CI evidence

The following results were read from the supplied files under `.scratch/stage/ci/`. They were not rerun.

| Run | Spec | Result |
|---|---|---|
| 51668895888 | Reset and snapshot dialogs | 9 passed |
| 51670000941 | Images and snapshots | 12 passed, including expected failures |
| 51688003713 | Preferences | 15 passed, including expected failure |
| 51688233710 | Kubernetes version and pulls | 4 passed |
| 51691269948 | Diagnostics | 2 passed |
| 51692765641 | Port forwarding and containers | 17 passed, 1 skipped, 2 flaky, 1 failed |
| 51732773236 | Port forwarding and containers with the separate product fix | 20 passed, 1 skipped |
| 51869056147 | Status, help and snapshot names | 5 passed |
| 51869083720 | Image scans and extensions | 8 passed |
| 51879891438 | Sudo prompt and engine switch | 3 passed |

**Execution boundary.** All Electron, Rancher Desktop, engine and VM-dependent conclusions are reasoned from source and supplied evidence. The review restrictions prohibit running those applications or suites. The proposed GUI mutations and combined-suite verification remain for the consolidator. No Windows, macOS or complete-directory execution was available.

###### Documentation Assessment

The replacement claims would benefit from explicit step-level qualifications for I8–I12 and S3–S5. In particular, distinguish checking settings from testing the behavior those settings control. The dispatch examples need the corrections in S6.

The separate-suite rationale and descriptions of delegated backend coverage are otherwise useful.

###### Acknowledged Limitations

- `qase/diagnostics.e2e.spec.ts:30` — “Rancher Desktop does not check the PATH of bash on Windows”. The platform exclusion remains appropriate.
- `qase/images-and-snapshots.e2e.spec.ts:16-17` — “bats/qase/reset-and-snapshots.bats checks that a restored snapshot has the containers and their data.” The staged counterpart exercises that responsibility.
- `qase/images-and-snapshots.e2e.spec.ts:179-180` — “Known bug: the page never shows this message.” Creation confirmation remains an expected failure.
- `qase/images-and-snapshots.e2e.spec.ts:273-275` — “The page says "Cancelled restoration of Snap1" instead”. The cancellation-message defect remains acknowledged.
- `qase/images-and-snapshots.e2e.spec.ts:281` — “Known bug: https://github.com/rancher-sandbox/rancher-desktop/issues/7950”. The stopped backend itself is excluded from findings.
- `qase/preferences.e2e.spec.ts:22-23` — “The mock backend ignores the settings, so tests in bats/tests check what they do to the VM.” This deliberately limits backend coverage.
- `qase/preferences.e2e.spec.ts:321-322` — “every change of the text enables Apply.” The known duplicate-replacement defect remains documented.
- `qase/preferences.e2e.spec.ts:418-420` — “Playwright can't click "Open main window" in the tray menu.” Commit `d6fe5fbe1` also explicitly leaves focus verification out.
- `qase/kubernetes-version-and-image-pull.e2e.spec.ts:13-15` — “bats/tests/k8s/up-downgrade-k8s.bats checks what a version change does to workloads and images”. The delegated backend tests remain separate.
- `qase/port-forwarding-and-containers.e2e.spec.ts:178` — “Port forwarding goes through the Kubernetes API, so one engine is enough.” The single-engine forwarding choice is deliberate.
- `qase/port-forwarding-and-containers.e2e.spec.ts:270,307,322` — The comments identify issues 9518 and 7952. The product defects and the separately supplied stale-list fix are excluded from findings.
- `qase/port-forwarding-and-containers.e2e.spec.ts:331` — “nerdctl can't delete the stopped container of the pod, so use another one.” The alternate bulk-delete fixture is intentional.
- `qase/image-scan-and-extensions.e2e.spec.ts:12-14` — “These tests install Newman and Tachometer instead, so they can run without Kubernetes.” The extension substitution is disclosed.
- `qase/image-scan-and-extensions.e2e.spec.ts:42-43` — “Replace the native dialogs, notifications and browser launches, because Playwright can't see them.” Commit `87ffb1084` explicitly excludes verifying their appearance on screen.
- `qase/image-scan-and-extensions.e2e.spec.ts:158-159` — “The table can be empty, because the image may not have any known vulnerabilities.” No fixed vulnerability count is required.
- `qase/image-scan-and-extensions.e2e.spec.ts:219-221` — “the test turns on the allowed-images list, which doesn't include Tachometer.” The substitute installation failure is deliberate.
- `qase/reset-and-snapshot-dialogs.e2e.spec.ts:14-15` — “bats/qase/reset-and-snapshots.bats checks what Kubernetes resets and snapshots do to the data.” The staged counterpart covers backend operations.
- `qase/status-help-and-snapshot-names.e2e.spec.ts:105-106` — “The host stays connected, so the browser's offline event never fires.” Commit `0931a50cd` separately acknowledges the tray omission and the Deleted-banner substitution.
- `qase/sudo-prompt-and-engine-switch.e2e.spec.ts:90-91` — “sudo on CI runners doesn't need one.” The simulated password requirement is intentional.

No author responses to prior review comments were supplied.

###### Coverage Summary

All entries below reflect direct diff and source review. Findings that require live execution are identified separately above.

| File | Functions or blocks reviewed | Assessment |
|---|---|---|
| `.github/workflows/bats.yaml` | Dispatch inputs, sparse checkout, replacement of packaged tests, matrix generation | S6 |
| `.github/workflows/qase-e2e.yaml` | Dispatch and bootstrap triggers, matrix, setup, execution, artifact upload | I1, S6 |
| `bats/tests/helpers/load.bash` | Relative test filename and log-path derivation | Reviewed, no issues |
| `jest.config.js` | QASE discovery exclusion | Reviewed, no issues |
| `package.json` | Dedicated QASE test entry point | I1 |
| `qase/diagnostics.e2e.spec.ts` | Launch, settings reads, rerun, warning selection, toggles, timestamps, shell-file restoration | I1 |
| `qase/image-scan-and-extensions.e2e.spec.ts` | Native-call recording, extension readiness, allowed images, scan, host APIs, installation, navigation, uninstall | I1, I3, I9 |
| `qase/images-and-snapshots.e2e.spec.ts` | Window helpers, bulk confirmation, fixture setup, creation, restoration, locking, cancellation, expected failures | I1, I3, I6, I10, I11, S2, S7 |
| `qase/kubernetes-version-and-image-pull.e2e.spec.ts` | Version selection, confirmation, backend waits, allowed images, successful and refused pulls | I1, I12, S7 |
| `qase/playwright-config.ts` | Shared configuration inheritance and separate test directory | Reviewed, no issues |
| `qase/port-forwarding-and-containers.e2e.spec.ts` | HTTP probe, both engines, forwarding, row actions, namespaces, search, hover, expected failures, bulk deletion | I1, I7, I8, S1, S7 |
| `qase/preferences.e2e.spec.ts` | Launch, settings persistence, radio buttons, checkboxes, PATH, mounts, patterns, profiles, reopening | I1, I4, I12, S3, S5, S7 |
| `qase/reset-and-snapshot-dialogs.e2e.spec.ts` | Launch and teardown, reset modes, snapshot fixtures, failure dialogs, startup locking, cache retention | I1, I5, I10, S4, S7 |
| `qase/status-help-and-snapshot-names.e2e.spec.ts` | Snapshot seeding, connectivity, help navigation, native URL recording, snapshot-name rendering | I1, I11, S7 |
| `qase/sudo-prompt-and-engine-switch.e2e.spec.ts` | Socket identity, simulated sudo, plugin fixture, diagnostics, extension compatibility | I1, I2, S7 |

### [Gemini 3.1 Pro]

**Executive Summary**

This PR replaces manual QASE test cases with automated Playwright specs in the `qase/` directory. The automated tests effectively replicate the manual scenarios, correctly utilizing mocks and `test.fail()` to capture known bugs. However, there are a few issues to address: the tests assert that canceled deletions were respected without forcing a data refresh, making them susceptible to false positives, and a bare assertion uses a short default timeout after a potentially slow catalog fetch.

###### Critical Issues

None.

###### Important Issues

I1. **Useless assertion on canceled destructive action** — `qase/images-and-snapshots.e2e.spec.ts:149-151`

```typescript
    await bulkDelete('Cancel');
    for (const name of images) {
      await expect(imageRow(name)).toBeVisible();
    }
```

The test asserts that the image rows are still visible immediately after cancelling a bulk delete. This proves little. The rows are on screen at that instant whether or not the cancel was honored, because the container engine round trip and the store refresh that would remove them have not run yet. A false positive test would pass even if the images were actually being deleted.

Fix: Force a fresh read from the engine before asserting the row is still there. For example, use the CLI (`tool('docker', 'images', ...)`) to assert the images still exist, or force a reload by navigating away and back.

I2. **Useless assertion on canceled destructive action** — `qase/reset-and-snapshot-dialogs.e2e.spec.ts:178-179`

```typescript
    await closeDialog(dialog, 'Cancel');
    await expect(snapshotCard('Seeded')).toBeVisible();
```

The test asserts that the snapshot card is visible immediately after cancelling the deletion. Similar to I1, this proves little because if the cancel wasn't honored and the deletion proceeded, it would take some time for the backend round trip and the UI store refresh to remove the snapshot. The assertion would pass regardless.

Fix: Force a fresh read from the backend before asserting the row is still there. Query the snapshots via the CLI (`rdctl snapshot list`) or force a refresh by navigating away and back.

I3. **Bare assertion using default timeout after a slow step** — `qase/sudo-prompt-and-engine-switch.e2e.spec.ts:164`

```typescript
    // Newman works with containerd, so its card shows that the catalog has loaded.
    await navPage.navigateTo('Extensions');
    await expect(card('newman')).toBeVisible();
```

A bare `expect(locator).toBeVisible()` runs with Playwright's 5s default timeout. `navPage.navigateTo('Extensions')` waits for the page to render but does not wait for the catalog to finish fetching from the network. If fetching the catalog takes longer than 5 seconds, this assertion will time out on CI, causing a flake. 

Fix: Provide a longer explicit timeout for the assertion:
```typescript
    await expect(card('newman')).toBeVisible({ timeout: 60_000 });
```

I4. **False comment about state storage** — `qase/diagnostics.e2e.spec.ts:109-110`

```typescript
    // depending on the "Show Muted" checkbox, which the component remembers in
    // a cookie.
```

The comment claims the component remembers the "Show Muted" state in a cookie. However, Chromium stores no cookies for the `app://` scheme. Rancher Desktop stores this value in `settings.json` under `diagnostics.showMuted` (via the `preferences` Vuex store), not in a cookie.

Fix: Update the comment to correctly identify the storage mechanism:
```typescript
    // depending on the "Show Muted" checkbox, which the component remembers in
    // the application settings.
```

###### Suggestions

None.

###### Design Observations

**Strengths**
- `qase/status-help-and-snapshot-names.e2e.spec.ts` intercepts all native dialogs and alerts and explicitly fails the test in the `afterEach` hook if an alert was triggered. This guarantees no HTML injection successfully executed `onerror=alert(0)`.
- The tests make excellent use of `test.fail()` with descriptive comments for known bugs. This ensures that when the bugs are eventually fixed, the tests will fail (as the `fail` expectation is violated), prompting developers to update the tests.
- `qase/preferences.e2e.spec.ts` cleverly tests tray interaction by attempting to spawn a second Rancher Desktop instance and capturing its exit code `201` as it hands control to the primary instance.

###### Testing Assessment

Reviewed all tests. The gaps found are covered in the Important Issues section.

###### Documentation Assessment

N/A

###### Coverage Summary

- `.github/workflows/bats.yaml`: Reviewed, no issues
- `.github/workflows/qase-e2e.yaml`: Reviewed, no issues
- `bats/tests/helpers/load.bash`: Reviewed, no issues
- `jest.config.js`: Reviewed, no issues
- `package.json`: Reviewed, no issues
- `qase/diagnostics.e2e.spec.ts`: I4
- `qase/image-scan-and-extensions.e2e.spec.ts`: Reviewed, no issues
- `qase/images-and-snapshots.e2e.spec.ts`: I1
- `qase/kubernetes-version-and-image-pull.e2e.spec.ts`: Reviewed, no issues
- `qase/playwright-config.ts`: Reviewed, no issues
- `qase/port-forwarding-and-containers.e2e.spec.ts`: Reviewed, no issues
- `qase/preferences.e2e.spec.ts`: Reviewed, no issues
- `qase/reset-and-snapshot-dialogs.e2e.spec.ts`: I2
- `qase/status-help-and-snapshot-names.e2e.spec.ts`: Reviewed, no issues
- `qase/sudo-prompt-and-engine-switch.e2e.spec.ts`: I3

### [Gemini 3.5 Flash]

###### Executive Summary

This branch introduces an automated Playwright test suite in `qase/` replacing manual QASE test cases across diagnostics, extensions, container management, preferences, and snapshots. While the tests thoroughly exercise the UI against both mock and real backends, several tests rely on state left behind by preceding tests without independent setup. This breaks Playwright's automatic retry mechanism (`retries: 2` on CI) and allows tests marked `test.fail` to falsely pass on unhandled exceptions.

###### Findings

###### Critical Issues

None.

###### Important Issues

I1. **Chained test state in Allowed Images tests breaks isolation and retry** — `qase/preferences.e2e.spec.ts:275-285` (important, new-feature)

```ts
    // Known bug: every change of the text enables Apply.  The tab disables it only
    // when the error appears, not when one duplicate replaces another.
    test.fail('Apply stays disabled when one duplicate replaces another', async() => {
      await expect(applyButton()).toBeDisabled();
    });

    // https://app.qase.io/case/RD-67
    test('a new pattern can replace the duplicate', async() => {
      await addPattern('nginx');
      await expect(duplicateError()).toBeHidden();
      await applyAndExpectPatterns(true, ['busybox', 'rancher/[^/]+', 'nginx']);
    });
```

Neither `test.fail` (line 275) nor the subsequent test (line 281) calls `openTab()`. Both depend on `test('duplicate patterns are rejected')` (line 259) leaving the Preferences window open with `'busybox'` in the input. On retry or isolated execution, `preferences` is undefined, causing `applyButton()` to throw a `TypeError`. Because `test.fail` accepts any rejection, it marks the crash as an expected pass without testing the UI bug. Similarly, line 281 immediately fails on retry because Preferences is closed.

Unproven: Triggering this failure requires running Playwright with `--grep "Apply stays disabled"` or triggering a test retry under CI's `retries: 2`.

Fix: Make each test independently open the tab, apply inputs, and close Preferences:

```diff
-    test.fail('Apply stays disabled when one duplicate replaces another', async() => {
-      await expect(applyButton()).toBeDisabled();
-    });
+    test.fail('Apply stays disabled when one duplicate replaces another', async() => {
+      await openTab();
+      await addButton().click();
+      await newPattern().fill('busybox');
+      await newPattern().press('Enter');
+      await newPattern().fill('BusyBox');
+      await expect(applyButton()).toBeDisabled();
+      await closePreferences(preferences, 'Cancel');
+    });
```

I2. **Bulk delete skips selecting images, failing on retry** — `qase/images-and-snapshots.e2e.spec.ts:192-194` (important, new-feature)

```ts
  // https://app.qase.io/case/RD-38
  // https://app.qase.io/case/RD-40
  test('a bulk Delete skips the protected images', async() => {
    await bulkDelete('Delete');
```

`test('a bulk Delete skips the protected images')` (line 192) calls `await bulkDelete('Delete')` without navigating to the Images page or selecting rows. It relies on the preceding test (`selecting all images shows how many can be deleted`, line 182) having selected all images via `sortable-table_check_select_all`. When `retries: 2` retries line 192 in isolation, no rows are selected, `bulkDeleteButton()` opens no dialog, and the test fails.

Unproven: Triggering this failure requires running the test with `--grep "bulk Delete skips"` or retrying after a failure.

Fix: Ensure the page is loaded and rows are selected within the test:

```diff
   // https://app.qase.io/case/RD-38
   // https://app.qase.io/case/RD-40
   test('a bulk Delete skips the protected images', async() => {
+    await navPage.navigateTo('Images');
+    await page.getByTestId('sortable-table_check_select_all').click();
     await bulkDelete('Delete');
```

I3. **Search state filter test lacks input setup and fails unexpectedly on retry** — `qase/port-forwarding-and-containers.e2e.spec.ts:288-295` (important, new-feature)

```ts
      // The next test checks the result, because that check is expected to fail.
      await searchInput().fill('running');
      await expect(searchInput()).toHaveValue('running');
    });

    // https://app.qase.io/case/RD-184
    // https://app.qase.io/case/RD-185
    // Known bug: https://github.com/rancher-sandbox/rancher-desktop/issues/9518
    test.fail('the filter finds containers by state', async() => {
      await expect(podNginxRows()).toBeVisible({ timeout: 10_000 });
    });
```

`test.fail('the filter finds containers by state')` (line 294) contains only an assertion and performs no setup. It assumes line 288 in the previous test left `'running'` in `searchInput()`. When retried or run in isolation, `searchInput()` is empty, all rows are visible, and `expect(podNginxRows()).toBeVisible()` passes. Because it is marked `test.fail`, Playwright rejects the unexpected pass with a test failure.

Unproven: Triggering this failure requires running Playwright targeting only line 294 or retrying after a failure.

Fix: Populate the search filter inside the test:

```diff
     // Known bug: https://github.com/rancher-sandbox/rancher-desktop/issues/9518
     test.fail('the filter finds containers by state', async() => {
+      await openContainers(podNamespace);
+      await searchInput().fill('running');
       await expect(podNginxRows()).toBeVisible({ timeout: 10_000 });
     });
```

I4. **Temporary directory and docker-buildx plugin symlink leak after test execution** — `qase/sudo-prompt-and-engine-switch.e2e.spec.ts:70-76,96` (important, new-feature)

```ts
    tempDir = fs.mkdtempSync(path.join(os.tmpdir(), 'rd-qase-'));
    foreignFile = path.join(tempDir, 'foreign-file');
    fs.writeFileSync(foreignFile, '');
    fs.mkdirSync(pluginDir, { recursive: true });
    // Rancher Desktop replaces a link to a missing file, but leaves a link to
    // an unrelated existing file alone.
    replacePluginLink('docker-buildx', foreignFile);
    replacePluginLink('docker-compose', path.join(tempDir, 'missing-file'));
    originalSocket = getSocketState();
...
  test.afterAll(({ colorScheme }, testInfo) => teardown(electronApp, testInfo));
```

`beforeAll` creates `tempDir` via `fs.mkdtempSync` (line 70) and symlinks `~/.docker/cli-plugins/docker-buildx` to `foreignFile` (line 75). In `afterAll` (line 96), `tempDir` is never removed, and the `docker-buildx` symlink remains pointing to the foreign path. This violates QASE RD-51 step 10 ("Remove the incorrect `~/.docker/cli-plugins/docker-buildx` ... symlinks") and leaves orphaned temp directories and broken CLI plugin links across runs.

Unproven: Inspection shows `afterAll` calls only `teardown()` with no filesystem cleanup.

Fix: Clean up `tempDir` and the plugin symlinks in `afterAll`:

```diff
-  test.afterAll(({ colorScheme }, testInfo) => teardown(electronApp, testInfo));
+  test.afterAll(async({ colorScheme }, testInfo) => {
+    try {
+      await teardown(electronApp, testInfo);
+    } finally {
+      fs.rmSync(tempDir, { recursive: true, force: true });
+      fs.rmSync(path.join(pluginDir, 'docker-buildx'), { force: true });
+      fs.rmSync(path.join(pluginDir, 'docker-compose'), { force: true });
+    }
+  });
```

I5. **Cancelled bulk image delete assertion does not verify engine state** — `qase/images-and-snapshots.e2e.spec.ts:151-158` (important, new-feature)

```ts
  // https://app.qase.io/case/RD-39
  test('cancelling a bulk delete keeps the images', async() => {
    await navPage.navigateTo('Images');
    for (const name of images) {
      await imageRow(name).locator('.selection-checkbox').click();
    }
    await bulkDelete('Cancel');
    for (const name of images) {
      await expect(imageRow(name)).toBeVisible();
    }
  });
```

`test('cancelling a bulk delete keeps the images')` asserts `imageRow(name).toBeVisible()` (line 157) immediately after clicking Cancel in the dialog. Because table rows remain in the DOM until the background engine round-trip and Vuex store refresh run, asserting row visibility at that instant passes even if the cancellation were ignored and deletion occurred in the background. The test must query the engine to verify the images were preserved.

Unproven: UI updates are driven asynchronously by `fetchImages`; immediate DOM checks pass before engine side effects surface.

Fix: Verify that `tool('docker', 'images')` still lists the images after cancelling:

```diff
     await bulkDelete('Cancel');
+    const remaining = (await tool('docker', 'images', '--format', '{{.Repository}}')).split('\n');
     for (const name of images) {
       await expect(imageRow(name)).toBeVisible();
+      expect(remaining).toContain(name);
     }
```

###### Suggestions

S1. **Unpolled settings assertions race asynchronous preference commits** — `qase/diagnostics.e2e.spec.ts:100,105` (suggestion, enhancement)

```ts
    await muteToggle.locator('.switch').click();
    await expect(warningRow()).toHaveCount(0);
    expect((await getDiagnosticsSettings()).mutedChecks).toMatchObject({ [checkId]: true });

    await setToggle(showMutedToggle, true);
    await expect(warningRow()).toBeVisible();
    await expect(muteToggle.locator('input')).toBeChecked();
    expect((await getDiagnosticsSettings()).showMuted).toBe(true);
```

Lines 100 and 105 assert immediately on `getDiagnosticsSettings()`, whereas line 108 polls with `expect.poll` because "The toggles move before the settings change, so wait for the settings." As `commitPreferences` writes settings asynchronously over IPC, calling `rdctl list-settings` without polling can read stale data under load.

Fix: Wrap both checks in `expect.poll()` matching lines 108 and 110.

S2. **Extract duplicated test utilities across QASE specs** — `qase/images-and-snapshots.e2e.spec.ts:37`, `qase/reset-and-snapshot-dialogs.e2e.spec.ts:49`, `qase/preferences.e2e.spec.ts:51`, `qase/status-help-and-snapshot-names.e2e.spec.ts:68`, `qase/kubernetes-version-and-image-pull.e2e.spec.ts:35` (suggestion, enhancement)

```ts
async function clickAndWait<T>(button: Locator, event: Promise<T>): Promise<T> {
  const [result] = await Promise.all([event, button.click().catch(() => event)]);

  return result;
}
```

`clickAndWait` is duplicated verbatim across 5 spec files. Similarly, `seedSnapshot` and `snapshotCard` appear in 3 files, and `answerMessageBox` / `getMessageBox` is copied across 3 files.

Fix: Move `clickAndWait` and `answerMessageBox` to `e2e/utils/TestUtils.ts`, and add `snapshotCard` as a method on `SnapshotsPage` in `e2e/pages/snapshots-page.ts`.

S3. **Avoid GitHub Actions expression interpolation inside shell run script** — `.github/workflows/qase-e2e.yaml:48` (suggestion, enhancement)

```yaml
    - name: Run the tests
      shell: bash
      # TESTS is unquoted to pass each file as its own argument.
      run: ${{ env.EXEC_COMMAND }} yarn test:e2e:qase ${TESTS}
```

`${{ env.EXEC_COMMAND }}` interpolates the variable before the shell parses the script. Since `EXEC_COMMAND` is exported to `$GITHUB_ENV` on Linux and unset on other OSes, standard bash parameter expansion `${EXEC_COMMAND}` is cleaner and avoids template expansion within `run:`.

Fix: Change `${{ env.EXEC_COMMAND }}` to `${EXEC_COMMAND}`.

###### Design Observations

###### Concerns

1. **Modal window lifecycle management across test boundaries** `(in-scope)`: In `qase/preferences.e2e.spec.ts`, multiple `test` cases leave modal windows (Preferences dialog) open between tests rather than closing them in `beforeEach`/`afterEach`. When a failure occurs, the unclosed window causes subsequent tests to fail or pass unexpectedly. Gating setup and teardown of modal windows per test ensures consistent state.

###### Strengths

1. **High fidelity native dialog and notification mocking**: `qase/image-scan-and-extensions.e2e.spec.ts` (`recordNativeCalls`) and `qase/status-help-and-snapshot-names.e2e.spec.ts` cleanly stub Electron's `dialog.showOpenDialog`, `Notification.prototype.show`, and `shell.openExternal` via `electronApp.evaluate` without disrupting the main process lifecycle.

###### Testing Assessment

All missing and flaky test assertions identified during review are listed below by finding ID:

- **I1** (required, check 1 — inter-test dependency prevents retry verification on CI).
- **I2** (required, check 1 — unselected rows on test retry cause failure).
- **I3** (required, check 1 — missing search filter setup causes unexpected pass on retry).
- **I4** (required, check 1 — uncleaned temp files and plugin links contaminate environment).
- **I5** (required, check 3 — cancelled deletion needs engine state verification).

###### Documentation Assessment

None.

###### Commit Structure

The 9 feature commits cleanly group the test cases by logical subsystem. However, setup commits `dbd8b46df` and `9b01ff467` introduce the QASE workflow and BATS qase loader ahead of the specs; as noted in the review prompt, these belong to a separate BATS review and should be maintained alongside their respective pipelines.

###### Acknowledged Limitations

1. **Snapshots page route params dropped** (`qase/images-and-snapshots.e2e.spec.ts:178,284`):
   - Code comment: `// Known bug: the page never shows this message. The create page passes it in route params, but vue-router drops params that are not in the route's path.`
   - Impact: Correctly marked with `test.fail`.
2. **Backend remains stopped after cancelled snapshot create** (`qase/images-and-snapshots.e2e.spec.ts:290`):
   - Code comment: `// Known bug: https://github.com/rancher-sandbox/rancher-desktop/issues/7950`
   - Impact: Correctly marked with `test.fail`.
3. **Containers page filter ignores state column** (`qase/port-forwarding-and-containers.e2e.spec.ts:293`):
   - Code comment: `// Known bug: https://github.com/rancher-sandbox/rancher-desktop/issues/9518`
   - Impact: Correctly marked with `test.fail`, subject to finding I3.
4. **Stopping and deleting pod container fails in containerd** (`qase/port-forwarding-and-containers.e2e.spec.ts:318,333`):
   - Code comment: `// Known bug: https://github.com/rancher-sandbox/rancher-desktop/issues/7952`
   - Impact: Correctly marked with `test.fail`.
5. **Allowed Images Apply enabled on duplicate text change** (`qase/preferences.e2e.spec.ts:273`):
   - Code comment: `// Known bug: every change of the text enables Apply. The tab disables it only when the error appears, not when one duplicate replaces another.`
   - Impact: Correctly marked with `test.fail`, subject to finding I1.

###### Coverage Summary

| File | Status |
|---|---|
| `.github/workflows/bats.yaml` | Reviewed, no issues |
| `.github/workflows/qase-e2e.yaml` | **S3** |
| `bats/tests/helpers/load.bash` | Reviewed, no issues |
| `jest.config.js` | Reviewed, no issues |
| `package.json` | Reviewed, no issues |
| `qase/diagnostics.e2e.spec.ts` | **S1** |
| `qase/image-scan-and-extensions.e2e.spec.ts` | Reviewed, no issues |
| `qase/images-and-snapshots.e2e.spec.ts` | **I2, I5, S2** |
| `qase/kubernetes-version-and-image-pull.e2e.spec.ts` | **S2** |
| `qase/playwright-config.ts` | Reviewed, no issues |
| `qase/port-forwarding-and-containers.e2e.spec.ts` | **I3** |
| `qase/preferences.e2e.spec.ts` | **I1, S2** |
| `qase/reset-and-snapshot-dialogs.e2e.spec.ts` | **S2** |
| `qase/status-help-and-snapshot-names.e2e.spec.ts` | **S2** |
| `qase/sudo-prompt-and-engine-switch.e2e.spec.ts` | **I4** |

## Resolution

| | |
|---|---|
| **Addressed** | 2026-12-26 |
| **Commit** | `109eb6595` BATS: Let a run from a checkout use the tests in bats/qase, and the branches on top of it |

| # | Finding | Action | Reason |
|---|---------|--------|--------|
| 1 | Important #1: The images spec fails when it runs after the extension spec | Fixed |  |
| 2 | Important #2: The scan test passes when the page never gets the result | Fixed |  |
| 3 | Important #3: No test clicks a published port, although RD-184 and RD-185 do | Fixed |  |
| 4 | Important #4: Tests named "blocks the app" pass when the dialog doesn't block it | Fixed |  |
| 5 | Important #5: The snapshot named `""` is never created through the UI | Fixed |  |
| 6 | Important #6: The Preferences header claims RD-65, but no test pulls an image with containerd | Fixed |  |
| 7 | Suggestion #1: Three expected failures also accept other failures | Fixed |  |
| 8 | Suggestion #2: Checks after Cancel run before the app could have acted | Fixed |  |
| 9 | Suggestion #3: A missing digest with moby skips the test | Fixed |  |
| 10 | Suggestion #4: Swapped Behavior checkboxes go unnoticed | Fixed |  |
| 11 | Suggestion #5: Error dialogs between extensions are recorded but not checked | Fixed |  |
| 12 | Suggestion #6: No test clicks "Show logs" | Fixed |  |
| 13 | Suggestion #7: The PATH test needs an existing `.bashrc` | Fixed |  |
| 14 | Suggestion #8: On Windows, the cache checks can't pass (latent) | Skipped | Fix it with the Windows work from 2026-12-28, when a run can confirm it; tracked in pending-work |
| 15 | Suggestion #9: The docker CLI plugin links stay behind | Fixed |  |
| 16 | Suggestion #10: `CI=false` runs the destructive tests | Fixed |  |
| 17 | Suggestion #11: Several helpers are copied between the specs | Fixed |  |
| 18 | Suggestion #12: For the BATS review: both workflow examples match no test | Fixed |  |
| 19 | Design Concern #1: Each spec decides on its own how to start | Fixed |  |
| 20 | Design Concern #2: Nothing maps the steps of a case to its tests | Fixed |  |
| 21 | Testing Gap #1: Containerd pulls from the Images page | Test written |  |
| 22 | Testing Gap #2: A successful snapshot named `""` | Skipped | The mock backend can't create a snapshot; the decision list names the step as untested |
| 23 | Testing Gap #3: The "Show logs" link | Test written |  |
| 24 | Documentation Gap #1: Three headers claim more than they test, and two workflow examples need a real file name | Documentation updated |  |
| 25 | Commit Structure #1: Two commit messages need the omissions named there | Fixed |  |
