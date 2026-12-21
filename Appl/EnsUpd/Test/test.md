# Ensemble Update staging tests

## Local staging on Linux x86-64

Use this procedure to create an independent test installation on each machine. It includes a local HTTPS server and all three channels.

### Prepare the host

Use the following checkouts.

- [pcgeos](https://github.com/HubertHuckevoll/pcgeos) in ~/pcgeos. Use the revision that contains this document and the matching Test directory.
- [pcgeos-packaging](https://github.com/HubertHuckevoll/pcgeos-packaging) in ~/pcgeos-packaging. Use the packager that checks versioned Basebox launchers. Keep pack-ensemble.sh, pack-ensemble.conf and templ together. The script locates this repository next to pcgeos.
- [pcgeos-tools](https://github.com/HubertHuckevoll/pcgeos-tools) in ~/pcgeos-tools. The script uses this exact path for aihelp.py and creates the temp directory there.

Follow the [PC/GEOS build instructions](../../../README.md#how-to-build) and complete an NC build. Use the same shell with WATCOM, ROOT_DIR, LOCAL_ROOT and PATH set for the build. Both EC and NC builds of EnsUpd must work. The test installation uses the NC geode.

Install Bash, Git, Perl, Python 3 with SSL support at /usr/bin/python3, OpenSSL, curl, zip, unzip, find, awk and sed. Use a systemd user session with systemd-run and systemctl. Keep TCP port 8444 free on 127.0.0.1. Use a file system that permits execution of the Basebox binary under your home directory.

Check the environment before setup.

```sh
cd ~/pcgeos
command -v pmake wcc wcl goc glue perl python3 openssl curl zip unzip find awk sed systemd-run systemctl
systemctl --user show-environment >/dev/null
~/pcgeos-tools/aihelp.py build Appl/EnsUpd
```

### Create the installation

Copy the current maintainer archive, `Ensemble-Basebox-Launchers.zip`, to `$HOME/Downloads` on the test machine. Use the revision that starts DOS in `C:\ENSEMBLE`. You do not need a Basebox source checkout.

The commands below download the [Basebox 2.2-beta1 binaries](https://github.com/bluewaysw/pcgeos-basebox/releases/download/2.2-beta1/pcgeos-basebox.zip) and add the launchers. Keep the original ZIP separate because the packaging script writes a new `pcgeos-basebox.zip` in its working directory.

```sh
(
    set -eu
    work=$(mktemp -d "$HOME/pcgeos-tools/Basebox.XXXXXXXX")
    echo "Work directory: $work"
    cd "$work"
    unzip -q "$HOME/Downloads/Ensemble-Basebox-Launchers.zip" -d Launchers
    curl -fsSL -o Binaries.zip https://github.com/bluewaysw/pcgeos-basebox/releases/download/2.2-beta1/pcgeos-basebox.zip
    unzip -q Binaries.zip
    grep -Fx 'cd \ENSEMBLE' Launchers/Ensemble/basebox.launch.templ.conf
    sh Launchers/create-ensemble-zip.sh 202BETA1 ENSEMBLE/BASEBOX/202BETA1
    cd "$HOME/pcgeos"
    python3 Appl/EnsUpd/Test/stage.py --basebox-zip "$work/pcgeos-basebox.zip"
)
```

If the `grep` check fails, get the corrected maintainer archive. After setup succeeds, you can remove the work directory printed above.

The script verifies the PC/GEOS ZIPs and Linux Basebox executable against the SHA-256 digests in stage.py. It uses matching files from ~/Downloads or downloads the PC/GEOS 6.0-beta1 English and German NC archives from GitHub. It builds GSetup and generates the copy scripts from the product sources. It creates a separate build of Ensemble Update, eight packages and a disposable English installation in ~/EnsUpdStartup. It does not start PC/GEOS. The channel tags simulate different releases. All three channels use the same source binaries for each language.

The Linux x86-64 Basebox test copies retain the public roots and include the local test CA. The host trust store stays unchanged. Do not distribute these fixtures. The CA private key is deleted after signing. The server key is in ~/.local/share/EnsUpdStartup, outside the mounted directory. The certificate is valid for one year.

### Start and test

Start the disposable installation with this command on each full launch.

```sh
~/EnsUpdStartup/start.sh
```

The script checks https://localhost:8444 and starts the ensupd-startup user service if necessary. It then calls the outer launcher. Initial setup runs without UPDATE.BAT. Wait for the file copies to finish. Keep the folder name ENSEMBLE. Basebox mounts its parent as drive C, so DOS can access other files in that parent directory. Open Ensemble Update in WORLD.

- Start with Release. Confirm that both columns show 600 in normal text and installation is disabled. The initial Basebox directory is 202.
- Select Beta. Confirm that 600BETA1 is green. Install and exit Ensemble completely. Restart with the same command. Verify that only the PC/GEOS ZIP was requested and both Basebox launchers are unchanged.
- Select Latest. Confirm that BLD1765 is green. Install and restart. Check that the server logged both ZIPs and that the launcher selects BLD573.
- Return to Release. Confirm that 600 is green. Install and restart. Check that both components return to their initial versions.
- After each restart, automatic startup must stay silent on the installed channel. Open EnsUpd manually to verify both tags. Check that the leaf is centered, the channel list spans the window and no Basebox row is visible.

Use these commands to operate the service separately.

```sh
~/EnsUpdStartup/start.sh --server-only
tail -f ~/EnsUpdStartup/Server/requests.log
~/EnsUpdStartup/start.sh --stop
```

### Rebuild only Ensemble Update

Close Ensemble Update after any active operation finishes. Leave it closed until the command completes. Basebox and the test server can stay running. Run this command from ~/pcgeos.

```sh
python3 Appl/EnsUpd/Test/stage.py --rebuild
```

The command builds both variants with https://localhost:8444 and replaces only ~/EnsUpdStartup/ENSEMBLE/WORLD/ENSUPD.GEO. It preserves the packages, certificates, installed versions, settings and server scripts. Open Ensemble Update again in WORLD. The normal build uses the production service. Do not copy that geode into the test installation.

### Troubleshooting and reset

- After the first start, check ~/EnsUpdStartup/ENSEMBLE/BASEBOX/basebox.launch.conf. It must contain `mount c .. -t dir` and `cd \ENSEMBLE`. In GEOS, WORLD must open at `C:\ENSEMBLE\WORLD`.
- If desktop icons are missing after a change to the mount, saved paths can be obsolete. Exit GEOS and Basebox. In the disposable installation only, move ISDESK00.000 and UI_STATE.000 from ENSEMBLE/PRIVDATA/STATE to a backup directory outside the installation if present. Restart with start.sh. This resets the saved desktop and window state.
- If setup fails during the build, repeat the environment checks. Check that Installed/Appl/EnsUpd contains Makefile and dependencies.mk and that ~/pcgeos-tools/aihelp.py is executable.
- If the service fails, check `systemctl --user status ensupd-startup.service`, ~/EnsUpdStartup/Server/requests.log and `ss -ltnp 'sport = :8444'`. Resolve any port conflict before you retry with --server-only.
- If HTTPS fails, check the system clock and run `openssl verify -CAfile ~/EnsUpdStartup/Server/ca.pem -verify_hostname localhost ~/EnsUpdStartup/Server/localhost.pem`. Keep the server certificate, key and Basebox fixtures from the same setup. If they differ or the certificate expired, create a fresh installation.
- If --rebuild reports an open geode, close Ensemble Update. If the file stays open, exit the disposable Ensemble session and retry.
- For a fresh baseline or after an incomplete setup, exit Ensemble and stop the test service with ~/EnsUpdStartup/start.sh --stop if the script exists. Move both ~/EnsUpdStartup and ~/.local/share/EnsUpdStartup to unused backup names if present. Run the initial setup again. It refuses to overwrite either directory.

## Additional checks

- Check the server log for one offer request per check. The launcher also makes a separate Release request to check server availability. Repeat with DE and check the German PC/GEOS ZIP and the same Basebox ZIP.
- In a disposable test copy, change only the offered Basebox tag. An equal PC/GEOS tag must keep installation disabled. Test an unknown local Basebox tag with a different PC/GEOS tag. Both packages must be selected.
- Supply a different PC/GEOS tag with an incompatible language, missing platform or absent required Basebox URL. Automatic startup must open the window, show the different tag and disable installation. Check that the error wraps. Return to a valid offer and verify that the window returns to its initial size.
- Check a failed connection, duplicate fields and invalid JSON. A response without a usable tag must not open the window automatically. Manual launch must still work during an automatic check.
- Cancel each download in turn. Check that no temporary ZIPs or pending markers remain. Repeat with a damaged ZIP, a wrong directory, an incorrect NET.INI tag and a missing inner launcher. Reject a combined ZIP. Verify that no failure publishes UPDATE.BAT.
- In the disposable installation, put a partial file in PRIVDATA\ENSUPD\BOOT. Start an update. Verify that EnsUpd removes the partial tree before the download and moves each complete package to its version directory. A closed PRIVDATA\ENSUPD.LCK file must allow a retry.
- Check all six transitions between Release, Beta and Latest. Preserve a user document, GEOS.INI and basebox.conf. Check manual FREEGEOS\\600\\GSETUP ACTIVATE and restart. Without GFS.INI, several valid distributions must stop startup.
- Check ensemble.sh and ensemble.cmd separately. Move a test copy to a path with spaces. A PC/GEOS-only update must use the saved tag. A combined update must use the tag from UPDATE.BAT. Check duplicate directives, invalid tags and missing binaries.
- Run UPDATE.BAT directly without ENSUPD. It must do nothing. Start a combined request without its required DOS tag. The request must remain. Interrupt activation after GFS.INI changes and retry. Confirm that VERSION.TXT contains one Basebox line and that the source payload stays unchanged.
