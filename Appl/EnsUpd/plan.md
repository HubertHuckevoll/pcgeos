# Ensemble Update implementation plan

Draft for review.

## 1. Release scope

- In the first release, update PC/GEOS NC and Basebox independently from a PC/GEOS session running under Basebox. Ship the updater, startup checker, and compatible launchers together in an initial Ensemble package.
- In the second release, add PC/GEOS updates under DOS and DOSEMU. Reuse the version check, UI, and installer. Add HTTPS over native GEOS sockets and handle the pending `SETUP.BAT` in the DOS startup path.
- Accept the API’s `hash` field and leave it unused in the first release. Use authenticated HTTPS for metadata and ZIP downloads. Check ZIP integrity, paths, and package contents before activation.

## 2. Build system and packaging

- In `buildbbx.pl`, read `GEOS_RELEASE_TAG` before calling `gbuild`. Use `NO-TAG` and issue a warning if the value is missing or invalid. Map the effective build language to `EN` or `DE`. Pass both values to the `NET.INI` template and write `[pcgeosBuild] versionTag` and `languageTag` in `BOOT/NET.INI`. Keep the existing `versionTag` build parameter as the DOS 8.3 directory name. Use distinct DOS directory names for packages that must be installable side by side.
- Add `ensupd.geo` and `plschk.geo` to the NC Ensemble image. Register Pulse Check in the existing merged `execOnStartup` list. Keep the geodes buildable in EC and NC.
- In `pcgeos-packaging`, stage Basebox under `BASEBOX/<release-tag>/` using `BASEBOX_RELEASE_TAG` from the build environment. Use `BASEBOX/NO-TAG/` with a warning if the value is missing or invalid. Use the same tagged directory in the Basebox update ZIP. Keep the PC/GEOS and Basebox update ZIPs independent.
- In both host launchers, derive the tag from the selected executable’s version directory after applying any host `BASEBOX_BUILD` override. Pass it to DOS before `LOADER.EXE`. Pass `NO-TAG` as-is and leave the variable unset for legacy names such as `BLD285`. On Unix, restore execute permission for the known Basebox binaries in a staged update before launch.

## 3. GEOS applications

- Implement both geodes in GOC. Pulse Check starts Ensemble Update with an automatic-check flag in `ALB_extraData` and exits. Ensemble Update stays hidden during that check and opens only when it confirms at least one selectable version. Manual launch opens the UI immediately. In the first release, a session without `BASEBOX_RELEASE_TAG` shows only PC/GEOS on manual launch, reports that updates are unavailable in that session, and skips startup checks.
- Read local PC/GEOS values through the normal GEOS INI API. Read the Basebox tag with `SysGetDosEnvironment`. Treat a present but invalid value as an unknown Basebox version. Use the two endpoints in [spec.md](spec.md). Send `channel` to both and send the valid local `languageTag` to the PC/GEOS endpoint. Compare the original tags for equality. Enable selection only for valid, different tags, including older versions.
- Put the persistent `stable`, `beta`, `nightly` list above the version table. Default to `stable`. Clear the selection and run a new check on channel changes. Show **Lokal**, **Server**, and **Update?** for each available component. Put **Check**, **Download & Install**, and **Exit** in the ReplyBar in that order. Show progress and errors per component and keep network and file work off the UI thread.
- Reuse the GEOS HTTP URL driver and `minizip`. Before enabling installs, verify that the supported Basebox build rejects invalid certificates and incorrect hostnames, including on redirects. Use bounded buffers and stream ZIP files to temporary storage. Reject unsafe paths, conflicting entries, and unsupported archive entries. Require the candidate PC/GEOS `BOOT/NET.INI` to match both the offered release tag and the valid local language.
- Resolve the physical Ensemble root through explicit `SP_TOP`. Allow one preparation per installation. Extract only the selected version trees and preserve existing versions and user files. Reuse an existing version directory only after verifying that its contents match the selected package. Stage the PC/GEOS bootstrap as `SETUP.NEW` and any Basebox launcher changes as `.update` files. Publish `UPDATE.TXT` only after all selected packages are ready. A preparation failure leaves the existing startup files usable and creates no marker.
- On full restart, the host launchers promote the pending files before starting Basebox. Make promotion safe to retry if interrupted. Let the existing GSetup flow activate PC/GEOS and remove the marker after success. Tell the user to exit Ensemble and reopen it through the host launcher.

## 4. Verification

- Build the changed geodes with `aihelp.py` and inspect generated EN and DE NC packages. Check `NET.INI`, the startup entry, the independent ZIP layouts, and the `NO-TAG` fallback.
- Test current and different tags, downgrade selection, missing or invalid tags, channel changes, manual and automatic startup, and the host override. Verify that a DOS session without the Basebox variable makes no network request in the first release.
- On disposable release targets, exercise PC/GEOS-only, Basebox-only, and combined updates. Check invalid TLS, interrupted downloads, corrupt ZIPs, wrong package language, directory collisions, and interrupted promotion. Confirm that Unix launches the new binary from its full tag directory and that GSetup clears `UPDATE.TXT` after successful activation.
