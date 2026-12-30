import { BrowserWindow } from 'electron';

import { windowMapping, restoreWindow } from '.';

import { Steve } from '@pkg/backend/steve';
import { onLocaleChange, t } from '@pkg/main/i18n';
import { isBroken } from '@pkg/utils/broken';
import Logging from '@pkg/utils/logging';

const console = Logging.dashboard;

const getDashboardWindow = () => ('dashboard' in windowMapping) ? BrowserWindow.fromId(windowMapping['dashboard']) : null;

/** Change the dashboard's requests to Steve, if a break for the dashboard is on. */
function breakRequests({ webRequest }: Electron.Session, port: number) {
  if (!['dashboard-pods-missing', 'dashboard-services-missing', 'dashboard-delete-ignored'].some(isBroken)) {
    return;
  }
  webRequest.onBeforeRequest({ urls: [`http://127.0.0.1:${ port }/*`] }, ({ method, url }, callback) => {
    const redirectURL = new URL(url);
    const list = /\/v1\/(pods|services)$/.exec(redirectURL.pathname)?.[1];

    if (method === 'GET' && list && isBroken(`dashboard-${ list }-missing`)) {
      // List only the resources in this namespace.
      redirectURL.pathname = `/v1/${ list }/kube-system`;
    } else if (method === 'DELETE' && !redirectURL.searchParams.has('dryRun') && isBroken('dashboard-delete-ignored')) {
      // Kubernetes reports success, but doesn't delete anything.
      redirectURL.searchParams.set('dryRun', 'All');
    } else {
      callback({});

      return;
    }
    console.log(`Broken on purpose: ${ method } ${ url } becomes ${ redirectURL }`);
    callback({ redirectURL: redirectURL.toString() });
  });
}

export function openDashboard() {
  let window = getDashboardWindow();

  if (restoreWindow(window)) {
    return window;
  }

  const { port } = Steve.getInstance();

  if (!port) {
    return;
  }

  window = new BrowserWindow({
    title:  t('dashboard.windowTitle'),
    width:  800,
    height: 600,
    show:   false,
  });

  breakRequests(window.webContents.session, port);
  window.loadURL(`http://127.0.0.1:${ port }/c/local/explorer`);

  windowMapping['dashboard'] = window.id;

  const offLocaleChange = onLocaleChange(() => {
    window?.setTitle(t('dashboard.windowTitle'));
  });

  window.on('closed', offLocaleChange);

  window.once('ready-to-show', () => {
    window?.show();
  });
}

export function closeDashboard() {
  getDashboardWindow()?.close();
}
