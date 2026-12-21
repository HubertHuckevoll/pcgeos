# EnsUpd standard paths

- Goal: Use SP_PRIVATE_DATA for staging and review other path handling. Retain recovery after interruption.
- Plan: Completed the path review, changes and host validation.
- Progress: Temporary downloads use SP_PRIVATE_DATA. LockStage maps the local private directory to the verified HostFS installation root. Cleanup precedes downloads. FileMove publishes each validated directory.
- Decisions: The installation probe uses SP_TOP. Keep the two version directories and launcher files on HostFS. ZIP names follow the packaging format.
- Validation: EC and NC built with the existing Glue fixed size warning. Watcom host checks passed for alternate names, drive root, links, path boundaries and length limits. Earlier simulated cleanup checks passed.
- Open issues: HostFS runtime behavior has not been tested.
- Current state: Completed. PC/GEOS stayed stopped.
- Next steps: Check recovery during the next Basebox integration test.
