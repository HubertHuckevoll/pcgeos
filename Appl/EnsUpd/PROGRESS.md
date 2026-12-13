# Goal
Add space around the controls and between groups without changing alignment.
Replace the menu with a visible channel selector above the version table.
Use the full window width for the selector. Center the leaf beside the table. Keep progress and status separate.

# Plan
Layout, builds and staging complete.

# Progress
The Channel row and its drop-down list both request the available width.

# Decisions
Reuse the channel identifiers, selection handler and saved preference.

# Validation
Regular and staging EC and NC builds linked with the existing fixed memory warning. Updated EnsUpdTest after the app closed. Verified the test URL.

# Open issues
Visual inspection requires a running system.

# Current state
ChannelRow spans Main above the leaf and table. Staging is complete. The window has 4 extra pixels on each side and the button row has 2. Neither has extra bottom padding.

# Next steps
See test.md for visual checks.
