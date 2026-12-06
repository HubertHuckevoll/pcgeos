# Ensemble Update implementation plan

Draft for review.

## 1. Overview

Ensemble Update is an online updater for PC/GEOS Ensemble. It checks for available versions of PC/GEOS and, when present, Basebox. The user can download and install updates for one or both components. The selected versions take effect the next time Ensemble starts. Pulse Check runs the update check automatically at startup.

## 2. Build system and packaging

- In `Tools/build/product/bbxensem/Scripts/buildbbx.pl`, read `GEOS_RELEASE_TAG` before calling `gbuild`. Use `NO-TAG` and issue a warning if the value is missing or invalid. Map the effective build language to `EN` or `DE`. Take the effective target platform from the build configuration. The allowed platform values are `rm16`, `pm16`, and `pm32`. Pass all three values to the `NET.INI` template and write `versionTag`, `languageTag`, and `platform` under `[system]` in `BOOT/NET.INI`. The INI `versionTag` must match the release tag for that package on the server. Keep the existing `versionTag` build parameter as the DOS 8.3 directory name. Use distinct DOS directory names for packages that must be installable side by side.
- Add `ensupd.geo` and `plschk.geo` (see below) to the NC Ensemble image. Register Pulse Check in the existing merged `execOnStartup` list. Keep the geodes buildable in EC and NC.
- For the initial combined Ensemble package, use `BASEBOX_RELEASE_TAG` in `pcgeos-packaging/pack-ensemble.sh` to name the installed Basebox directory and set the launcher default. The tag must be valid as one directory name and as a DOS environment value. Use `BASEBOX/NO-TAG/` with a warning if the value is missing or invalid. Keep `ENSEMBLE/VERSION.TXT` for human-readable version information.
- In `ensemble-run.sh` and `ensemble-run.cmd`, keep the host `BASEBOX_BUILD` override ahead of the default. Select the executable in `binmac` for macOS, `binl64` for Linux, `binrpi64` for Raspberry Pi, or `binnt64` for Windows. Derive the tag from the selected executable’s version directory. For example, `BASEBOX/beta-2.2/binl64/basebox` gives `beta-2.2`. Set the DOS `BASEBOX_RELEASE_TAG` before `LOADER.EXE`. Pass `NO-TAG` as-is so the updater identifies the session as Basebox. Leave the variable unset for legacy names such as `BLD285`. On Unix, ensure the installed shell launcher and Basebox binary are executable before launch.

## 3. GEOS applications

### Startup and local versions

- Implement both geodes in GOC. Pulse Check starts Ensemble Update with an automatic-check flag in `ALB_extraData` and exits. Keep the update logic, network access, and UI in Ensemble Update. It stays hidden during the automatic check, opens when it confirms at least one selectable version, and exits silently otherwise. Manual launch opens the UI immediately. Show the component and the reason for each manual check error.
- `GFS.INI` adds the active package’s `NET.INI` to the INI chain. Read the effective `versionTag`, `languageTag`, and `platform` from `[system]` with the normal GEOS INI API, for example `InitFileReadStringBuffer`.
- Read `BASEBOX_RELEASE_TAG` with `SysGetDosEnvironment`. Its presence identifies a Basebox session. An invalid value makes the Basebox version unknown. If the variable is absent, skip startup checks. On manual launch, show only PC/GEOS and report that online updates are unavailable in that session.

### Update API and version comparison

- For example, query `https://service.bluewaysw.de/pcgeos/update/latest?channel=stable&language=DE&platform=pm32` for PC/GEOS NC and `https://service.bluewaysw.de/pcgeos-basebox/update/latest?channel=stable` for Basebox. Send the selected channel in both requests. The server offers the end-user approved version on `stable`, the latest published beta on `beta`, and the last successful nightly build on `nightly`.
- For PC/GEOS, send the valid local `languageTag` as `language`. The server accepts `EN` and `DE` and returns English package metadata if `language` is absent.
- Read `channel`, `versionTag`, `url`, and `hash` from both JSON responses. `versionTag` is the release tag of the offered component. In the Basebox response, `versionTag` is the `BASEBOX_RELEASE_TAG` of the offered build. Compare it with the running build’s `BASEBOX_RELEASE_TAG` from the DOS environment. The `url` field gives the ZIP download URL. Leave the archive checksum in `hash` unused.
- For PC/GEOS only, send the active `platform` in the update check and use the same value in the archive download URL. The PC/GEOS JSON response includes `platform`. Accept a PC/GEOS offer only if its platform matches the requested value. If the active platform is missing or invalid, skip the PC/GEOS check and check Basebox independently.
- PC/GEOS and Basebox release tags use DOS 8.3 names. Display the active and server tags with their original spelling. Compare valid release tags for equality. Enable selection only if the tags differ and Ensemble Update can update the component. This includes older versions. Display missing or invalid tags as unknown. Display `NO-TAG` as **Build ohne Release-Tag** and treat it as unknown in the comparison.

### User interface

- Put the **Channel** list with `stable`, `beta`, and `nightly` directly above the version table. Default to `stable` on first start. Save one channel for both endpoints and use it for automatic and manual checks. Clear all checkboxes, check the new channel, and show its server results when the user changes the channel.
- Show one PC/GEOS row and add a Basebox row only in a Basebox session. Use **Local** and **Server** for the tags and **Update?** for a checkbox that starts clear in each row.
- Put **Check**, **Download & Install**, and **Exit** in the ReplyBar in that order. **Check** checks the selected channel. **Download & Install** downloads and prepares the selected packages in one operation. Keep it disabled until the user selects a package. **Exit** closes Ensemble Update.
- During download and installation, disable the channel list, the checkboxes, **Check**, and **Download & Install**. Show progress and identify the component and reason if a step fails. Keep network and file work off the UI thread.

### Download, installation, and activation

- Reuse the GEOS HTTP URL driver and `minizip`. HTTPS will be provided by Basebox for PM32 builds. For PM16 (DOS 16 bit protected mode) builds, HTTPS will be available natively. DOS RM16 builds (real mode 16 bit) will be unsupported by Ensemble Update as they do not offer modern https.
- Use bounded buffers and stream ZIP files to temporary storage. Check ZIP integrity, paths, and package contents before activation. Reject unsafe paths, conflicting entries, and unsupported archive entries. Require `versionTag`, `languageTag`, and `platform` in the candidate PC/GEOS `BOOT/NET.INI` to match the offered release tag, the valid local language, and the active platform.
- Use separate PC/GEOS and Basebox ZIPs. The PC/GEOS ZIP contains the version under `ENSEMBLE/FREEGEOS/<versionTag>/` and `ENSEMBLE/SETUP.BAT` for that version. The build parameter `versionTag` supplies the directory name. The Basebox ZIP contains the version under `ENSEMBLE/BASEBOX/<versionTag>/` and supplies `ENSEMBLE/BASEBOX/ensemble-run.sh` and `ENSEMBLE/BASEBOX/ensemble-run.cmd` with `BASEBOX_BUILD` set to that version by default. Use the same Basebox ZIP for both languages.
- Resolve the physical Ensemble root with `FileConstructFullPath` and explicit `SP_TOP`. It uses the loader’s local top-level path. Remove the outer `ENSEMBLE/` level from the archive paths. Extract the complete downloaded version tree. Keep the PC/GEOS directory name from the ZIP. Use the `versionTag` from the Basebox update response as the installed Basebox directory name. Keep the relative paths within each version tree and reject paths that leave its destination. Use temporary ZIP files only for the current operation.
- Allow one preparation per installation. Preserve existing versions, user files, and settings. Reuse an existing version directory only after verifying that its contents match the selected package. Once all selected packages pass validation and extraction, replace each selected component’s startup scripts directly with the copies supplied in its ZIP. Publish `UPDATE.TXT` in the Ensemble root after the replacements succeed. If a replacement or marker creation fails, restore any startup scripts already replaced and leave the installation ready to retry.
- Tell the user to exit Ensemble and reopen it through the host launcher. The internal GEOS restart calls the loader directly and skips activation.
- On full restart, the host launcher starts Basebox with the installed scripts. `SETUP.BAT` runs GSetup in DOS. When `UPDATE.TXT` exists on an existing installation, GSetup runs the activation phase, copies the startup files, writes `GFS.INI`, and removes the marker after success. A Basebox-only update also triggers this step for the current PC/GEOS version.

## 4. Verification

- Use a staging HTTPS server with the production API paths and JSON fields. Provide a base URL override in test builds so the updater can check and download from staging. Use a certificate that the test client trusts.
- Build two fixture versions from the unchanged binaries in [PC/GEOS 6.0-beta1](https://github.com/bluewaysw/pcgeos/releases/tag/6.0-beta1) and [Basebox 2.2-beta1](https://github.com/bluewaysw/pcgeos-basebox/releases/tag/2.2-beta1). Only change the version directories, the PC/GEOS INI metadata, and the startup scripts that select those directories. Add `PATCHED.TXT` inside each version directory to identify its source release and test tag. Use `GEOS1` and `BBX1` on `stable` and `GEOS2` and `BBX2` on `beta`. Follow the [staging and fixture setup](test.md) for the ZIP layouts and test sequence.
- Build the changed geodes with `aihelp.py` and inspect generated EN and DE packages. Check that `NET.INI` writes all three keys under `[system]`. Check the startup entry, the independent ZIP layouts, and the `NO-TAG` fallback.
- Test current and different tags, downgrade selection, missing or invalid tags, channel changes, manual and automatic startup, and the host override. Verify that Ensemble Update makes no network request if `BASEBOX_RELEASE_TAG` is absent.
- Test `rm16`, `pm16`, and `pm32` in the PC/GEOS check and archive download URLs. Verify that the updater skips the PC/GEOS check if the local platform is missing or invalid. Reject a PC/GEOS response or archive for a different platform. Verify that Basebox checks and downloads work without a `platform` parameter or response field.
- On disposable release targets, exercise PC/GEOS-only, Basebox-only, and combined updates. Check invalid TLS, interrupted downloads, corrupt ZIPs, wrong package language, directory collisions, and startup script replacement failures. Confirm that the host launcher starts the new Basebox binary from the directory named by its release tag, with execute permission on Unix. Confirm that GSetup clears `UPDATE.TXT` after successful activation.
