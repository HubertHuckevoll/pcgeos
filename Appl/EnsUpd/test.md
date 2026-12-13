# Ensemble Update staging tests

## Local staging on Linux x86-64

Use the PC/GEOS build environment with a complete NC build, the sibling pcgeos-packaging and pcgeos-tools directories, OpenSSL, Python 3 and a systemd user session. From the repository root, run the setup once.

```sh
python3 Appl/EnsUpd/Test/stage.py
```

The script verifies the release ZIPs against the published SHA-256 digests. It uses matching files from ~/Downloads or downloads the releases. It creates a separate build of Ensemble Update, nine packages and a disposable installation in ~/EnsUpdTest. It does not start PC/GEOS.

The local test is an exception to the unchanged binary procedure below. Basebox 2.2-beta1 uses its own certificate bundle. Only the Linux x86-64 copies in the local fixtures receive a test bundle in place of the public roots. They trust only the generated test CA. The host trust store stays unchanged. Do not distribute these fixtures. The CA private key is deleted after signing. The server key is in ~/.local/share/EnsUpdTest, outside the mounted directory. The certificate is valid for one year.

Start the disposable installation with this command on each full launch.

```sh
~/EnsUpdTest/start.sh
```

The script checks the loopback HTTPS service and starts it if necessary. It clears the Basebox override and calls the outer launcher. Initial setup consumes UPDATE.TXT. Open Ensemble Update in WORLD. Select Channel > Beta. Verify that both server tags are green and use Download & Install. Exit Ensemble completely and run the same command again. Confirm GEOS2 and BBX2 in the Installed column. Select Release to test a downgrade. See section 3 for the full sequence.

Use these commands to operate the service separately.

```sh
~/EnsUpdTest/start.sh --server-only
tail -f ~/EnsUpdTest/Server/requests.log
~/EnsUpdTest/start.sh --stop
```

For a fresh baseline, exit Ensemble, stop the test service and move both ~/EnsUpdTest and ~/.local/share/EnsUpdTest aside before running the setup again. The script refuses to overwrite either directory.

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
2. Check `Release`. Confirm that both tags match, both server tags use the normal text color, Download & Install is disabled and Exit is the default button. Check that the first heading is blank, Installed and Available are underlined, and the row gaps are equal. Check that the Channel menu shows Release, Beta and Latest. Use dark green as the expected color on displays with at least 256 colors. Switch to `Beta`. Confirm that both server tags are green and Download & Install is the default button. Switch back to `Release` and verify that the normal text color returns and Exit is the default again. On displays with fewer than 16 colors or only gray levels, check for bold tags instead of green tags.
3. For a PC/GEOS-only test, start with GEOS1 and BBX2. Check `Beta`. Only GEOS2 must be green. Use Download & Install and confirm that the only ZIP request is for GEOS2. Check SETUP.BAT and UPDATE.TXT. After a full restart, confirm that GFS.INI points to GEOS2 and GSetup removed UPDATE.TXT. Repeat with GEOS2 and BBX1. Only BBX2 must be green and only its ZIP must download. Repeat with GEOS1 and BBX1 and verify that both ZIPs download. Check the active Basebox directory in the launcher log or DOS `BASEBOX_RELEASE_TAG`. Read `PATCHED.TXT` in the active version trees to verify which fixture is running. Switch back to `Release` and confirm that the updater offers the older versions. Restart Ensemble with `Release` still selected. Confirm that the updater opens only after it finds an available update and that it installs nothing automatically.
4. Repeat with a corrupt copy of the `GEOS2` ZIP or stop the server during the download. Confirm that the updater reports the failure and leaves the previous startup scripts usable. For a wrong-language test, serve the DE ZIP in response to an EN request and confirm that the updater rejects it before replacing the startup files.
5. Check that the progress bar is hidden during an offer check. Start a combined update. Confirm that the action and component appear above the bar and both version columns stay unchanged. After success, check that the status line and bar disappear and the window returns to its original size. With known download sizes, the bar must advance during each download and during extraction of GFS.IMG. Both downloads must finish before preparation starts at the midpoint. With an unknown download size, check that the bar cycles within the current download phase. Verify that only successful marker publication fills the bar. After a failure, check that the bar disappears, the error stays visible and the next attempt starts at zero.
6. Cancel during the first download and repeat during the second. Verify that both temporary ZIPs are gone and that no version directory, startup script, recovery record or update marker changed. Check that the progress bar and action disappear, the window shrinks and Download & Install is available again. Retry and confirm that the first download starts at zero.
7. During preparation, confirm that Download & Install is disabled and Cancel is absent. During both download and preparation, check that Exit is disabled and closing the window has no effect. Verify that Exit works again after cancellation, failure or completion.
