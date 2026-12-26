gsetup is a DOS executable used by the product setup flow.

It is not a host build tool for processing PC/GEOS sources. Its build products
live with the bbxensem product files under Tools/build/product/bbxensem/gsetup.

## Startup

Start ENSEMBLE.BAT from the Ensemble root. It CALLs FREEGEOS/SETUP.BAT
only when that file exists. Each distribution supplies its own setup.
Setup runs its versioned GSETUP.EXE without a mode for first installation,
or with ACTIVATE when GEOS.INI or GEOSEC.INI exists. If GFS.INI exists
without either user INI, setup stops to protect user data.

GSetup checks the same 19 bootstrap payload files as EnsUpd and Packaging
before it starts setup. Each must be a nonempty regular file. The set
includes VERSION.TXT and all filesystem drivers in the supplied BOOT
bundle. GSetup selects EC or NC filenames; the ZIP validators require NC.
The permanent launcher checks GEOSSETUP=1, GFS.INI and its loader before
it deletes SETUP.BAT. Failure keeps setup for retry. Normal startup runs
the loader directly, without GSetup or a distribution search. /SETUP skips
the loader. Run FREEGEOS\\tag\\GSETUP ACTIVATE to switch manually.

GSETUP.BAT receives the distribution, free drive, temporary result name
and optional mode. COMMAND.COM can return zero after a batch error.
Only a successful setup writes OK to the result file. GSETUP.EXE checks
and removes it. Generated scripts use /COPY to check writes and close
errors. The distribution setup checks ERRORLEVEL immediately and sets
GEOSSETUP=1 only after success. It never deletes itself. The old /START
mode and UPDATE.BAT protocol are removed.

/COPY stages a primary GEOS.INI or GEOSEC.INI in the current root until
all reads, writes and both stream closes succeed. A failed first copy
leaves the INI absent, so the next start retries installation. Other copy
destinations use direct writes. The generated install script copies its
user INI last, before activation.

An explicit INSTALL can replace an existing user INI after confirmation.
The copy preserves its attributes and refuses a read-only file or directory.
It renames the old INI to a unique backup before publishing the new one.
A publication error restores the backup. If restoration fails, the error
reports the retained backup name. Temporary-file or backup cleanup errors
also report the remaining filename and return failure.

ATTENTION: Replacement uses separate DOS renames. This does not provide
automatic recovery from power loss between those renames. Keep the
reported backup for recovery; a wider recovery protocol is a separate task.

Run python3 Tools/gsetup/Test/copyini.py from the repository root with
WATCOM and the Watcom compilers in the environment. The test compiles the
production copy function for the host and simulates DOS I/O failures.
It runs the production copy-script generator to check INI-last order
and checks setup retry routing statically. It starts neither an emulator
nor PC/GEOS.

See [the component contract](../../../pcgeos-tools/GeoPulse/DistributionSetup.md)
for the ZIP layout, host setup and joint publication through SETUP.NEW.

## GFS.INI

`gsetup /WRITEGFS NET.INI` (or `NETEC.INI`) writes GFS.INI into the local
root. GFS.INI is a lower INI file between GEOS.INI and NET.INI and holds the
settings that depend on where the installation lives: `[paths] top` and
`ini`, the `[gfs]` image settings, and `[system] fs = MEGAFILE.GEO` for the
driver that mounts the image. gsetup replaces the file on every run and never
writes GEOS.INI.

Other file system drivers, such as the BASEBOX host file system driver, are
declared in `[system] fs` of NET.INI, which the build generates together with
the driver files. NET.INI marks the key with `fs.list = merged`, so the kernel
reads `fs` as a list merged over all INI files:
GFS.INI entries first (MegaFile), then NET.INI entries (HostFS), then drivers
added in GEOS.INI. Drivers removed in Preferences are recorded as
`fs.disabled` in GEOS.INI; because the names come from the INI files, not
from the installation, such a removal stays valid when gsetup runs again.

Kernels that ignore `key.list` and do not merge lists take `fs` from the first
INI file that has it, which is GFS.INI: they load MegaFile only.
