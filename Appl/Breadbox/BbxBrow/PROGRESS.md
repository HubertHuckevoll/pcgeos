# Merge master into BbxBrowPostNuggetsRefactor

## Goal

Merge current upstream master into the refactor branch. Keep the refactored
source layout and existing resource identities. Port the small progress code
resource and the block-spanning stream read fix. Keep PC/GEOS stopped.
The user approved the merge and asked to keep the work focused.

## Plan

- Done: Inspect histories and preview conflicts.
- Done: Merge upstream/master at 25716a1c760e7dd6e797d71edf3f3089529acee7.
- Done: Resolve all 28 conflicted paths and regenerate browser build metadata.
- Done: Port the progress resource split and MemStreamRead fix.
- Done: Run focused host checks and EC/NC builds; inspect resources and exports.
- Done: Create merge commit d3af6086c and remove this task's scratch files.

## Progress

The first parent is 51a05bedb267b2f56d37e578590ef6f648bd84e6.
The second parent is upstream master 25716a1c7. The fork's origin/master remains
at f0d0740df, one commit behind upstream. Source changes are staged.
PROGRESS.md is deliberately untracked and must stay out of the commit.

- Kept the refactored files and unconditional progress interfaces.
- Removed incoming legacy URLTEXT.goc, FRFETCH.goc, URLFRAME.goc and URLTEXTP.goc.
- Moved URLTextImageProgress.goc and MemStream.c to URLTextProgress_TEXT.
  Updated the matching Watcom -nt settings. Other code groups remain intact.
- Ported the MemStreamRead algorithm from 25716a1c7. Replaced legacy lvalue
  casts in the touched stream module with standard C pointer assignments.
- Matched the private Block prototype to its word-sized LPD_fileDone field;
  its assembler call layout is unchanged. This removes its compiler warning.
- Pinned the old resource order in bbxbrow.gp and appended the new resource.
  Export declaration order is unchanged.
- Applied master's YAGO parenthesis correction. Fixed one remaining old
  FRFETCH.goc path in the image-source test.
- Kept master's product configuration, branding changes, NET.INI settings,
  Graphvwr color dependency and ThumbDB protocol 2.0.
- Regenerated browser metadata with mkmf and pmake depend. Product dependency
  generation must be serial: parallel runs share temporary .cpp files.
  Restored AB/dependencies.mk to its original CRLF style after generation.
- Rebuilt and installed Glue with the branch's local-symbol/CodeView fixes.
  Its old installed binary failed the local-symbol test; the rebuilt one passes.
- Updated ~/swat.rc for bbxbrow, html4par and thumbdb, with c as the final line.

## Decisions

Use one merge commit. Keep the existing extracted modules and callback ABI.
Keep both callback and stream helpers in the small movable code resource.
Do not add another implementation file or restore removed build guards.

The full resource list and nosort are needed because regenerated object order
would otherwise change old resource IDs. Keep all original resource attributes.
Do not expand this merge into old DBCS support or general warning cleanup.

## Validation

Verified:

- Default BbxBrow EC and NC builds pass through aihelp.py.
- Html4Par EC and NC builds pass through aihelp.py.
- ThumbDB EC and NC builds report BUILD OK through aihelp.py.
- The Watcom host stream test fails with the old reader and passes with the
  ported reader. It checks block-crossing offsets, multi-block copies, a
  nonzero head, 64 KB position boundaries, tail bounds and balanced locks.
- Existing browser checks pass: stream wait, picture fallback, import threads,
  fit-to-window, cache lifetime and globe behavior.
- Html4Par image-source and SVG cancellation checks pass.
- Glue local-symbol/CodeView and protocol-stub checks pass.
- The browser startup TPD check passes for EC and NC.
- All 84 old browser resource IDs and flags are unchanged in EC and NC.
  New resource 84 has flags 0x0a72: ordinary movable, shared, read-only,
  discardable code. It is not fixed or preloaded.
- URLText_TEXT shrank from 16525 to 12955 bytes EC and from 10909 to 8609
  bytes NC. URLTextProgress_TEXT is 3520 bytes EC and 2278 bytes NC.
- Symbol output puts the callback and stream helpers in the new resource.
  Watcom disassembly uses far calls for the external helpers.
- Authored file line-ending styles are preserved. The intentional diff was
  inspected with --ignore-space-at-eol. Incoming master whitespace warnings
  remain unchanged; none were added to the authored browser changes.

Remaining diagnostics and limits:

- BbxBrow's final builds have existing empty-segment notes for BOOKCLAS_TEXT,
  BOOKMARK_TEXT and LOCALPAG_TEXT. EC still warns about large URLFrame_TEXT,
  URLText_TEXT, NAVCACHE_TEXT and FAVORITE_TEXT. EC/NC both warn about fixed
  size. These describe existing groups outside the small callback split.
- Html4Par has existing type/sign/const mismatch warnings, missing prototypes,
  unused parameters, an implicit-int declaration, empty segments and large
  resource/fixed-size warnings. These are in retained code outside the merge
  edits. No general warning cleanup was made.
- Glue and its utils/compat prerequisites have existing compiler warnings for
  legacy preprocessor text, unused values, unprototyped calls and type/return
  issues. They build successfully; both targeted linker checks pass.
- Before the segment port, DBCS and ABDBCS builds failed in unchanged
  CacheLifetime.goc at lines 79 and 112: TCHAR pointers are passed to narrow
  VMOpen/FileSetCurrentPath APIs. This existing limitation remains. AB EC/NC
  baseline builds succeeded; its localization step reported missing rsc.rsc.
  No further optional-product work was done after the user's scope reminder.
- No runtime test was performed. PC/GEOS remained stopped. Build and resource
  checks do not prove that every low-memory browser stall is removed.

## Open issues

No unresolved merge conflicts or default EC/NC build errors.
The existing diagnostics and optional-product limitations above remain.

## Current state

Completed. Merge commit d3af6086c has first parent 51a05bedb and second parent
25716a1c7. The index and tracked working tree are clean. PROGRESS.md remains
untracked as required. Original user files bin/gfs and bin/mkext are untouched.
This task's scratch folder was removed. The pre-existing temp/AsmAudit remains.

## Next steps

No further work is required for this merge. The commit has not been pushed.


## Resource placement follow-up

Goal: Move native image-import wrappers into ImportG_TEXT and printing into
URLTEXT2_TEXT. Keep all existing resource IDs, attributes and interfaces.
The user approved only these two changes. Keep PC/GEOS stopped.

Plan:
- Done: Change the two source placements and the print compiler default.
- Done: Build EC and NC; verify resource IDs, flags and symbol placement.
- Done: Correct the memory wiki and remove task scratch files.

Progress: Removed the late LoadURL_TEXT override in GraphicImport.goc. Its
wrappers now stay in the file's existing ImportG_TEXT group. Print methods and
DrawText use URLTEXT2_TEXT, with the matching Watcom -nt setting in local.mk.
No function bodies, public interfaces, dependencies or GP declarations changed.

Decisions: Reuse the two existing destination resources. No new handle or
resource is needed. No new logic test is needed for placement-only changes.
PROGRESS.md is tracked by the user's commit 4a49aa45d; its follow-up updates
must not be committed without a new request.

Validation:
- aihelp.py EC and NC builds pass. No compiler warnings from these edits.
- Existing empty-segment notes remain for BOOKCLAS_TEXT, BOOKMARK_TEXT and
  LOCALPAG_TEXT. EC still warns about large URLFrame_TEXT, URLText_TEXT,
  NAVCACHE_TEXT and FAVORITE_TEXT; EC/NC warn about fixed size. These describe
  existing groups outside this change and are left unchanged in scope.
- Both geodes retain all 85 resource IDs and attributes, with no added resources.
- Symbol output confirms that both import wrappers use ImportG_TEXT, and both
  print handlers and DrawText use URLTEXT2_TEXT.
- NC sizes: LoadURL_TEXT 5319 -> 5070; ImportG_TEXT 2478 -> 2726;
  URLText_TEXT 8609 -> 7842; URLTEXT2_TEXT 1853 -> 2620 bytes.
- EC sizes: LoadURL_TEXT 8707 -> 8293; ImportG_TEXT 3836 -> 4249;
  URLText_TEXT 12955 -> 11910; URLTEXT2_TEXT 3056 -> 4101 bytes.
- Intentional diff, whitespace and original LF line endings checked.
- swat.rc contains send bbxbrow and ends with c.
- PC/GEOS stayed stopped. No runtime memory-performance result is claimed.

Open issues: None for the requested placement changes. Existing build
resource diagnostics remain as listed above.
Current state: Completed. Changes remain in the working tree. The user file
bin/img86box is untouched. Task scratch files were removed.
Next steps: No further work is required for these two changes.
