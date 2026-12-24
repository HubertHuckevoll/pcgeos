gsetup is a DOS executable used by the product setup flow.

It is not a host build tool for processing PC/GEOS sources. Its build products
live with the bbxensem product files under Tools/build/product/bbxensem/gsetup.

## Startup

Start ENSEMBLE.BAT from the Ensemble root. It CALLs FREEGEOS/SETUP.BAT
only when that file exists. Each distribution supplies its own setup.
Setup runs its versioned GSETUP.EXE without a mode for first installation,
or with ACTIVATE when GEOS.INI or GEOSEC.INI exists. If GFS.INI exists
without either user INI, setup stops to protect user data.

GSetup checks the required bootstrap files before it starts setup.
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
