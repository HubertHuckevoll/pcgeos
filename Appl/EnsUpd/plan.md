# Ensemble Update

## Distribution tags

One PC/GEOS package specifies its Basebox dependency. Each package has its own versionTag. Compare tags for equality only. The service must publish a new PC/GEOS tag when the Basebox dependency changes.

- Use the resolved versionTag from the FreeGEOS build for the DOS directory. Write its uppercase form to [system] versionTag in BOOT/NET.INI. Keep the BLD prefix. Store languageTag and platform in the same section.
- The packager uses the validated directory name from the Basebox archive. The launcher passes the selected directory name to DOS as BASEBOX_RELEASE_TAG. The host BASEBOX_BUILD override has priority over the launcher default.
- Identify Basebox through HostIfDetect. Treat an absent or invalid local tag as unknown. Do not infer the tag from VERSION.TXT or the release URL.

## Offer

Make one HTTPS request to https://service.bluewaysw.de/pcgeos/update/latest per check. Send the selected channel (release, beta or latest), platform, language if known and the local PC/GEOS versionTag if known. The default language is English.

The response is a flat JSON object. Read versionTag, language, platform and url for PC/GEOS. Read versionTagBasebox and urlBasebox for Basebox. Skip the integer fields buildNo and buildNoBasebox without converting them. Neither build number affects selection or display. Basebox has no language.

- If the PC/GEOS tag matches, stop. A different Basebox tag alone cannot start an update.
- If the PC/GEOS tag differs, select PC/GEOS. Include Basebox only if the session uses Basebox and the selected Basebox tag differs from the local tag.
- Require a valid dependency tag in Basebox and a valid HTTPS URL for each required package. Check the PC/GEOS platform and language before installation.
- The selection code can omit Basebox on native DOS. The current network and installation paths require PM32 in Basebox with HTTPS and HostFS.

## Display and startup

Show the channel selector above the leaf and two columns for the installed and available PC/GEOS tags. Use green for a different server tag, or bold on monochrome displays. Use normal text for an equal tag.

At automatic startup, keep the window hidden until a valid different PC/GEOS tag is available. If installation is blocked, show the tag and explain the problem. A manual launch opens the window immediately, including during an automatic check.

Show errors and progress below the versions. Wrap long messages and reset the window size when the status area closes. Disable installation until all required checks pass.

## Installation and recovery

- Verify the HostFS root, ENSUPD.VER and pending update markers. Download all selected packages before extraction. Check HTTPS redirects. Allow cancellation during download and remove temporary files on failure or cancellation.
- Check ZIP paths, sizes, CRCs and required files. Each version directory must match its offered tag. Check the PC/GEOS tag, language and platform in NET.INI and the directory in SETUP.BAT. Check both Basebox launchers if Basebox changes. Reuse an existing version only after checking its contents.
- Back up SETUP.BAT and, for a combined update, both Basebox launchers. Write ENSUPD.1 before replacing any startup file. Use 1 for PC/GEOS and 3 for both packages. Publish UPDATE.TXT last.
- On full restart, the outer launcher restores the selected backups if the recovery record exists without UPDATE.TXT. If both files exist, keep the new scripts. Clear the recovery record before DOS setup. Stop on recovery failure and preserve the backups.
- GSetup activates PC/GEOS and removes UPDATE.TXT after success. An internal GEOS restart skips host activation.

See test.md for setup and verification.
