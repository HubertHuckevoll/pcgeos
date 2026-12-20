# Ensemble Update staging tests

## Local staging on Linux x86-64

Use this procedure to create an independent test installation on each machine. It includes a local HTTPS server and all three channels.

### Prepare the host

Use the following checkouts.

- [pcgeos](https://github.com/HubertHuckevoll/pcgeos) in ~/pcgeos. Use the revision that contains this document and the matching Test directory.
- [pcgeos-packaging](https://github.com/HubertHuckevoll/pcgeos-packaging) in ~/pcgeos-packaging. Use the version that preserves the Basebox archive directory and accepts recovery masks 1 and 3. Keep pack-ensemble.sh, pack-ensemble.conf and templ together. The script locates this repository next to pcgeos.
- [pcgeos-tools](https://github.com/HubertHuckevoll/pcgeos-tools) in ~/pcgeos-tools. The script uses this exact path for aihelp.py and creates the temp directory there.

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

The script verifies the release ZIPs against the SHA-256 digests in stage.py. It uses matching files from ~/Downloads or downloads the PC/GEOS 6.0-beta1 English and German NC archives and Basebox 2.2-beta1 from GitHub. It creates a separate build of Ensemble Update, eight packages and a disposable English installation in ~/EnsUpdTest. It does not start PC/GEOS.

The Linux x86-64 Basebox test copies retain the public roots and include the local test CA. The host trust store stays unchanged. Do not distribute these fixtures. The CA private key is deleted after signing. The server key is in ~/.local/share/EnsUpdTest, outside the mounted directory. The certificate is valid for one year.

### Start and test

Start the disposable installation with this command on each full launch.

```sh
~/EnsUpdTest/start.sh
```

The script checks https://localhost:8443 and starts the ensupd-staging user service if necessary. It clears the Basebox override and calls the outer launcher. Initial setup consumes UPDATE.TXT. Open Ensemble Update in WORLD.

- Start with Release. Confirm that both columns show 600 in normal text and installation is disabled. The initial Basebox directory is 202.
- Select Beta. Confirm that 600BETA1 is green. Install and exit Ensemble completely. Restart with the same command. Verify that only the PC/GEOS ZIP was requested and both Basebox launchers are unchanged.
- Select Latest. Confirm that BLD1765 is green. Install and restart. Check that the server logged both ZIPs and that the launcher selects BLD573.
- Return to Release. Confirm that 600 is green. Install and restart. Check that both components return to their initial versions.
- After each restart, automatic startup must stay silent on the installed channel. Open EnsUpd manually to verify both tags. Check that the leaf is centered, the channel list spans the window and no Basebox row is visible.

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

## Additional checks

- From Appl/EnsUpd/Test, run wcl386 -bt=linux -i="$WATCOM/lh" -q contract.c and then ./contract. Remove the generated executable and object file after the test. From the repository root, run perl Tools/build/product/bbxensem/Tests/version.pl.
- Check the server log for one offer request per check. The launcher also makes a separate Release request to check server availability. Repeat with DE and check the German PC/GEOS ZIP and the same Basebox ZIP.
- In a disposable test copy, change only the offered Basebox tag. An equal PC/GEOS tag must keep installation disabled. Test an unknown local Basebox tag with a different PC/GEOS tag. Both packages must be selected.
- Supply a different PC/GEOS tag with an incompatible language, missing platform or absent required Basebox URL. Automatic startup must open the window, show the different tag and disable installation. Check that the error wraps. Return to a valid offer and verify that the window returns to its initial size.
- Check a failed connection, duplicate fields and invalid JSON. A response without a usable tag must not open the window automatically. Manual launch must still work during an automatic check.
- Cancel each download in turn. Check that no temporary ZIPs or pending markers remain. Repeat with a damaged ZIP, a wrong directory, an incorrect NET.INI tag and a launcher that selects the wrong directory. No failed operation may publish UPDATE.TXT.
- Test recovery in a disposable copy with masks 1 and 3. Without UPDATE.TXT, restore the selected scripts. With UPDATE.TXT, keep the new scripts. Reject mask 2. Verify that failed restoration preserves the backups and stops startup.
