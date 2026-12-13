# Goal
Place the leaf to the left of the version table. Center it vertically.
Add eight leaf monikers per appicon.md. Keep the text and leave GEOS stopped.

# Plan
Source inspection, conversion, layout, builds and staging are complete.

# Progress
Added the editable PCX, conversion commands, token.goh, and a movable resource.
Updated both build dependencies. Verified send ensupd and the final c in swat.rc.
The staging script links Art. Replaced only the NC geode in EnsUpdTest.

# Decisions
Use leaf1 for files and leaf2 for tools. Use HGC resolution for shared mono.

# Validation
Both conversion stages reproduced the files byte for byte. Tests/icons.py
checked the metadata, lengths, rows, masks and pixels. Reviewed the previews.
Verified the staging URL and all eight bitmap payloads in the installed test geode.
EC and NC linked. Glue warned about the 1376-byte fixed dgroup. The separate
moniker resource is movable. No runtime test was requested.

# Open issues
CGA loses fine detail. Mono EGA displays the HGC graphic slightly shorter.

# Current state
Completed. VersionRow holds the leaf and table. Both local and staging builds linked. Leave this checkpoint out of the commit.

# Next steps
None. The staged geode has the local test URL. GEOS stayed stopped.
