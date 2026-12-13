# Goal
Correct the color for the three EnsUpdTest fixtures.
Show older available tags in dark red and newer tags in dark green.

# Plan
Comparison, display, documentation, tests, builds and staging are complete.

# Progress
CompareTags compares numeric fields and release stages. ServerTag selects
the color. The 16-color and monochrome displays use standard colors and bold.

# Decisions
Keep installation eligibility separate. Use normal text for unknown order or equality.

# Validation
Watcom tests passed for all 18 staging pairs and the regular comparison. Regular and staging EC and NC builds linked with
the existing fixed memory warning. Updated EnsUpdTest. GEOS stayed stopped.

# Open issues
The service supplies no release sequence. Tags with unrelated prefixes
have no known order outside the staging fixtures.

# Current state
Completed. EnsUpdTest uses the fixture sequence only for tag comparison.

# Next steps
None. Visual checks are in test.md.
