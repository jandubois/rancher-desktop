# How each test was made to fail

A test proves something only if it fails when its feature is broken. So we broke the features on purpose or found
them broken by a bug, and this page lists 231 failures, with what was broken and the runs that show it. A test has more
than one row when we made it fail more than once. The words after its name then say what the row is about.

- 206 failures happened because of a switch on this branch. The environment variable `RD_BREAK` has the names of the
  features to break, and `isBroken()` in `pkg/rancher-desktop/utils/broken.ts` and `broken.Is()` in the Go code read it.
  Without the variable, the app works normally.
- 9 failures happened with an MSI that was broken on purpose. An installer can't read the variable, so the package
  workflow has the inputs `broken-msi` and `broken-shortcuts`, which apply `broken-msi.patch` and `broken-shortcuts.patch` from `build/wix`.
- 16 failures happened because of a bug in Rancher Desktop, so they didn't need a switch.

"Not proved" lists the checks in a test that the run doesn't show failing. A test stops at its first failed check, so
the checks after it need a break of their own.

## Repeat a run

The Playwright tests build the app themselves. The BATS tests need a package of this branch first:

```console
gh workflow run package.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f sign=false
```

Put the ID of that run in place of `PACKAGE_RUN` in the commands below. For `windows-install`, build two more
packages, one with `-f broken-msi=true` and one with `-f broken-shortcuts=true`. Put their IDs in place of
`BROKEN_MSI_RUN` and `BROKEN_SHORTCUTS_RUN`. To see a test pass, leave out the colon and the
names after it, or use the normal package for `windows-install`. That test runs once with `windows-location=system` and once with `user`.

A break can also make later tests in the same file fail, so look only at the tests listed for it.

## bats/qase/engine-switch.bats

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| install extensions | The settings do not list the installed extensions. | `extension-not-in-settings` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502382) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545489) | rdctl extension ls |
| log in to a registry with docker | Passwords are stored unencrypted. | `insecure-cred-helper` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502382) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545489) | the login itself |
| nerdctl uses the credentials from the docker login | nerdctl does not find the login of a registry with a port. | `registry-port-dropped` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502323) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545489) |  |
| the extension list is in alphabetical order | rdctl lists the extensions in random order. | `extension-list-unsorted` | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661169928) | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661169918) |  |
| the switch uninstalls only the extensions that need moby | One of two extensions that need moby stays installed. | `only-first-moby-extension-uninstalled` | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661169928) | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661169918) | the reinstallation of the extension that works with both engines |

```console
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/engine-switch:extension-not-in-settings,insecure-cred-helper
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/engine-switch:keep-moby-extension,registry-port-dropped
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/engine-switch:extension-list-unsorted,only-first-moby-extension-uninstalled
```

## bats/qase/kubernetes-restart.bats

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| the k3s images are downloaded as a .tar.zst archive | Rancher Desktop downloads the uncompressed archive. | `uncompressed-download` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611912) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465911) |  |
| deploy an app with a volume and a NodePort service | Volumes are never created, so the app does not start. | `no-volume-provisioner` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611912) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465911) | creating the service |
| the NodePort serves data from the volume | The port of the service is closed on the host. | `nodeport-not-forwarded` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611961) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465911) | that the data comes from the volume |
| the shutdown returns the space of the deleted file to the host | The shutdown doesn't trim the VM's disk. | `shutdown-trim` | [52686823691](https://github.com/jandubois/rancher-desktop/actions/runs/52686823691/job/163054069536) | [52686819914](https://github.com/jandubois/rancher-desktop/actions/runs/52686819914/job/163053937245) |  |
| the uncompressed archive is loaded into the VM without another download | Every start downloads k3s again. | `cache-not-reused` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611961) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465911) |  |
| an empty current context becomes rancher-desktop | The empty context stays in the kubeconfig. | `empty-context-kept` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611961) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465911) |  |
| the NodePort still serves the data after the restart | Every restart deletes the cluster and its volumes. | `restart-resets-cluster` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611942) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465911) | losing only the data while the app survives |
| the uncompressed archive is loaded into the VM without another download: images | The images in an uncompressed archive are not loaded. | `uncompressed-archive-not-loaded` | [52914798651](https://github.com/jandubois/rancher-desktop/actions/runs/52914798651/job/163820694635) | [52914795462](https://github.com/jandubois/rancher-desktop/actions/runs/52914795462/job/163820709307) |  |
| turning Kubernetes off stops its workloads | Kubernetes keeps running after it was turned off. | `disabled-kubernetes-keeps-running` | [52911142638](https://github.com/jandubois/rancher-desktop/actions/runs/52911142638/job/163808738793) | [52914795462](https://github.com/jandubois/rancher-desktop/actions/runs/52914795462/job/163820709307) | that the service no longer answers |
| turning Kubernetes on again brings back the workloads | The cluster is empty after Kubernetes was turned off and on. | `disabled-kubernetes-loses-cluster` | [52911142638](https://github.com/jandubois/rancher-desktop/actions/runs/52911142638/job/163808738750) | [52914795462](https://github.com/jandubois/rancher-desktop/actions/runs/52914795462/job/163820709307) |  |

```console
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=containerd -f package-id=PACKAGE_RUN -f tests=../qase/kubernetes-restart:uncompressed-download,no-volume-provisioner
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=containerd -f package-id=PACKAGE_RUN -f tests=../qase/kubernetes-restart:nodeport-not-forwarded,cache-not-reused,empty-context-kept
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/kubernetes-restart:shutdown-trim
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=containerd -f package-id=PACKAGE_RUN -f tests=../qase/kubernetes-restart:restart-resets-cluster
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=containerd -f package-id=PACKAGE_RUN -f tests=../qase/kubernetes-restart:uncompressed-archive-not-loaded
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=containerd -f package-id=PACKAGE_RUN -f tests=../qase/kubernetes-restart:disabled-kubernetes-keeps-running
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=containerd -f package-id=PACKAGE_RUN -f tests=../qase/kubernetes-restart:uncompressed-archive-not-loaded,disabled-kubernetes-loses-cluster
```

## bats/qase/macos-vm.bats

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| create a snapshot of the QEMU setup | Snapshots cannot be created, because rdctl looks for the disk under its old name. | `snapshot-uses-old-disk-name` | [52819640121](https://github.com/jandubois/rancher-desktop/actions/runs/52819640121/job/163536491349) | [52819640121](https://github.com/jandubois/rancher-desktop/actions/runs/52819640121/job/163501995564) | what the snapshot contains, which the restore test checks |
| the Traefik load balancer uses the vznat address | Traefik gets an address that the host cannot reach. | `vznat-not-used` | [52819640121](https://github.com/jandubois/rancher-desktop/actions/runs/52819640121/job/163536491349) | [52819640121](https://github.com/jandubois/rancher-desktop/actions/runs/52819640121/job/163501995564) | rdctl info and the address of the node |
| the VM mounts the home directory with virtiofs | The VM mounts the home directory with sshfs, although the setting is virtiofs. | `mount-type-ignored` | [52819640121](https://github.com/jandubois/rancher-desktop/actions/runs/52819640121/job/163536491349) | [52819640121](https://github.com/jandubois/rancher-desktop/actions/runs/52819640121/job/163501995564) |  |
| a container reads and writes host files | Containers cannot write to the host files. | `temp-mounts-read-only` | [52819640121](https://github.com/jandubois/rancher-desktop/actions/runs/52819640121/job/163501995420) | [52819640121](https://github.com/jandubois/rancher-desktop/actions/runs/52819640121/job/163501995564) | reading |
| restoring the snapshot switches back to QEMU | The restored snapshot does not bring back its settings, so the VM keeps using VZ. | `restore-settings` | [52819640121](https://github.com/jandubois/rancher-desktop/actions/runs/52819640121/job/163501995420) | [52819640121](https://github.com/jandubois/rancher-desktop/actions/runs/52819640121/job/163501995564) | the data in the volume |

```console
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=mac -f engines=containerd -f package-id=PACKAGE_RUN -f tests=../qase/macos-vm:snapshot-uses-old-disk-name,vznat-not-used,mount-type-ignored
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=mac -f engines=containerd -f package-id=PACKAGE_RUN -f tests=../qase/macos-vm:temp-mounts-read-only,restore-settings
```

## bats/qase/offline.bats

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| both Kubernetes versions are cached | A downgrade deletes the newer version from the cache. | `downgrade-clears-cache` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502299) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545560) | the older version |
| run a container from a cached image | The published port of the container is closed on the host. | `published-port-not-forwarded` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502299) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545560) | the use of the cached image, which is up to docker |
| forward a port to a deployment that uses a cached image | The forwarded port closes every connection. | `port-forward-traffic` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502277) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545560) | that Kubernetes uses the cached image |
| upgrade to a cached Kubernetes version | The upgrade downloads k3s again, although it is cached. | `cache-not-reused` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502277) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545560) |  |
| the workloads run again after the upgrade | The upgrade deletes the workloads. | `restart-resets-cluster` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502344) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545560) | that the container restarts |
| the cached kubectl versions are enough while offline | Every start deletes the cached kubectl versions. | `kubectl-cache-cleared` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502344) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545560) | that kubectl is not downloaded while offline |
| Rancher Desktop has cached a kubectl that fits the server | Rancher Desktop doesn't cache kubectl. | `kubectl-cache-cleared` | [52911142746](https://github.com/jandubois/rancher-desktop/actions/runs/52911142746/job/163808716445) | [52911142706](https://github.com/jandubois/rancher-desktop/actions/runs/52911142706/job/163808708809) |  |
| start Rancher Desktop while offline | Without a network, Rancher Desktop doesn't find a Kubernetes version, so it turns Kubernetes off. | `version-list-lost-offline` | [52911142746](https://github.com/jandubois/rancher-desktop/actions/runs/52911142746/job/163808716445) | [52911142706](https://github.com/jandubois/rancher-desktop/actions/runs/52911142706/job/163808708809) | the network status after this start |

```console
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/offline:downgrade-clears-cache,published-port-not-forwarded
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/offline:cache-not-reused,port-forward-traffic
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/offline:restart-resets-cluster,kubectl-cache-cleared
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/offline:kubectl-cache-cleared,version-list-lost-offline
```

## bats/qase/reset-and-snapshots.bats

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| creating a second snapshot is refused while one is being created | The second operation waits for the first one, instead of being refused. | `snapshot-waits-for-lock` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093612026) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465974) | that there is only one snapshot afterwards |
| resetting Kubernetes keeps images and containers | The Kubernetes reset deletes the images and containers too. | `k8s-reset-wipes-vm` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611868) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465974) | the containers and their data |
| resetting the VM deletes images and containers | The reset keeps images and containers. | `vm-reset-keeps-data` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093612026) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465974) | the containers and the k8s.io images |
| other snapshot operations are refused during a restore | The second operation waits for the first one, instead of being refused. | `snapshot-waits-for-lock` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093612026) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465974) | the refused second restore |
| the VM restarts with the restored containers and their data | The restore does not bring back the disk of the VM. | `restore-skips-disk` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611868) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465974) | their data |
| the backend does not start while it is locked | The VM starts although the backend is locked. | `backend-lock-ignored` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611956) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465974) |  |
| the backend starts once it is unlocked | The VM does not start after the unlock. | `unlock-not-noticed` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093612026) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465974) |  |
| only the locked profile overrides the restored settings | A restore ignores the locked profile. | `restore-ignores-locked-profile` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611956) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465974) | that the defaults profile does not apply |
| failing to create a snapshot deletes the partial snapshot | The partial snapshot stays on the disk. | `partial-snapshot-kept` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611956) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465974) | that the lock is gone |
| the VM restarts with its containers after the failed create | The VM does not start again. | `vm-stopped-after-failed-create` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611956) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465974) | the containers and their data |
| the defaults profile applies without a settings file | Rancher Desktop ignores the settings in the user's defaults profile. | `user-profile-ignored` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611956) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465974) |  |
| failing to create a snapshot does not start the app | The failed command starts Rancher Desktop. | `snapshot-starts-app` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611868) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465974) |  |
| failing to restore a snapshot deletes the settings and the VM | A failed restore keeps the old VM. | `failed-restore-keeps-data` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093612026) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465974) | deleting the settings |
| Rancher Desktop starts with an empty VM after the failed restore | A failed restore keeps the old VM. | `failed-restore-keeps-data` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093612026) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093465974) | that new containers run |
| only the locked profile overrides the restored settings: allowed images | The allowed images from the defaults profile replace the restored setting. | `allow-list-in-defaults-over-settings` | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661170001) | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661170022) | the patterns |
| the defaults profile applies without a settings file: allowed images | The allowed images in the defaults profile have no effect. | `allow-list-in-defaults-ignored` | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661170001) | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661170022) | the patterns |
| settings and Kubernetes work after the failed create | rdctl reports a changed setting, but the setting keeps its old value. | `changes-lost-after-failed-create` | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661170001) | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661170022) | the deployment |
| settings and Kubernetes work after the failed restore | Kubernetes runs, but new pods never start. | `pods-pending-after-failed-restore` | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661170001) | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661170022) | the changed setting |

```console
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=containerd -f package-id=PACKAGE_RUN -f tests=../qase/reset-and-snapshots:snapshot-waits-for-lock,vm-reset-keeps-data,unlock-not-noticed,failed-restore-keeps-data
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=containerd -f package-id=PACKAGE_RUN -f tests=../qase/reset-and-snapshots:k8s-reset-wipes-vm,restore-skips-disk,snapshot-starts-app
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=containerd -f package-id=PACKAGE_RUN -f tests=../qase/reset-and-snapshots:backend-lock-ignored,restore-ignores-locked-profile,partial-snapshot-kept,vm-stopped-after-failed-create,user-profile-ignored
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/reset-and-snapshots:allow-list-in-defaults-over-settings,allow-list-in-defaults-ignored,changes-lost-after-failed-create,pods-pending-after-failed-restore
```

## bats/qase/system-profiles-and-host-files.bats

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| settings from the system profiles win | Rancher Desktop ignores the settings in the system defaults profile. | `system-profile-ignored` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502297) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545429) | the locked fields |
| user profiles are ignored even for fields missing from the system profiles | The user profile fills in the missing fields. | `user-profile-merged` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502297) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545429) | the locked profile of the user |
| fields locked by the system profile cannot be changed | rdctl set changes a locked field. | `locked-fields-editable` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502297) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545429) | the same change through the API |
| privileged files are not created without administrative access | Rancher Desktop replaces /var/run/docker.sock anyway. | `admin-access-ignored` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502297) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545429) | the files on macOS |
| only the dangling docker CLI plugin link is repaired | The dangling link is not repaired. | `dangling-plugin-link-kept` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502297) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545429) | that the foreign link stays untouched |
| diagnostics report the foreign docker CLI plugin link | The diagnostics do not report the foreign link. | `foreign-plugin-link` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502297) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545429) | that the good link passes |
| factory reset keeps all the profiles | The factory reset deletes the user profiles. | `factory-reset-deletes-profiles` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502297) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545429) | the system profiles |
| privileged files are not created without administrative access: macOS run directory | Rancher Desktop creates a directory in /var/run with sudo. | `run-directory-without-admin-access` | [52876242442](https://github.com/jandubois/rancher-desktop/actions/runs/52876242442/job/163797696238) | [52876242442](https://github.com/jandubois/rancher-desktop/actions/runs/52876242442/job/163693739299) | the other files on macOS |
| turn on the automatic start | The setting is saved, but the app does not start at login. | `auto-start-not-configured` | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661170027) | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661170021) | what the autostart entry starts |
| factory reset turns off the automatic start | The app still starts at login after a factory reset. | `factory-reset-keeps-autostart` | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661170025) | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661170021) |  |
| Rancher Desktop starts with the profile from the settings | Rancher Desktop refuses a profile made from its own settings, and quits. | `default-locale-refused` | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661170025) | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661170021) |  |
| settings in the profile from the settings are locked | The profile sets the values, but does not lock them. | `locks-ignored-without-defaults` | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661170027) | [52866530160](https://github.com/jandubois/rancher-desktop/actions/runs/52866530160/job/163661170021) |  |
| unknown fields in a profile do not become settings | An unknown field in a profile ends up in the settings. | `unknown-profile-field-kept` | [52911142746](https://github.com/jandubois/rancher-desktop/actions/runs/52911142746/job/163808716418) | [52911142706](https://github.com/jandubois/rancher-desktop/actions/runs/52911142706/job/163808708870) | the same on Windows, where the profile is in the registry |

```console
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/system-profiles-and-host-files:system-profile-ignored,user-profile-merged,locked-fields-editable,admin-access-ignored,dangling-plugin-link-kept,foreign-plugin-link,factory-reset-deletes-profiles
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=mac -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/system-profiles-and-host-files:run-directory-without-admin-access
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/system-profiles-and-host-files:auto-start-not-configured,locks-ignored-without-defaults
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/system-profiles-and-host-files:factory-reset-keeps-autostart,default-locale-refused
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/system-profiles-and-host-files:unknown-profile-field-kept
```

## bats/qase/upgrade.bats

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| the new build starts with the settings from the release | The setting to start in the background is lost. | `background-start-forgotten` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611933) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093466013) | the engine, the Kubernetes version and the memory |
| the VM uses the image from the new build | The VM keeps the old image. | `old-vm-image-kept` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611933) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093466013) |  |
| the workloads are still running after the upgrade | The upgrade deletes the cluster. | `restart-resets-cluster` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611951) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093466013) | that the same containers are still there, and the registry container |
| a new container runs after the upgrade | Images cannot be pulled, because the proxy for them is not running. | `image-proxy-not-started` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611933) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093466013) | running the container |
| the login from the release still works | The saved login is not found. | `registry-port-dropped` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611951) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093466013) | the push |
| log out of the registry | The password is still stored after the logout. | `logout-keeps-login` | [52698941551](https://github.com/jandubois/rancher-desktop/actions/runs/52698941551/job/163093611951) | [52698935202](https://github.com/jandubois/rancher-desktop/actions/runs/52698935202/job/163093466013) |  |

```console
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=containerd -f package-id=PACKAGE_RUN -f tests=../qase/upgrade:background-start-forgotten,old-vm-image-kept,image-proxy-not-started
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=containerd -f package-id=PACKAGE_RUN -f tests=../qase/upgrade:restart-resets-cluster,registry-port-dropped,logout-keeps-login
```

## bats/qase/vpn.bats

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| the VM has the CA from the host's trust store | The VM does not get the CA certificates of the host. | `host-ca-not-copied` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502259) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545402) |  |
| the pull succeeds while the VPN is up | The VM does not get the CA certificates of the host. | `host-ca-not-copied` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502259) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545402) | DNS and the route |
| the VM reaches the server by address | The network of docker hides the network of the VPN. | `docker-subnet-overlaps-vpn` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502279) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545402) |  |
| the VM reaches the server by name | The VM uses a public DNS server instead of the one of the host. | `vm-public-dns` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502279) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545402) |  |
| a glibc container reaches the server by name | Containers use a public DNS server instead of the one of the host. | `container-public-dns` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502259) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545402) |  |
| a musl container reaches the server by name | Containers use a public DNS server instead of the one of the host. | `container-public-dns` | [52698944761](https://github.com/jandubois/rancher-desktop/actions/runs/52698944761/job/163093502259) | [52698938234](https://github.com/jandubois/rancher-desktop/actions/runs/52698938234/job/163093545402) | anything that only affects musl |

```console
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/vpn:host-ca-not-copied,container-public-dns
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/vpn:docker-subnet-overlaps-vpn,vm-public-dns
```

## bats/qase/windows-install.bats

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| the application is only in the directory for this kind of installation | The installer also creates the directory of the other kind of installation. | package with `broken-msi` | [52841930257](https://github.com/jandubois/rancher-desktop/actions/runs/52841930257/job/163577633781) | [52840181074](https://github.com/jandubois/rancher-desktop/actions/runs/52840181074/job/163571672464) | the application itself in the wrong place |
| the tools are only in the PATH for this kind of installation | The installer changes the PATH of the other kind of installation. | package with `broken-msi` | [52841930257](https://github.com/jandubois/rancher-desktop/actions/runs/52841930257/job/163577633781) | [52840181074](https://github.com/jandubois/rancher-desktop/actions/runs/52840181074/job/163571672464) | that the other PATH is checked too |
| a new process finds rdctl | The installer leaves out rdctl. | package with `broken-msi` | [52841930257](https://github.com/jandubois/rancher-desktop/actions/runs/52841930257/job/163577633781) | [52840181074](https://github.com/jandubois/rancher-desktop/actions/runs/52840181074/job/163571672464) |  |
| the shortcuts on the desktop and in the start menu point to the application | The installer does not create the desktop shortcut. | package with `broken-msi` | [52841930257](https://github.com/jandubois/rancher-desktop/actions/runs/52841930257/job/163577633781) | [52840181074](https://github.com/jandubois/rancher-desktop/actions/runs/52840181074/job/163571672464) |  |
| only an installation for all users sets AdminInstall in the registry | The installer sets AdminInstall for the wrong kind of installation. | package with `broken-msi` | [52841930257](https://github.com/jandubois/rancher-desktop/actions/runs/52841930257/job/163577633781) | [52840181074](https://github.com/jandubois/rancher-desktop/actions/runs/52840181074/job/163571672464) |  |
| only an installation for all users adds firewall rules | The installer adds the firewall rules for the wrong kind of installation. | package with `broken-msi` | [52841930257](https://github.com/jandubois/rancher-desktop/actions/runs/52841930257/job/163577633781) | [52840181074](https://github.com/jandubois/rancher-desktop/actions/runs/52840181074/job/163571672464) |  |
| the privileged service is not installed | The installer adds the privileged service. | package with `broken-msi` | [52841930257](https://github.com/jandubois/rancher-desktop/actions/runs/52841930257/job/163577633781) | [52840181074](https://github.com/jandubois/rancher-desktop/actions/runs/52840181074/job/163571672464) |  |
| the shortcuts on the desktop and in the start menu point to the application: all users | The shortcut in the start menu starts rdctl.exe. | package with `broken-shortcuts` | [52911937921](https://github.com/jandubois/rancher-desktop/actions/runs/52911937921/job/163811320576) | [52911142776](https://github.com/jandubois/rancher-desktop/actions/runs/52911142776/job/163808702982) | the program of the desktop shortcut, and the arguments |
| the shortcuts on the desktop and in the start menu point to the application: current user | The shortcut in the start menu starts rdctl.exe. | package with `broken-shortcuts` | [52911941507](https://github.com/jandubois/rancher-desktop/actions/runs/52911941507/job/163811319206) | [52911142738](https://github.com/jandubois/rancher-desktop/actions/runs/52911142738/job/163808710946) | the program of the desktop shortcut, and the arguments |

```console
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=win -f engines=containerd -f windows-location=system -f package-id=BROKEN_MSI_RUN -f tests=../qase/windows-install
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=win -f engines=containerd -f windows-location=system -f package-id=BROKEN_SHORTCUTS_RUN -f tests=../qase/windows-install
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=win -f engines=containerd -f windows-location=user -f package-id=BROKEN_SHORTCUTS_RUN -f tests=../qase/windows-install
```

## bats/qase/windows-network.bats

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| the VM gets the complete large DNS answer | Large DNS answers over UDP do not arrive in the VM. | `large-udp-dns-lost` | [52796706340](https://github.com/jandubois/rancher-desktop/actions/runs/52796706340/job/163423864627) | [52796690804](https://github.com/jandubois/rancher-desktop/actions/runs/52796690804/job/163423668062) | an incomplete answer |
| a musl container gets the complete large DNS answer | Containers cannot send DNS queries over TCP. | `container-tcp-dns-lost` | [52796706340](https://github.com/jandubois/rancher-desktop/actions/runs/52796706340/job/163423864627) | [52796690804](https://github.com/jandubois/rancher-desktop/actions/runs/52796690804/job/163423668062) | an incomplete answer |
| HTTP and HTTPS requests from the VM go through the proxy | HTTP requests from the VM bypass the proxy. | `http-not-proxied` | [52796706340](https://github.com/jandubois/rancher-desktop/actions/runs/52796706340/job/163423864627) | [52796690804](https://github.com/jandubois/rancher-desktop/actions/runs/52796690804/job/163423668062) | HTTPS |
| an image pull goes through the proxy | HTTPS requests from the VM bypass the proxy. | `https-not-proxied` | [52796706340](https://github.com/jandubois/rancher-desktop/actions/runs/52796706340/job/163423864627) | [52796690804](https://github.com/jandubois/rancher-desktop/actions/runs/52796690804/job/163423668062) | a bypass by the engine alone |
| requests to a noproxy address bypass the proxy | The proxy ignores single addresses in the noproxy list. | `noproxy-address-ignored` | [52796706340](https://github.com/jandubois/rancher-desktop/actions/runs/52796706340/job/163423864644) | [52796690804](https://github.com/jandubois/rancher-desktop/actions/runs/52796690804/job/163423668062) | address ranges and IPv6 |

```console
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=win -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/windows-network:large-udp-dns-lost,container-tcp-dns-lost,http-not-proxied,https-not-proxied
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=win -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/windows-network:noproxy-address-ignored
```

## bats/qase/windows-ports.bats

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| only an installation for the current user starts with localhostOnly | An installation for the current user starts without the localhostOnly setting. | `localhost-only-not-set` | [52803876665](https://github.com/jandubois/rancher-desktop/actions/runs/52803876665/job/163448220468) | [52796701657](https://github.com/jandubois/rancher-desktop/actions/runs/52796701657/job/163423876143) |  |
| NodePort services of an installation for all users answer on all addresses | NodePort services answer only on localhost. | `node-ports-only-on-localhost` | [52796710965](https://github.com/jandubois/rancher-desktop/actions/runs/52796710965/job/163423682711) | [52076256481](https://github.com/jandubois/rancher-desktop/actions/runs/52076256481/job/161022320314) |  |
| NodePort services of an installation for the current user answer only on localhost | NodePort services answer on all addresses. | `node-ports-on-all-addresses` | [52796715958](https://github.com/jandubois/rancher-desktop/actions/runs/52796715958/job/163423714139) | [52796701657](https://github.com/jandubois/rancher-desktop/actions/runs/52796701657/job/163423876143) |  |
| a port published in another containerd namespace answers until the container is deleted | The port stays open after the container is deleted. | `deleted-port-kept` | [52796710965](https://github.com/jandubois/rancher-desktop/actions/runs/52796710965/job/163423682711) | [52076256481](https://github.com/jandubois/rancher-desktop/actions/runs/52076256481/job/161022320314) | opening the port |
| container ports of an installation for the current user answer only on localhost | Published container ports answer on all addresses. | `container-ports-on-all-addresses` | [52803876665](https://github.com/jandubois/rancher-desktop/actions/runs/52803876665/job/163448220468) | [52796701657](https://github.com/jandubois/rancher-desktop/actions/runs/52796701657/job/163423876143) |  |
| localhostOnly restricts NodePort services to localhost | NodePort services still answer on all addresses with the setting on. | `localhost-only-ignored` | [52796710965](https://github.com/jandubois/rancher-desktop/actions/runs/52796710965/job/163423682711) | [52076256481](https://github.com/jandubois/rancher-desktop/actions/runs/52076256481/job/161022320314) |  |

```console
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=win -f engines=containerd -f windows-location=user -f package-id=PACKAGE_RUN -f tests=../qase/windows-ports:localhost-only-not-set,container-ports-on-all-addresses
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=win -f engines=containerd -f windows-location=system -f package-id=PACKAGE_RUN -f tests=../qase/windows-ports:node-ports-only-on-localhost,deleted-port-kept,localhost-only-ignored
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=win -f engines=containerd -f windows-location=user -f package-id=PACKAGE_RUN -f tests=../qase/windows-ports:node-ports-on-all-addresses
```

## bats/qase/wsl-integration.bats

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| the integration works | The docker CLI in the WSL distribution cannot reach the engine. | `no-docker-socket-in-distro` | [52796706340](https://github.com/jandubois/rancher-desktop/actions/runs/52796706340/job/163423864554) | [52796690804](https://github.com/jandubois/rancher-desktop/actions/runs/52796690804/job/163423668210) | compose |
| wsl-proxy closes its connections when the client exits | wsl-proxy keeps its connection open after the client exits. | `wsl-proxy-keeps-connections` | [52796706340](https://github.com/jandubois/rancher-desktop/actions/runs/52796706340/job/163423864554) | [52796690804](https://github.com/jandubois/rancher-desktop/actions/runs/52796690804/job/163423668210) |  |
| disabling the integration removes it from the distro | The docker CLI plugins stay in the distribution. | `disabled-integration-keeps-plugins` | [52796706340](https://github.com/jandubois/rancher-desktop/actions/runs/52796706340/job/163423864554) | [52796690804](https://github.com/jandubois/rancher-desktop/actions/runs/52796690804/job/163423668210) | the docker socket |
| the integration works after it is enabled again | The kubeconfig is not linked again. | `reenabled-kubeconfig-not-linked` | [52796706340](https://github.com/jandubois/rancher-desktop/actions/runs/52796706340/job/163423864554) | [52796690804](https://github.com/jandubois/rancher-desktop/actions/runs/52796690804/job/163423668210) | kubectl, docker and compose |
| the integration works after a restart | The setting for the integration is lost. | `integrations-not-saved` | [52796706340](https://github.com/jandubois/rancher-desktop/actions/runs/52796706340/job/163423864554) | [52796690804](https://github.com/jandubois/rancher-desktop/actions/runs/52796690804/job/163423668210) | kubectl, docker and compose |

```console
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=win -f engines=moby -f package-id=PACKAGE_RUN -f tests=../qase/wsl-integration:no-docker-socket-in-distro,wsl-proxy-keeps-connections,disabled-integration-keeps-plugins,reenabled-kubeconfig-not-linked,integrations-not-saved
```

## qase/diagnostics.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| a failed check can be muted and unmuted | A muted check stays in the list. | `muted-check-listed` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948072) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927843) | saving the mute, "Show Muted", and unmuting |
| Rerun updates the results and the time of the last run | Rerun returns the old results. | `rerun-keeps-old-results` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948020) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927843) | the time shown on the page |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=diagnostics:muted-check-listed
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=diagnostics:rerun-keeps-old-results
```

## qase/image-scan-and-extensions.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| scanning an image shows its vulnerabilities | The results page drops the result of the scan. | `scan-result-dropped` | [52836729237](https://github.com/jandubois/rancher-desktop/actions/runs/52836729237/job/163559914156) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927956) |  |
| an extension can open a web page | The web page does not open. | `extension-open-url` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066769977) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666175) |  |
| an extension can let the user choose files | The extension does not get the chosen files. | `extension-chosen-files` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066769914) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666175) | Cancel, and the options of the dialog |
| an extension can show notifications | The notifications do not appear. | `extension-notifications` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066769975) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666175) |  |
| installing an extension from the catalog adds it to the sidebar | The sidebar does not show the second extension. | `sidebar-new-extension` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066769940) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666175) | the installation and the Installed tab |
| a failed installation shows an error and does not install the extension | The card does not show the error. | `install-error-hidden` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066769865) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666175) | that the extension is not installed |
| the sidebar switches between two extensions in the same window | The page of the first extension stays open. | `extension-switch` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770131) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666175) | that no other window or message box opens |
| an extension can be uninstalled from the catalog | Uninstall does not do anything. | `uninstall-ignored` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770036) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666175) | the sidebar, the Installed tab and rdctl |
| the sidebar switches between two extensions in the same window: closed page | The page of the extension stays open after the user leaves it. | `extension-view-kept` | [52907084564](https://github.com/jandubois/rancher-desktop/actions/runs/52907084564/job/163797397623) | [52907074568](https://github.com/jandubois/rancher-desktop/actions/runs/52907074568/job/163796933873) |  |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=image-scan-and-extensions:scan-result-dropped
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=image-scan-and-extensions:extension-open-url
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=image-scan-and-extensions:extension-chosen-files
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=image-scan-and-extensions:extension-notifications
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=image-scan-and-extensions:sidebar-new-extension
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=image-scan-and-extensions:install-error-hidden
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=image-scan-and-extensions:extension-switch
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=image-scan-and-extensions:uninstall-ignored
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=image-scan-and-extensions:extension-view-kept
```

## qase/images-and-snapshots.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| cancelling a bulk delete keeps the images | Cancel deletes the images anyway. | `bulk-delete-cancel` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066769909) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666275) | the rows of the table |
| cancelling the form does not create a snapshot | Cancel returns to the list, but creates the snapshot in the background. | `snapshot-form-cancel` | [52696072704](https://github.com/jandubois/rancher-desktop/actions/runs/52696072704/job/163084152396) | [52696072704](https://github.com/jandubois/rancher-desktop/actions/runs/52696072704/job/163084152473) |  |
| creating a snapshot blocks the app and adds a snapshot card | The page does not list the new snapshot. | `snapshot-not-listed` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066769925) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666275) | that the dialog blocks the app, its text, and that Preferences closes |
| selecting all images shows how many can be deleted | The tooltip counts the protected images too. | `bulk-action-count` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066769871) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666275) |  |
| a bulk delete skips the protected images | The bulk delete includes a protected image. | `bulk-delete-protected` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066769857) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666275) | the deletion itself |
| cancelling the confirmation does not restore the snapshot | Cancel restores the snapshot anyway. | `restore-cancel` | [52686973904](https://github.com/jandubois/rancher-desktop/actions/runs/52686973904/job/163054425893) | [52686970820](https://github.com/jandubois/rancher-desktop/actions/runs/52686970820/job/163054426307) | the checks after it (the lock, the state of the backend and the setting) |
| restoring a snapshot brings back the settings and the images | The settings from the snapshot are not used after the restore. | `restore-settings` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066769918) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666275) | the images and the dialog |
| a snapshot created by rdctl blocks the app and other operations | The main window can still be used while rdctl creates a snapshot. | `rdctl-snapshot-not-modal` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066769844) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666275) | the refused second operation, and that the dialog opens |
| cancelling the creation keeps only the earlier snapshots | The snapshot is still created after Cancel. | `snapshot-create-cancel` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066769967) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666275) | the cleanup of a partial snapshot |
| creating a snapshot blocks the app and adds a snapshot card: a name with quotes | The snapshot gets another name than the one entered. | `snapshot-name-quotes-escaped` | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975953) | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975815) |  |
| selecting all images shows how many can be deleted: Rancher images | Images from Rancher can be deleted. | `rancher-images-not-protected` | [52907084564](https://github.com/jandubois/rancher-desktop/actions/runs/52907084564/job/163797397645) | [52907074568](https://github.com/jandubois/rancher-desktop/actions/runs/52907074568/job/163796933984) | that the bulk delete keeps the Rancher image |
| restoring a snapshot brings back the settings and the images: status bar | The status bar shows the old engine after the restore. | `restored-settings-not-shown` | [52907084564](https://github.com/jandubois/rancher-desktop/actions/runs/52907084564/job/163797397665) | [52907074568](https://github.com/jandubois/rancher-desktop/actions/runs/52907074568/job/163796933984) |  |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=images-and-snapshots:bulk-delete-cancel
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=images-and-snapshots:snapshot-form-cancel
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=images-and-snapshots:snapshot-not-listed
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=images-and-snapshots:bulk-action-count
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=images-and-snapshots:bulk-delete-protected
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=images-and-snapshots:restore-cancel
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=images-and-snapshots:restore-settings
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=images-and-snapshots:rdctl-snapshot-not-modal
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=images-and-snapshots:snapshot-create-cancel
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=images-and-snapshots:snapshot-name-quotes-escaped
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=images-and-snapshots:rancher-images-not-protected
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=images-and-snapshots:restored-settings-not-shown
```

## qase/kubernetes-version-and-image-pull.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| selecting a newer version upgrades Kubernetes without a warning | The warning about a reset appears before an upgrade too. | `upgrade-warning` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770012) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666477) | the upgrade itself |
| selecting an older version warns about the reset before it downgrades Kubernetes | The warning does not appear. | `no-downgrade-warning` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770042) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666477) | that Cancel keeps the version, and the downgrade itself |
| the version list has only the cached versions while offline | The list has all versions while offline. | `offline-versions` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770010) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666477) |  |
| the Images page shows whether a pull with ${ engine } was allowed or refused | The page shows a refused pull as successful. | `moby-pull-failure` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770013) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666477) | the text of the refusal |
| the Images page pulls a refused image with ${ engine } once the list is disabled | The list still applies after it was disabled. | `moby-disable-allowed-images` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770269) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666477) |  |
| the Images page shows whether a pull with ${ engine } was allowed or refused: pattern | A regular expression in the allowed-images list matches only its own text. | `allowed-images-pattern-escaped` | [52907084564](https://github.com/jandubois/rancher-desktop/actions/runs/52907084564/job/163797397708) | [52907074568](https://github.com/jandubois/rancher-desktop/actions/runs/52907074568/job/163796933976) | the same with containerd |
| a bulk delete removes the images pulled with containerd | The bulk delete removes only one of the selected images. | `containerd-bulk-delete-incomplete` | [52907084564](https://github.com/jandubois/rancher-desktop/actions/runs/52907084564/job/163797397711) | [52907074568](https://github.com/jandubois/rancher-desktop/actions/runs/52907074568/job/163796933976) | that nerdctl no longer lists the images |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=kubernetes-version-and-image-pull:upgrade-warning
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=kubernetes-version-and-image-pull:no-downgrade-warning
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=kubernetes-version-and-image-pull:offline-versions
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=kubernetes-version-and-image-pull:moby-pull-failure
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=kubernetes-version-and-image-pull:moby-disable-allowed-images
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=kubernetes-version-and-image-pull:allowed-images-pattern-escaped
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=kubernetes-version-and-image-pull:containerd-bulk-delete-incomplete
```

## qase/native-dialogs.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| system profile: ${ type } | Rancher Desktop quits without showing the error box. | `profile-error-silent` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770045) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666163) | which error the box shows, because the test cannot read it on Linux |
| user profile: ${ type } | Rancher Desktop quits without showing the error box. | `profile-error-silent` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770045) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666163) | which error the box shows, because the test cannot read it on Linux |
| start option for a locked setting | The app starts and changes the locked setting. | `start-option-ignores-lock` | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975912) | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975755) | the text of the error box |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=native-dialogs:profile-error-silent
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=native-dialogs:start-option-ignores-lock
```

## qase/port-forwarding-and-containers.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| a service can be forwarded to a random port | The forwarded port closes every connection. | `port-forward-traffic`, `pod-images` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770197) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666171) | Cancel |
| a service can be forwarded to a chosen port | The chosen port is ignored. | `chosen-port`, `nerdctl-message` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770231) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666171) | Cancel |
| the Containers page shows a container with a published port | A click on the link of a published port does nothing. | `port-link-ignored` | [52836729237](https://github.com/jandubois/rancher-desktop/actions/runs/52836729237/job/163559914205) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927911) | the cells other than the port and the uptime |
| the Containers page shows that a container has exited on its own | The page does not notice that the container has exited. | `exit-event` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770142) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666171) |  |
| the Images page shows the image of the pod in the k8s.io namespace | The page does not list the image of the pod. | `port-forward-traffic`, `pod-images` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770197) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666171) |  |
| the filter finds the containers of a pod by name and by image | The filter ignores the image. | `filter-by-image` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770235) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666171) | the filter by name |
| hovering over a shortened image name shows the full name | The tooltip shows the shortened name. | `full-image-name` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770240) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666171) |  |
| stopping the container of a pod shows the message from nerdctl | The page does not show the message. | `chosen-port`, `nerdctl-message` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770231) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666171) |  |
| deleting the stopped container of a pod asks for confirmation and shows the error from nerdctl | The page deletes without asking for confirmation. | `delete-confirmation` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770215) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666171) | the error from nerdctl |
| a bulk Delete removes only the stopped container of a pod | The bulk Delete includes the running containers. | `bulk-action-filter` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770211) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666171) | the deletion itself |
| the Containers page shows a container with a published port: uptime | The page shows an uptime of 57 years for a new container. | `uptime-wrong-unit` | [52907084564](https://github.com/jandubois/rancher-desktop/actions/runs/52907084564/job/163797397668) | [52907074568](https://github.com/jandubois/rancher-desktop/actions/runs/52907074568/job/163796933856) | an uptime that is wrong by minutes |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=port-forwarding-and-containers:port-forward-traffic,pod-images
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=port-forwarding-and-containers:chosen-port,nerdctl-message
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=port-forwarding-and-containers:port-link-ignored
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=port-forwarding-and-containers:exit-event
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=port-forwarding-and-containers:filter-by-image
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=port-forwarding-and-containers:full-image-name
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=port-forwarding-and-containers:delete-confirmation
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=port-forwarding-and-containers:bulk-action-filter
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=port-forwarding-and-containers:uptime-wrong-unit
```

## qase/preferences.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| the radio buttons switch the container engine | Apply does not save the container engine. | `engine-not-saved` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948044) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927909) | switching back to moby |
| the checkbox disables and enables Traefik | Apply does not save the Traefik setting. | `traefik-not-saved` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948136) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927909) | enabling it |
| the checkbox disables and enables Kubernetes | Apply does not save the Kubernetes setting. | `kubernetes-toggle-not-saved` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559947978) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927909) | enabling it, the port field, and the dashboard button |
| the window shows settings changed by rdctl | Preferences always shows the default Kubernetes port. | `port-field-shows-default` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948060) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927909) | the container engine and the Kubernetes checkbox |
| the radio buttons add and remove the PATH entry in .bashrc | "Automatic" adds the wrong directory to the PATH. | `path-entry-wrong-directory` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948108) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927909) | removing the entry |
| the Behavior checkboxes change their settings | Apply does not save any of the four Behavior settings. | `behavior-not-saved` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948265) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927909) | turning a setting off again, and checkboxes that change each other's settings |
| the mount type and the 9p options are saved | Apply does not save the mount type and the 9p options. | `mount-type-not-saved` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948041) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927909) | the 9p options on their own, and hiding them for other mount types |
| virtiofs shows a warning until VZ is selected | Preferences does not warn that virtiofs needs VZ. | `virtiofs-warning-missing` | [52816503026](https://github.com/jandubois/rancher-desktop/actions/runs/52816503026/job/163491259073) | [52816503026](https://github.com/jandubois/rancher-desktop/actions/runs/52816503026/job/163491259077) | the link to the VZ option |
| patterns can be added once the list is enabled | Apply does not save the patterns. | `allowed-patterns-not-saved` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948247) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927909) | that the list is read-only while it is disabled |
| duplicate patterns are rejected | The list accepts duplicate patterns without an error. | `duplicate-pattern-error-hidden` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948189) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927909) | the disabled Apply button, and ignoring upper and lower case |
| a new pattern can replace the duplicate | After a duplicate was rejected, the list does not accept a new pattern. | `pattern-lost-after-duplicate` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948303) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927909) | that the error goes away, and saving the new pattern |
| patterns can be edited and deleted | The list ignores edits and deletions. | `pattern-edits-ignored` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948145) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927909) | deleting a pattern, and saving the changes |
| disabling the list keeps the patterns but makes them read-only | The list can still be edited after it was disabled. | `disabled-patterns-editable` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948181) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927909) | the Add button, and that the patterns are kept |
| locked settings have a lock icon and cannot be changed | Locked settings are not locked, and do not have a lock icon. | `locked-fields-editable` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948066) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927909) | that a locked setting cannot be changed |
| settings stay locked after the main window was closed and reopened | Closing the main window unlocks all settings. | `locks-lost-on-reopen` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948226) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927909) | that a locked setting cannot be changed |
| the WSL proxy fields can be edited and saved once the proxy is enabled: saving | Apply does not save the proxy settings. | `wsl-proxy-not-saved` | [52862971428](https://github.com/jandubois/rancher-desktop/actions/runs/52862971428/job/163649003353) | [52862971428](https://github.com/jandubois/rancher-desktop/actions/runs/52862971428/job/163649003351) | each value on its own |
| the WSL proxy fields can be edited and saved once the proxy is enabled: disabled fields | The fields can be edited while the proxy is off. | `wsl-proxy-fields-always-enabled` | [52862971428](https://github.com/jandubois/rancher-desktop/actions/runs/52862971428/job/163649003302) | [52862971428](https://github.com/jandubois/rancher-desktop/actions/runs/52862971428/job/163649003351) | the fields other than the address |
| the checkboxes turn the integration with a distro on and off | Apply does not save the integration. | `wsl-integration-not-saved` | [52862971428](https://github.com/jandubois/rancher-desktop/actions/runs/52862971428/job/163649003353) | [52862971428](https://github.com/jandubois/rancher-desktop/actions/runs/52862971428/job/163649003351) | turning the integration off |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:engine-not-saved
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:traefik-not-saved
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:kubernetes-toggle-not-saved
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:port-field-shows-default
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:path-entry-wrong-directory
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:behavior-not-saved
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:mount-type-not-saved
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:virtiofs-warning-missing -f runners='["macos-15-intel"]'
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:allowed-patterns-not-saved
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:duplicate-pattern-error-hidden
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:pattern-lost-after-duplicate
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:pattern-edits-ignored
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:disabled-patterns-editable
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:locked-fields-editable
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:locks-lost-on-reopen
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:wsl-proxy-not-saved -f runners='["windows-latest"]'
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:wsl-proxy-fields-always-enabled -f runners='["windows-latest"]'
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=preferences:wsl-integration-not-saved -f runners='["windows-latest"]'
```

## qase/reset-and-snapshot-dialogs.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| Reset Kubernetes requests a wipe only when the checkbox is checked | The reset ignores the checkbox for deleting container images. | `wipe-checkbox-ignored` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948239) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559928111) | Cancel |
| a snapshot cannot reuse an existing name | The form accepts a name that is already used. | `used-snapshot-name-accepted` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948162) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559928111) | the number of snapshots afterwards |
| deleting a snapshot asks for confirmation | Cancel deletes the snapshot too. | `snapshot-delete-cancel` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948192) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559928111) | Delete itself, and the text of the dialog |
| failing to restore a snapshot shows the error and quits the app | The dialog does not give the reason for the failure. | `restore-error-hidden` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948117) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559928111) | the title, "Show logs", and quitting |
| a dialog blocks the app until the snapshot lock is gone | The dialog does not block the main window. | `rdctl-snapshot-not-modal` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948103) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559928111) | that the backend waits, and that the dialog closes |
| cancelling a Factory Reset keeps the app running | Cancel deletes the settings. | `factory-reset-cancel` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948450) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559928111) | that the app keeps running |
| Factory Reset keeps the cache when asked to | The option to keep the cache does the opposite. | `factory-reset-cache-inverted` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948278) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559928111) | that the other data is deleted, and that the option is off by default |
| Factory Reset deletes the cache by default | The option to keep the cache does the opposite. | `factory-reset-cache-inverted` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948278) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559928111) | that the other data is deleted, and that the option is off by default |
| Reset Kubernetes requests a wipe only when the checkbox is checked: plain reset | A reset without the checkbox deletes the VM. | `k8s-reset-wipes-vm` | [52907084564](https://github.com/jandubois/rancher-desktop/actions/runs/52907084564/job/163797397632) | [52907074568](https://github.com/jandubois/rancher-desktop/actions/runs/52907074568/job/163796933894) | that a plain reset does anything |
| Reset Kubernetes requests a wipe only when the checkbox is checked: wipe | A reset with the checkbox keeps the data in the VM. | `vm-reset-keeps-data` | [52907084564](https://github.com/jandubois/rancher-desktop/actions/runs/52907084564/job/163797397759) | [52907074568](https://github.com/jandubois/rancher-desktop/actions/runs/52907074568/job/163796933894) |  |
| deleting a snapshot asks for confirmation: date on the card | The card shows today's date instead of the date of the snapshot. | `snapshot-date-is-today` | [52907084564](https://github.com/jandubois/rancher-desktop/actions/runs/52907084564/job/163797397743) | [52907074568](https://github.com/jandubois/rancher-desktop/actions/runs/52907074568/job/163796933894) | that the card uses the local time zone, if the runner uses UTC |
| deleting a snapshot asks for confirmation: date in the dialog | The dialog doesn't show the date of the snapshot. | `dialog-snapshot-date-missing` | [52914801726](https://github.com/jandubois/rancher-desktop/actions/runs/52914801726/job/163820686615) | [52907074568](https://github.com/jandubois/rancher-desktop/actions/runs/52907074568/job/163796933894) |  |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=reset-and-snapshot-dialogs:wipe-checkbox-ignored
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=reset-and-snapshot-dialogs:used-snapshot-name-accepted
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=reset-and-snapshot-dialogs:snapshot-delete-cancel
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=reset-and-snapshot-dialogs:restore-error-hidden
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=reset-and-snapshot-dialogs:rdctl-snapshot-not-modal
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=reset-and-snapshot-dialogs:factory-reset-cancel
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=reset-and-snapshot-dialogs:factory-reset-cache-inverted
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=reset-and-snapshot-dialogs:k8s-reset-wipes-vm
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=reset-and-snapshot-dialogs:vm-reset-keeps-data
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=reset-and-snapshot-dialogs:snapshot-date-is-today
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=reset-and-snapshot-dialogs:dialog-snapshot-date-missing
```

## qase/status-help-and-snapshot-names.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| the status bar shows whether the internet is reachable | The status bar always says "online". | `network-check-ignored` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948053) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927880) | the connectivity check itself |
| the help button opens the documentation of the current tab | The help button always opens the start page of the documentation. | `help-opens-start-page` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948234) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927880) | the pages after the first one |
| the page and its dialogs show HTML as text | The Snapshots page renders HTML in the description of a snapshot, without images and scripts. | `snapshot-description-html` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948302) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927880) | the dialogs, and that an injected image or script is noticed |
| the page and the dialog for creating a snapshot show a name made of quotes | The message about the deleted snapshot leaves out the quotes in its name. | `snapshot-name-quotes-dropped` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948262) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927880) | the heading of the card, and the dialog |
| the dialog for creating a snapshot does not run HTML in the name | The dialog renders HTML in a snapshot name, without images and scripts. | `create-dialog-html` | [52836734054](https://github.com/jandubois/rancher-desktop/actions/runs/52836734054/job/163559948254) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927880) | that an injected image or script is noticed |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=status-help-and-snapshot-names:network-check-ignored
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=status-help-and-snapshot-names:help-opens-start-page
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=status-help-and-snapshot-names:snapshot-description-html
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=status-help-and-snapshot-names:snapshot-name-quotes-dropped
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=status-help-and-snapshot-names:create-dialog-html
```

## qase/sudo-prompt-and-engine-switch.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| Rancher Desktop starts after the user declines administrative access | The choice to always run without administrative access is not saved. | `sudo-choice-forgotten` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770022) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666230) | that startup goes on, and that the docker socket is unchanged |
| the Diagnostics page reports only the foreign docker CLI plugin link | The page does not report the foreign link. | `foreign-plugin-link` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770067) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666230) | that it leaves out the repaired link |
| switching to containerd removes an open extension that needs moby | The extension stays after the switch. | `keep-moby-extension` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066769987) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666230) | the sidebar item, the open page and the card in the catalog |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=sudo-prompt-and-engine-switch:sudo-choice-forgotten
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=sudo-prompt-and-engine-switch:foreign-plugin-link
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=sudo-prompt-and-engine-switch:keep-moby-extension
```

## qase/tray-menu.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| the icon appears when the app starts in the background | The tray icon does not appear. | `tray-icon` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770173) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666266) |  |
| the menu shows that Kubernetes is disabled | The menu says that Kubernetes is stopped. | `tray-disabled` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770244) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666266) |  |
| the menu shows whether the internet is reachable | The menu says "online" while offline. | `tray-offline` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770226) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666266) | the change back to online |
| the menu shows that Kubernetes is running | The menu still says that Kubernetes is starting. | `tray-started` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770261) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666266) |  |
| the menu opens the main window | The menu item does not open the window. | `tray-main-window` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770225) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666266) |  |
| hiding the icon does not stop the app | Hiding the icon stops the VM. | `hide-icon-stops-backend` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770232) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666266) | that the icon disappears and comes back |
| the menu restores the minimized main window | The menu item does nothing while the window is minimized. | `minimized-window-not-restored` | [52876909189](https://github.com/jandubois/rancher-desktop/actions/runs/52876909189/job/163695955915) | [52863609584](https://github.com/jandubois/rancher-desktop/actions/runs/52863609584/job/163651196617) |  |
| the restored main window has the focus | The window comes back without the focus. | `restored-window-unfocused` | [52862971428](https://github.com/jandubois/rancher-desktop/actions/runs/52862971428/job/163649003352) | [52862971428](https://github.com/jandubois/rancher-desktop/actions/runs/52862971428/job/163649003376) |  |
| hiding the icon does not stop the app: Kubernetes status | The menu says that Kubernetes is stopped after the icon was hidden and shown again. | `tray-state-lost-after-hide` | [52907084564](https://github.com/jandubois/rancher-desktop/actions/runs/52907084564/job/163797397589) | [52907074568](https://github.com/jandubois/rancher-desktop/actions/runs/52907074568/job/163796933909) |  |
| the menu shows that Kubernetes is running: container engine | The menu shows the old engine after a switch. | `tray-engine-not-updated` | [52907084564](https://github.com/jandubois/rancher-desktop/actions/runs/52907084564/job/163797397706) | [52907074568](https://github.com/jandubois/rancher-desktop/actions/runs/52907074568/job/163796933909) | that the menu shows the engine before the switch |
| a snapshot operation disables the menu items except the one for the main window: during the operation | All menu items stay enabled during a snapshot operation. | `tray-enabled-while-locked` | [52907084564](https://github.com/jandubois/rancher-desktop/actions/runs/52907084564/job/163797397677) | [52907074568](https://github.com/jandubois/rancher-desktop/actions/runs/52907074568/job/163796933909) | each item on its own |
| a snapshot operation disables the menu items except the one for the main window: after the operation | The menu items stay disabled after the snapshot operation. | `tray-stays-locked` | [52907084564](https://github.com/jandubois/rancher-desktop/actions/runs/52907084564/job/163797397619) | [52907074568](https://github.com/jandubois/rancher-desktop/actions/runs/52907074568/job/163796933909) | each item on its own |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=tray-menu:tray-icon
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=tray-menu:tray-disabled
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=tray-menu:tray-offline
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=tray-menu:tray-started
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=tray-menu:tray-main-window
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=tray-menu:hide-icon-stops-backend
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=tray-menu:minimized-window-not-restored -f runners='["windows-latest"]'
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=tray-menu:restored-window-unfocused -f runners='["windows-latest"]'
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=tray-menu:tray-state-lost-after-hide
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=tray-menu:tray-engine-not-updated
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=tray-menu:tray-enabled-while-locked
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=tray-menu:tray-stays-locked
```

## e2e/startup-profiles.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| Standard test with only a system profile: the first-run window stays closed | Rancher Desktop ignores the system profile. | `system-profile-not-found` | [52836729237](https://github.com/jandubois/rancher-desktop/actions/runs/52836729237/job/163559914069) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927947) | the settings from the profile |
| Standard tests: the settings come from the expected profile | Rancher Desktop uses the settings from the wrong profile, or ignores the profile. | `system-profile-ignored` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770227) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666207) |  |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=e2e/startup-profiles:system-profile-not-found
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=e2e/startup-profiles:system-profile-ignored
```

## e2e/containers.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| should execute a command and display its output | The shell never receives the Enter key. | `shell-enter-lost` | [52836729237](https://github.com/jandubois/rancher-desktop/actions/runs/52836729237/job/163559914046) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927922) |  |
| should preserve the session when switching between Logs and Shell tabs | Going back to the Shell tab starts a new shell. | `shell-session` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770283) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666288) |  |
| summary table shows key container fields | The Info tab shows the wrong image. | `container-image-wrong` | [52836729237](https://github.com/jandubois/rancher-desktop/actions/runs/52836729237/job/163559914146) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927922) | the ID and the name |
| summary table shows IP address | The Info tab doesn't show the IP address. | `container-ip-missing` | [52836729237](https://github.com/jandubois/rancher-desktop/actions/runs/52836729237/job/163559914114) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927922) |  |
| environment and command sections show the container settings | The Info tab doesn't show the environment variables. | `container-env-not-listed` | [52836729237](https://github.com/jandubois/rancher-desktop/actions/runs/52836729237/job/163559913973) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927922) | the command |
| mounts section can be expanded | The Info tab doesn't list the mounts. | `container-mounts-not-listed` | [52836729237](https://github.com/jandubois/rancher-desktop/actions/runs/52836729237/job/163559914162) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927922) |  |
| switching to Logs tab and back preserves Info data | The Info tab loses the container ID after a visit to another tab. | `container-id-lost-after-tab-switch` | [52836729237](https://github.com/jandubois/rancher-desktop/actions/runs/52836729237/job/163559914179) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927922) |  |
| charts show the activity of a running container | The CPU chart stays at 0. | `cpu-chart-zero` | [52836729237](https://github.com/jandubois/rancher-desktop/actions/runs/52836729237/job/163559914113) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927922) | the charts for memory, network and disk |
| process table shows the main process of the container | Every cell of the process table shows an x. | `process-table-garbled` | [52836729237](https://github.com/jandubois/rancher-desktop/actions/runs/52836729237/job/163559914197) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559927922) | the command on its own |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=e2e/containers:shell-enter-lost
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=e2e/containers:shell-session
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=e2e/containers:container-image-wrong
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=e2e/containers:container-ip-missing
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=e2e/containers:container-env-not-listed
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=e2e/containers:container-mounts-not-listed
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=e2e/containers:container-id-lost-after-tab-switch
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=e2e/containers:cpu-chart-zero
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=e2e/containers:process-table-garbled
```

## e2e/volumes.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| Browse volume files: the page lists a known file | The file browser doesn't list any files. | `volume-files-not-listed` | [52836729237](https://github.com/jandubois/rancher-desktop/actions/runs/52836729237/job/163559914143) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559928238) | the size, the breadcrumb and the history |
| Browse volume files: Back returns to the previous directory | Back leaves the file browser. | `directory-history` | [52690719698](https://github.com/jandubois/rancher-desktop/actions/runs/52690719698/job/163066770343) | [52690716611](https://github.com/jandubois/rancher-desktop/actions/runs/52690716611/job/163066666220) |  |
| Search volumes | The search box doesn't filter tables. | `search-box-ignored` | [52836729237](https://github.com/jandubois/rancher-desktop/actions/runs/52836729237/job/163559914258) | [52836720336](https://github.com/jandubois/rancher-desktop/actions/runs/52836720336/job/163559928238) |  |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=e2e/volumes:volume-files-not-listed
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=e2e/volumes:directory-history
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=e2e/volumes:search-box-ignored
```

## e2e/preferences.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| Environment tab after reopening Preferences | Preferences always reopens the Application page on the General tab. | `application-tab-forgotten` | [52836729237](https://github.com/jandubois/rancher-desktop/actions/runs/52836729237/job/163559914151) | [52836725126](https://github.com/jandubois/rancher-desktop/actions/runs/52836725126/job/163559935448) |  |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=e2e/preferences:application-tab-forgotten
```

## bats/tests/snapshots/test_rdctl_snapshot.bats

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| complain about missing argument | Without a snapshot name, the command crashes instead of printing an error message. | `snapshot-missing-name-crash` | [52838447618](https://github.com/jandubois/rancher-desktop/actions/runs/52838447618/job/163566020216) | [52838447618](https://github.com/jandubois/rancher-desktop/actions/runs/52838447618/job/163566020222) | `restore` and `delete`, because the test stops at `create` |

```console
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=containerd -f package-id=PACKAGE_RUN -f tests=snapshots/test_rdctl_snapshot:snapshot-missing-name-crash
```

## bats/tests/snapshots/restore-snapshot-after-factory-reset.bats

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| verify that the image has been restored | Restoring a snapshot brings back only the settings, not the VM. | `restore-skips-disk` | [52838447618](https://github.com/jandubois/rancher-desktop/actions/runs/52838447618/job/163566020299) | [52838447618](https://github.com/jandubois/rancher-desktop/actions/runs/52838447618/job/163566020210) |  |

```console
gh workflow run bats.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f platforms=linux -f engines=containerd -f package-id=PACKAGE_RUN -f tests=snapshots/restore-snapshot-after-factory-reset:restore-skips-disk
```

## src/go/wsl-helper (Go unit test)

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| The installer detects that WSL is missing | The check accepts any exit code of "wsl --version", so a missing WSL counts as installed. | `wsl-version-exit-code-ignored` | [52833845162](https://github.com/jandubois/rancher-desktop/actions/runs/52833845162/job/163550106987) | [52833845162](https://github.com/jandubois/rancher-desktop/actions/runs/52833845162/job/163550106359) | that the installer then stops |

To repeat it, push to this branch. Every push runs `wsl-detection-test.yaml` with and without the break.

## qase/first-run-window.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| the choices in the first-run window are saved: PATH management | Choosing Manual has no effect. | `first-run-path-not-saved` | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975659) | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975733) |  |
| the choices in the first-run window are saved: container engine | containerd looks selected, but is not saved. | `first-run-engine-not-saved` | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975841) | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975733) |  |
| the choices in the first-run window are saved: Kubernetes | Closing the window turns Kubernetes on again. | `first-run-kubernetes-not-saved` | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975714) | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975733) |  |
| the choices in the first-run window are saved: Kubernetes version | The default version is saved instead of the chosen one. | `first-run-version-not-saved` | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975783) | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975733) |  |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=first-run-window:first-run-path-not-saved
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=first-run-window:first-run-engine-not-saved
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=first-run-window:first-run-kubernetes-not-saved
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=first-run-window:first-run-version-not-saved
```

## qase/cluster-dashboard.e2e.spec.ts

| Test | What was broken | Break | Failed | Passed | Not proved |
|---|---|---|---|---|---|
| the dashboard lists the pod and the service with their namespace: pods | The Pods list has only the pods of kube-system. | `dashboard-pods-missing` | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975773) | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975657) | the check of the namespace |
| the dashboard lists the pod and the service with their namespace: services | The Services list has only the services of kube-system. | `dashboard-services-missing` | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975900) | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975657) | the check of the namespace |
| a new pod replaces a pod deleted in the dashboard | The dialog closes without an error, but the pod stays. | `dashboard-delete-ignored` | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975699) | [52862960333](https://github.com/jandubois/rancher-desktop/actions/runs/52862960333/job/163648975657) | the new pod, and Force Delete |

```console
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=cluster-dashboard:dashboard-pods-missing
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=cluster-dashboard:dashboard-services-missing
gh workflow run qase-e2e.yaml --repo jandubois/rancher-desktop --ref qase/break-switch -f tests=cluster-dashboard:dashboard-delete-ignored
```

## Tests that failed because of a bug

Their notes say what fixes the bug and how to see the failure. A test marked `test.fail` keeps its job green while the bug exists.

### Rancher Desktop starts with an empty list in the locked profile

`bats/qase/system-profiles-and-host-files.bats`. On Windows, Rancher Desktop doesn't start when the locked profile has an empty list of allowed extensions. The test passes on Linux, which doesn't have this bug. Failed: [51995012659](https://github.com/rancher-sandbox/rancher-desktop/actions/runs/51995012659/job/160761846482). Passed: [51923884910](https://github.com/jandubois/rancher-desktop/actions/runs/51923884910).

The failing side is confirmed on Windows with both engines and in all three attempts; the saved settings.json has the list [""]. No BATS run on Windows used a build with the fix (draft PR #11608), only its Jest tests ran there. The test passes on Linux (51923884910), which never had this bug, and is skipped on Windows since 52007283011. Three later tests in the file failed in the same run only because the app was not running, so they are not evidence.

### the VM uses the /etc files from the new image

`bats/qase/upgrade.bats`. After an upgrade, the VM keeps its old system files. An earlier version of the test found this. The current one starts the old release twice, which avoids the bug. Failed: [51892605528](https://github.com/jandubois/rancher-desktop/actions/runs/51892605528/job/160437395358). Passed: [52448031628](https://github.com/jandubois/rancher-desktop/actions/runs/52448031628/job/162247079188).

Linux, both engines. The passing run used package 52446849535, built from the fix in draft PR #11626 (30da0ee53), and 466c0af46 of the test, which starts the release only once. Before the upgrade its VM had Alpine 3.24.3, so the check was real. 52443304955 passed with the earlier fix commit 3b2bcddf1. On qase/all the test still starts the release twice, which avoids the bug.

### requests to a noproxy domain bypass the proxy

`bats/qase/windows-network.bats`. With the WSL proxy on, HTTPS requests to a domain in the noproxy list time out. The current test expects the timeout until the fix is merged. Failed: [52076288375](https://github.com/jandubois/rancher-desktop/actions/runs/52076288375/job/161022432834). Passed: [52220503812](https://github.com/jandubois/rancher-desktop/actions/runs/52220503812/job/161485169330).

Windows, both engines, and the test body is the same in both runs. In the saved moproxy.log of the failing run, moproxy connects to itself 5,115 times with containerd. The passing run did not have the fix in its package: both used package 52008713253, and the trial test wrote the fixed service script of draft PR #11610 into the VM. On qase/all the test expects the timeout and skips the rest, so its green runs do not prove that the feature works.

### the Snapshots page confirms the creation of a snapshot

`qase/images-and-snapshots.e2e.spec.ts`. The Snapshots page doesn't show that a snapshot was created. Failed: [51668250473](https://github.com/jandubois/rancher-desktop/actions/runs/51668250473/job/159713948742). Passed: [52432169586](https://github.com/jandubois/rancher-desktop/actions/runs/52432169586/job/162204334004).

Marked test.fail in the failing run, so the job was green. The CI log shows only the failure after 5 s; the reason comes from the saved trace of that run (no message appeared). The passing run has the fix of draft PR #11622 (commit 7d451d218) and no mark. Same result on Linux and Windows in that run, and on macOS in 52446163253.

### the Snapshots page confirms the cancellation of a snapshot

`qase/images-and-snapshots.e2e.spec.ts`. After an earlier restore, cancelling a new snapshot shows "Cancelled restoration" with the wrong name. Failed: [51668250473](https://github.com/jandubois/rancher-desktop/actions/runs/51668250473/job/159713948742). Passed: [52432169586](https://github.com/jandubois/rancher-desktop/actions/runs/52432169586/job/162204334004).

Marked test.fail in the failing run. The saved trace of that run has the wrong message. The passing run has the fix of draft PR #11622 and no mark. It also passed on Windows in that run, and on macOS in 52446163253.

### the backend restarts after the snapshot was cancelled

`qase/images-and-snapshots.e2e.spec.ts`. After a snapshot is cancelled, the VM stays stopped. Failed: [51668250473](https://github.com/jandubois/rancher-desktop/actions/runs/51668250473/job/159713948742). Passed: [52432169586](https://github.com/jandubois/rancher-desktop/actions/runs/52432169586/job/162204334004).

Marked test.fail in the failing run; it waited the full 2 minutes. The log has no error text for an expected failure. The saved snapshots.log shows that the cancel hit rdctl while it waited for the backend to stop. In later unfixed runs (such as 51931546966) the separate test "the backend stops although the snapshot was cancelled" passed just before this one failed. The passing run has the fix of draft PR #11623 and no mark; it took 39 s on Linux and 31 s on Windows. On macOS the fixed build still failed in 52432169586 attempt 2 and 52442876416 (state STARTING after 2 minutes), and passed in 52446163253 after the limit was raised to 5 minutes.

### the row menu stops and starts a container

`qase/port-forwarding-and-containers.e2e.spec.ts`. With containerd, the Containers page still shows "exited" after a container was started again. Failed: [52000724989](https://github.com/jandubois/rancher-desktop/actions/runs/52000724989/job/160780192176). Passed: [52007597138](https://github.com/jandubois/rancher-desktop/actions/runs/52007597138/job/160802294983).

Windows, containerd. It failed in all attempts of the failing run, whose build already had the first two fixes of draft PR #11607, so this isolates the missing refresh on /tasks/start. The passing build adds that fix (the spec is the same). It also failed on Linux without any of the fixes, showing "created" (51928846228 job 160552985162), and passed there in 51931541471.

### the Containers page shows only the containers in the selected namespace

`qase/port-forwarding-and-containers.e2e.spec.ts`. With containerd, the Containers page still shows the default namespace after a person selects another one. Failed: [51692765641](https://github.com/jandubois/rancher-desktop/actions/runs/51692765641/job/159794983350). Passed: [51732773236](https://github.com/jandubois/rancher-desktop/actions/runs/51732773236/job/159925413586).

Containerd only. Intermittent: it failed only in the third attempt of this run and of 51928849356, and passed in the first two attempts of both. Same spec in both runs; the passing build has the first two fixes of draft PR #11607, and passed in all three trial runs without retries.

### the filter finds containers by state

`qase/port-forwarding-and-containers.e2e.spec.ts`. The filter on the Containers page doesn't find containers by state. Failed: [51931546966](https://github.com/jandubois/rancher-desktop/actions/runs/51931546966/job/160561518468). Passed: none.

No passing run exists, because no build with a fix has been made. Marked test.fail; it fails with moby and with containerd in every run that reaches it. The CI log has no error text for expected failures.

### the row menu stops only the selected container of a pod

`qase/port-forwarding-and-containers.e2e.spec.ts`. With containerd, the Containers page stops updating and shows a stopped container as running. Failed: [51928849356](https://github.com/jandubois/rancher-desktop/actions/runs/51928849356/job/160552995582). Passed: [51931541471](https://github.com/jandubois/rancher-desktop/actions/runs/51931541471/job/160561500666).

Containerd only; the moby copy of this test never failed. Same spec in both runs. The passing build has the first two fixes of draft PR #11607, and passed in 51931544399 and 51931546966 too. Intermittent without the fix (it passed in 51923905831). The log shows the stale state for 60 s, not which cause was responsible.

### stopping the container of a pod does not show an error

`qase/port-forwarding-and-containers.e2e.spec.ts`. With containerd, stopping the container of a pod shows an error. Failed: [51923905831](https://github.com/jandubois/rancher-desktop/actions/runs/51923905831/job/160537385298). Passed: none.

No passing run exists, because no build with a fix has been made. Marked test.fail. The saved trace of this run shows that the check for no banner failed.

### the stopped container of a pod can be deleted

`qase/port-forwarding-and-containers.e2e.spec.ts`. With containerd, the stopped container of a pod can't be deleted. Failed: [51923905831](https://github.com/jandubois/rancher-desktop/actions/runs/51923905831/job/160537385298). Passed: none.

No passing run exists, because no build with a fix has been made. Marked test.fail. The saved trace of this run shows that the container was still listed.

### a bulk Delete removes only the stopped container

`qase/port-forwarding-and-containers.e2e.spec.ts`. With containerd, the Containers page lists the containers of another namespace. Failed: [51692758665](https://github.com/jandubois/rancher-desktop/actions/runs/51692758665/job/159794961343). Passed: [51732773236](https://github.com/jandubois/rancher-desktop/actions/runs/51732773236/job/159925413586).

Containerd only. Same spec in both runs; only the app differs. The passing build has the first two fixes of draft PR #11607, and passed in 51732777082 and 51732780680 too. The bug is intermittent: this test passed once without the fix (51923905831). In 51928843365 it failed at a later check, because the page did not offer to delete the stopped container.

### Apply stays disabled when one duplicate replaces another

`qase/preferences.e2e.spec.ts`. On the Allowed Images tab, replacing one duplicate pattern with another enables Apply, although the error still shows. Failed: [51688003713](https://github.com/jandubois/rancher-desktop/actions/runs/51688003713/job/159779244434). Passed: none.

No passing run exists, because no build with a fix has been made. The failing side is confirmed: this test is marked test.fail, and 51687189931 (job 159776512448) has the error text (Apply enabled instead of disabled), from when the check was still part of "duplicate patterns are rejected". That other test passes now only because the check moved out of it.

### failing to create a snapshot shows the error

`qase/reset-and-snapshot-dialogs.e2e.spec.ts`. On Windows, a long error message covers the Close button in the snapshot error dialog. Failed: [52000722054](https://github.com/jandubois/rancher-desktop/actions/runs/52000722054/job/160780183264). Passed: [52007597138](https://github.com/jandubois/rancher-desktop/actions/runs/52007597138/job/160802294973).

Windows only; Linux passed in both runs. The log says that the "Show logs" link takes the clicks. Same spec; the passing build has the fixes of draft PR #11606. Do not cite the Windows failure in 51995292461 or the Linux failure in 51663918591: those were mistakes in the test.

### the dashboard item is disabled while Kubernetes is disabled

`qase/tray-menu.e2e.spec.ts`. The dashboard item in the tray menu stays enabled while Kubernetes is disabled. Failed: [52240542942](https://github.com/jandubois/rancher-desktop/actions/runs/52240542942/job/161548906691). Passed: [52432169586](https://github.com/jandubois/rancher-desktop/actions/runs/52432169586/job/162204333950).

Marked test.fail in the failing run, so the log has no error text. The marked test has one check that can fail, and the item is known to be in the menu at that point. Failed on Linux, Windows and macOS (jobs 161548906691, 161548906661, 161548906621). The passing run has the fix of draft PR #11625 and no mark; it passed on all three platforms (macOS in attempt 2, job 162212020149).
