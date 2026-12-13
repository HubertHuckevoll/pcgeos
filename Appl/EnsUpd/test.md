# Ensemble Update staging tests

## Local staging on Linux x86-64

Use this procedure to create an independent test installation on each machine. It includes a local HTTPS server and all three channels. The manual procedure below is only for a separate HTTPS origin.

### Prepare the host

Use the following checkouts. The revisions identify the companion repositories used for this test.

- [pcgeos](https://github.com/HubertHuckevoll/pcgeos) in ~/pcgeos. Use the revision that contains this document and the matching Test directory.
- [pcgeos-packaging](https://github.com/HubertHuckevoll/pcgeos-packaging) in ~/pcgeos-packaging, revision 84b3d82. Keep pack-ensemble.sh, pack-ensemble.conf and templ together. The script locates this repository next to pcgeos.
- [pcgeos-tools](https://github.com/HubertHuckevoll/pcgeos-tools) in ~/pcgeos-tools, revision e9ac592. The script uses this exact path for aihelp.py and creates the temp directory there.

Follow the [PC/GEOS build instructions](../../README.md#how-to-build) and complete an NC build. Use the same shell with WATCOM, ROOT_DIR, LOCAL_ROOT and PATH set for the build. Both EC and NC builds of EnsUpd must work. The test installation uses the NC geode.

Install Bash, Git, Python 3 with SSL support at /usr/bin/python3, OpenSSL, curl, zip, unzip, find, awk and sed. Use a systemd user session with systemd-run and systemctl. Keep TCP port 8443 free on 127.0.0.1. Use a file system that permits execution of the Basebox binary under your home directory.

Check the environment before setup.

```sh
cd ~/pcgeos
command -v pmake wcc goc glue python3 openssl curl zip unzip find awk sed systemd-run systemctl
systemctl --user show-environment >/dev/null
~/pcgeos-tools/aihelp.py build Appl/EnsUpd
```

### Create the installation

From the repository root, run the setup once.

```sh
python3 Appl/EnsUpd/Test/stage.py
```

The script verifies the release ZIPs against the SHA-256 digests in stage.py. It uses matching files from ~/Downloads or downloads the three assets in section 1 from GitHub. It creates a separate build of Ensemble Update, nine packages and a disposable English installation in ~/EnsUpdTest. It does not start PC/GEOS.

The local test is an exception to the unchanged binary procedure below. Basebox 2.2-beta1 uses its own certificate bundle. Only the Linux x86-64 copies in the local fixtures receive a test bundle in place of the public roots. They trust only the generated test CA. The host trust store stays unchanged. Do not distribute these fixtures. The CA private key is deleted after signing. The server key is in ~/.local/share/EnsUpdTest, outside the mounted directory. The certificate is valid for one year.

### Start and test

Start the disposable installation with this command on each full launch.

```sh
~/EnsUpdTest/start.sh
```

The script checks https://localhost:8443 and starts the ensupd-staging user service if necessary. It clears the Basebox override and calls the outer launcher. Initial setup consumes UPDATE.TXT. Open Ensemble Update in WORLD.

- Release is the initial state. Confirm GEOS1 and BBX1 in the Installed column.
- Select Beta in the Channel list. Verify that both available tags are green and use Download & Install. Exit Ensemble completely and run the same start command again. Confirm GEOS2 and BBX2.
- To reproduce the installation with all three versions present, repeat the update and full restart with Latest. Confirm 6.0-beta1 and beta-2.2. The PC/GEOS directory is FREEGEOS/GEOS3. The Basebox directory is BASEBOX/beta-2.2.
- With Latest installed, check Release and Beta. Both rows must show older versions in red. Select Latest and verify that both tags return to the normal text color. Only the local staging build uses the fixture sequence to compare the different tag formats. Leave Download & Install untouched to keep the Latest versions active. See section 3 for the other tests.

Use these commands to operate the service separately.

```sh
~/EnsUpdTest/start.sh --server-only
tail -f ~/EnsUpdTest/Server/requests.log
~/EnsUpdTest/start.sh --stop
```

### Rebuild only Ensemble Update

Close Ensemble Update after any active operation finishes. Leave it closed until the command completes. Basebox and the test server can stay running. Run this command from ~/pcgeos.

```sh
python3 Appl/EnsUpd/Test/stage.py --rebuild
```

The command builds both variants with https://localhost:8443 and replaces only ~/EnsUpdTest/ENSEMBLE/WORLD/ENSUPD.GEO. It preserves the packages, certificates, installed versions, settings and server scripts. Open Ensemble Update again in WORLD. The normal build uses the production service. Do not copy that geode into the test installation.

### Troubleshooting and reset

- If setup fails during the build, repeat the environment checks. Check that Installed/Appl/EnsUpd contains Makefile and dependencies.mk and that ~/pcgeos-tools/aihelp.py is executable.
- If the service fails, check `systemctl --user status ensupd-staging.service`, ~/EnsUpdTest/Server/requests.log and `ss -ltnp 'sport = :8443'`. Resolve any port conflict before you retry with --server-only.
- If HTTPS fails, check the system clock and run `openssl verify -CAfile ~/EnsUpdTest/Server/ca.pem -verify_hostname localhost ~/EnsUpdTest/Server/localhost.pem`. Keep the server certificate, key and Basebox fixtures from the same setup. If they differ or the certificate expired, create a fresh installation.
- If --rebuild reports an open geode, close Ensemble Update. If the file stays open, exit the disposable Ensemble session and retry.
- For a fresh baseline or after an incomplete setup, exit Ensemble and stop the test service with ~/EnsUpdTest/start.sh --stop if the script exists. Move both ~/EnsUpdTest and ~/.local/share/EnsUpdTest to unused backup names if present. Run the initial setup again. It refuses to overwrite either directory.

## Manual setup for a separately trusted HTTPS origin

Use a disposable PM32 installation. Build EnsUpd with ENSUPD_ORIGIN set to the quoted HTTPS origin of the test server. Use the standard HTTP URL driver supplied with Ensemble.

Use the current outer launchers and basebox.launch.templ.conf. Check that ENSUPD.VER contains the single ASCII byte 1. In the writable INI file, add ENSROOT=. to the drives list under [hostfs] and use drives.list = merged. The launcher must start Basebox in the Ensemble root. Keep the fixture binaries unchanged.

## 1. Prepare the fixture ZIPs

1. Download `pcgeos-ensemble_nc.zip` for English and `pcgeos-ensemble_german.zip` for German from [PC/GEOS 6.0-beta1](https://github.com/bluewaysw/pcgeos/releases/tag/6.0-beta1). Download `pcgeos-basebox.zip` from [Basebox 2.2-beta1](https://github.com/bluewaysw/pcgeos-basebox/releases/tag/2.2-beta1). Extract each ZIP into its own working directory.
2. From each PC/GEOS asset, copy `ENSEMBLE/FREEGEOS/600BETA1/` twice. Name the copies `GEOS1/` and `GEOS2/`. In each copy, set `versionTag` in `BOOT/NET.INI` to that directory name. Set `languageTag` to `EN` or `DE` and `platform` to `pm32` for the Basebox test installation. Put all three keys under `[system]` and preserve the original INI encoding and line endings. Copy the release’s `ENSEMBLE/SETUP.BAT` for each variant and change its `GSETUP` path to the matching directory under `FREEGEOS/`. Preserve the DOS line endings and the final newline.
3. Copy the Basebox release’s `ENSEMBLE/BASEBOX/202BETA1/` twice. Name the copies `BBX1/` and `BBX2/`. For each variant, render `ENSEMBLE/BASEBOX/ensemble-run.sh` and `ensemble-run.cmd` from the launcher templates in `pcgeos-packaging` that implement `BASEBOX_RELEASE_TAG`. Set their default `BASEBOX_BUILD` to the corresponding directory. Preserve the existing host override and Unix execute permissions.
4. Add `PATCHED.TXT` inside each renamed version directory. Use plain text with the component, upstream release, and fixture tag on separate lines. For example, use `Component=Basebox`, `Source=2.2-beta1`, and `Fixture=BBX2`. Keep the PC/GEOS image, Basebox binaries, and other payload files byte-for-byte identical to their release copies.
5. Create one ZIP per variant with `ENSEMBLE/` at its root. Each PC/GEOS ZIP contains one `FREEGEOS/` version tree and `SETUP.BAT`. Each Basebox ZIP contains one `BASEBOX/` version tree and both Basebox starters under `BASEBOX/`. Include directory entries before their children. Preserve relative paths and Unix file modes when creating the ZIP. Inspect the entries with `unzip -l` and run `unzip -t` on each archive.

Use the names `GEOS1-EN-pm32.zip`, `GEOS2-EN-pm32.zip`, `GEOS1-DE-pm32.zip`, `GEOS2-DE-pm32.zip`, `BBX1.zip`, and `BBX2.zip`. The same Basebox ZIP serves both languages.

For tests of the latest channel, use GEOS3 as the directory and 6.0-beta1 as the release tag. Use beta-2.2 for the Basebox directory and tag. Name the archives 6.0-beta1-EN-pm32.zip, 6.0-beta1-DE-pm32.zip and beta-2.2.zip. Check that the selected scripts use the directories and the requests use the release tags.

## 2. Serve the fixtures over HTTPS

Choose a hostname reachable from the test installation and use a certificate that the test client trusts. Create a staging directory with `public/zips/` and put the fixture ZIPs there. Keep the TLS key outside `public/`.

Copy [serve.py](Test/serve.py) into the staging directory. It listens on 127.0.0.1 port 8443. For an external hostname, run it behind a reverse proxy on the same host. The server uses the production paths. The release channel selects version 1. The beta channel selects version 2. Use latest to test the longer tags.

Start the server with `python3 serve.py https://staging.example.net:8443 fullchain.pem privkey.pem`, using your hostname and certificate paths. Use the same HTTPS origin as the test build’s base URL. Check both endpoints with `curl` before opening the test build.

```sh
curl --fail 'https://staging.example.net:8443/pcgeos/update/latest?channel=beta&language=DE&platform=pm32&versionTag=GEOS1'
curl --fail 'https://staging.example.net:8443/pcgeos-basebox/update/latest?channel=beta&versionTag=BBX1'
```

Repeat with `release`. Check the returned tags and download each returned URL. The server logs the requested `versionTag` and selects the fixture by channel. Omit `language` on one PC/GEOS request and confirm that it selects the English ZIP. Confirm that PC/GEOS returns `platform` in the response and archive URL. Basebox uses the fields `channel`, `versionTag`, `url`, and `hash`.

## 3. Run the tests on a disposable installation

1. Prepare a disposable Ensemble installation from the `GEOS1` and `BBX1` fixtures with the host launchers and configuration from the Ensemble package. Run setup for `GEOS1` and clear any host `BASEBOX_BUILD` override. Put the test build of `ensupd.geo` in the writable application tree so it remains available after the GEOS image changes. Register Ensemble Update directly in `execOnStartup`. Start Ensemble with the default release channel. Confirm that the server receives both requests and that no updater window appears. Repeat the restart with a delayed server response. A background connection during the check must leave the window hidden. Launch Ensemble Update from GeoManager and ISDesk during the delayed check in separate runs. Confirm that the window opens immediately each time.
2. Check `Release`. Confirm that both tags match, both server tags use the normal text color, Download & Install is disabled and Exit is the default button. Check that the first heading is blank, Installed and Available are underlined, and the row gaps are equal. Check that the Channel label starts at the left window margin and the list reaches the right window margin. Close the list and verify the selection stays visible. Check that the leaf is centered vertically beside the table. On displays with at least 256 colors, expect dark green for newer offers and dark red for older offers. On 16-color displays, expect green and red. Switch to `Beta`. Confirm that both server tags are green and Download & Install is the default button. Switch back to `Release` and verify that the normal text color returns and Exit is the default again. On displays with fewer than 16 colors or only gray levels, check for bold tags for both directions.
3. For a PC/GEOS-only test, start with GEOS1 and BBX2. Check `Beta`. Only GEOS2 must be green. Use Download & Install and confirm that the only ZIP request is for GEOS2. Check SETUP.BAT and UPDATE.TXT. After a full restart, confirm that GFS.INI points to GEOS2 and GSetup removed UPDATE.TXT. Repeat with GEOS2 and BBX1. Only BBX2 must be green and only its ZIP must download. Repeat with GEOS1 and BBX1 and verify that both ZIPs download. Check the active Basebox directory in the launcher log or DOS `BASEBOX_RELEASE_TAG`. Read `PATCHED.TXT` in the active version trees to verify which fixture is running. Switch back to `Release` and confirm that the updater offers GEOS1 and BBX1 in red. Restart Ensemble with `Release` still selected. Confirm that the updater opens only after it finds an available update and that it installs nothing automatically.
4. Repeat with a corrupt copy of the `GEOS2` ZIP or stop the server during the download. Confirm that the updater reports the failure and leaves the previous startup scripts usable. For a wrong-language test, serve the DE ZIP in response to an EN request and confirm that the updater rejects it before replacing the startup files.
5. Check that the progress bar is hidden during an offer check. Start a combined update. Verify that the selected channel stays visible and the list is disabled until the operation ends. Confirm that the action and component appear above the bar and both version columns stay unchanged. After success, check that the status line and bar disappear and the window returns to its original size. With known download sizes, the bar must advance during each download and during extraction of GFS.IMG. Both downloads must finish before preparation starts at the midpoint. With an unknown download size, check that the bar cycles within the current download phase. Verify that only successful marker publication fills the bar. After a failure, check that the bar disappears, the error stays visible and the next attempt starts at zero.
6. Cancel during the first download and repeat during the second. Verify that both temporary ZIPs are gone and that no version directory, startup script, recovery record or update marker changed. Check that the progress bar and action disappear, the window shrinks and Download & Install is available again. Retry and confirm that the first download starts at zero.
7. During preparation, confirm that Download & Install is disabled and Cancel is absent. During both download and preparation, check that Exit is disabled and closing the window has no effect. Verify that Exit works again after cancellation, failure or completion.
