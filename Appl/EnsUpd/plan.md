# Ensemble Update implementation plan

Draft for review.

## 1. Release scope

- In the first release, update PC/GEOS NC and Basebox independently from a PC/GEOS session running under Basebox. Prepare the selected versions for the next start. Use existing GEOS interfaces and activation mechanisms. Ship the updater, startup checker, and compatible launchers together in an initial Ensemble package.
- In the second release, add PC/GEOS updates under DOS and DOSEMU. Reuse the version check, UI, and installer. Add HTTPS over native GEOS sockets and handle the pending `SETUP.BAT` in the DOS startup path. In these sessions, show only PC/GEOS and query only its endpoint.
- Accept the API’s `hash` field and leave it unused in the first release. Use authenticated HTTPS for metadata and ZIP downloads. Check ZIP integrity, paths, and package contents before activation.

## 2. Build system and packaging

- In `Tools/build/product/bbxensem/Scripts/buildbbx.pl`, read `GEOS_RELEASE_TAG` before calling `gbuild`. Use `NO-TAG` and issue a warning if the value is missing or invalid. Map the effective build language to `EN` or `DE`. Pass both values to the `NET.INI` template and write `[pcgeosBuild] versionTag` and `languageTag` in `BOOT/NET.INI`. The INI `versionTag` must match the release tag for that package on the server. Keep the existing `versionTag` build parameter as the DOS 8.3 directory name. Use distinct DOS directory names for packages that must be installable side by side.
- Add `ensupd.geo` and `plschk.geo` to the NC Ensemble image. Register Pulse Check in the existing merged `execOnStartup` list. Keep the geodes buildable in EC and NC.
- Package PC/GEOS NC under `ENSEMBLE/FREEGEOS/<DOS-directory>/`. Include `GSETUP.EXE`, `GSETUP.BAT`, `GACT.BAT`, `GINST.BAT`, `BOOT/GFS.IMG`, `BOOT/NET.INI`, `SETUP/INSTALL/`, and `SETUP/ACTIVATE/`. Keep `ENSEMBLE/VERSION.TXT` for human-readable version information and keep Basebox release metadata outside the PC/GEOS activation package.
- In `pcgeos-packaging/pack-ensemble.sh`, stage Basebox under `ENSEMBLE/BASEBOX/<release-tag>/` using `BASEBOX_RELEASE_TAG` from the build environment. The full tag must be valid as one directory name and as a DOS environment value. Use `BASEBOX/NO-TAG/` with a warning if the value is missing or invalid. Use the same tagged directory in the Basebox update ZIP. Keep the PC/GEOS and Basebox update ZIPs independent. Use one Basebox ZIP for both languages.
- In `ensemble-run.sh` and `ensemble-run.cmd`, keep the host `BASEBOX_BUILD` override ahead of the default. Select the executable in `binmac` for macOS, `binl64` for Linux, `binrpi64` for Raspberry Pi, or `binnt64` for Windows. Derive the tag from the selected executable’s version directory. For example, `BASEBOX/beta-2.2/binl64/basebox` gives `beta-2.2`. Set the DOS `BASEBOX_RELEASE_TAG` before `LOADER.EXE`. Pass `NO-TAG` as-is so the updater identifies the session as Basebox. Leave the variable unset for legacy names such as `BLD285`. On Unix, restore execute permission for the known Basebox binaries in a staged update before launch.

## 3. GEOS applications

### Startup and local versions

- Implement both geodes in GOC. Pulse Check starts Ensemble Update with an automatic-check flag in `ALB_extraData` and exits. Keep the update logic, network access, and UI in Ensemble Update. It stays hidden during the automatic check, opens when it confirms at least one selectable version, and exits silently otherwise. Manual launch opens the UI immediately. Show the component and the reason for each manual check error.
- `GFS.INI` adds the active package’s `NET.INI` to the INI chain. Read the effective `[pcgeosBuild] versionTag` and `languageTag` with the normal GEOS INI API, for example `InitFileReadStringBuffer`.
- Read `BASEBOX_RELEASE_TAG` with `SysGetDosEnvironment`. Its presence identifies a Basebox session. An invalid value makes the Basebox version unknown. In the first release, a session without this variable shows only PC/GEOS on manual launch, reports that updates are unavailable in that session, and skips startup checks.

### Update API and version comparison

- For example, query `https://service.bluewaysw.de/pcgeos/update/latest?channel=stable&language=DE` for PC/GEOS NC and `https://service.bluewaysw.de/pcgeos-basebox/update/latest?channel=stable` for Basebox. Send the selected channel in both requests. The server offers the end-user approved version on `stable`, the latest published beta on `beta`, and the last successful nightly build on `nightly`.
- For PC/GEOS, send the valid local `languageTag` as `language`. The server accepts `EN` and `DE` and returns English package metadata if `language` is absent.
- Read `channel`, `versionTag`, `url`, and `hash` from the JSON response. `versionTag` is the release tag, `url` is the ZIP download URL, and `hash` is the archive checksum.
- Display the active and server tags with their original spelling. Compare valid release tags for equality. Enable selection only if the tags differ and Ensemble Update can update the component. This includes older versions. Display missing or invalid tags as unknown. Display `NO-TAG` as **Build ohne Release-Tag** and treat it as unknown in the comparison.

### User interface

- Put the **Kanal** list with `stable`, `beta`, and `nightly` directly above the version table. Default to `stable` on first start. Save one channel for both endpoints and use it for automatic and manual checks. Clear all checkboxes, check the new channel, and show its server results when the user changes the channel.
- Show one PC/GEOS row and add a Basebox row only in a Basebox session. Use **Lokal** and **Server** for the tags and **Update?** for a checkbox that starts clear in each row.
- Put **Check**, **Download & Install**, and **Exit** in the ReplyBar in that order. **Check** checks the selected channel. **Download & Install** downloads and prepares the selected packages in one operation. Keep it disabled until the user selects a package. **Exit** closes Ensemble Update.
- During download and installation, disable the channel list, the checkboxes, **Check**, and **Download & Install**. Show progress and identify the component and reason if a step fails. Keep network and file work off the UI thread.

### Download, installation, and activation

- Reuse the GEOS HTTP URL driver and `minizip`. Before enabling installs, verify that the supported Basebox build rejects invalid certificates and incorrect hostnames, including on redirects. Use bounded buffers and stream ZIP files to temporary storage. Reject unsafe paths, conflicting entries, and unsupported archive entries. Require the candidate PC/GEOS `BOOT/NET.INI` to match both the offered release tag and the valid local language.
- Resolve the physical Ensemble root with `FileConstructFullPath` and explicit `SP_TOP`. It uses the loader’s local top-level path. Remove the outer `ENSEMBLE/` level from the archive paths. Extract only the selected version trees under `FREEGEOS/` or `BASEBOX/` and reject paths that leave the target directory. For Basebox, use the full API `versionTag` as the directory name through the existing long-file-name support. Use temporary ZIP files only for the current operation.
- Allow one preparation per installation. Preserve existing versions, user files, and settings. Reuse an existing version directory only after verifying that its contents match the selected package. Stage a replacement `SETUP.BAT` as `SETUP.NEW` and point it to the new PC/GEOS version directory. For Basebox, stage `BASEBOX/ensemble-run.sh.update` and `BASEBOX/ensemble-run.cmd.update` with the new `BASEBOX_BUILD`. Publish `UPDATE.TXT` in the Ensemble root only after all selected packages are ready. A preparation failure leaves the existing startup files usable and creates no marker.
- On full restart, the host launchers promote the pending files before starting Basebox. Make promotion safe to retry if interrupted. `SETUP.BAT` then runs GSetup in DOS. When `UPDATE.TXT` exists on an existing installation, GSetup runs the activation phase, copies the startup files, writes `GFS.INI`, and removes the marker after success. A Basebox-only update also triggers this step for the current PC/GEOS version.
- Tell the user to exit Ensemble and reopen it through the host launcher when `BASEBOX_RELEASE_TAG` is present. For native DOS updates in the second release, tell the user to exit PC/GEOS, run `SETUP.BAT`, and start PC/GEOS again. The internal GEOS restart calls the loader directly and skips activation.

## 4. Verification

- Build the changed geodes with `aihelp.py` and inspect generated EN and DE NC packages. Check `NET.INI`, the startup entry, the independent ZIP layouts, and the `NO-TAG` fallback.
- Test current and different tags, downgrade selection, missing or invalid tags, channel changes, manual and automatic startup, and the host override. Verify that a DOS session without the Basebox variable makes no network request in the first release.
- On disposable release targets, exercise PC/GEOS-only, Basebox-only, and combined updates. Check invalid TLS, interrupted downloads, corrupt ZIPs, wrong package language, directory collisions, and interrupted promotion. Confirm that the host launcher starts the new Basebox binary from the directory with its full release tag, including execute permission on Unix. Confirm that GSetup clears `UPDATE.TXT` after successful activation.
