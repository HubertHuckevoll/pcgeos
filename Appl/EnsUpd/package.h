/* All package paths are relative to the verified HostFS installation root. */
#define CHUNK 4096
/* ATTENTION: Limit expansion to 512 MiB per component. Raise this only
 * after a review of update storage and decompression costs. */
#define MAX_EXPANDED (512UL * 1024 * 1024)
#define NEW_FILE (FCF_NATIVE | FILE_CREATE_ONLY | FILE_DENY_RW | FILE_ACCESS_RW)
/* Include/Internal/fileInt.def defines FFAF_RAW. Retained GEOS files
 * include their headers in the ZIP and must be compared in full. */
#define FFAF_RAW 0x80
#define READ_FILE (FILE_ACCESS_R | FILE_DENY_W | FFAF_RAW)
#define STAGE_NAME "ENSUPD"
#define REQUEST "FREEGEOS\\SETUP.BAT"
#define SETUP_NEW "FREEGEOS\\SETUP.NEW"

static char *ioP;
static PathName entryName, stagePath, oldPath, treePath;
static char stageDir[FILE_LONGNAME_LENGTH + sizeof("\\" STAGE_NAME)];
static dword extracted, extractTotal;
static word stagedParts;

static Boolean _pascal Missing(const char *pathP)
{
    FileGetAttributes(pathP);
    return ThreadGetError() == ERROR_FILE_NOT_FOUND;
}

/* The launcher sets the working directory to the installation root.
 * Confirm that the HostFS drive and the loader refer to the same files. */
static Boolean _pascal EnterRoot(void)
{
    FileHandle probeH;
    char *nameP;
    static const char *files[] = {
        "ENSEMBLE.BAT", "GFS.INI", "ensemble.sh",
        "ensemble.cmd", "basebox.conf", "BASEBOX\\basebox.launch.conf"
    };
    word i;
    Boolean ok;

    if (!HostIfDetect(HIF_API_HOSTFS) || !*rootPath ||
        !FileSetCurrentPathRaw(0, "ENSROOT:\\")) return FALSE;
    for (i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
        probeH = FileOpen(files[i], READ_FILE);
        if (!probeH) return FALSE;
        ok = FileSize(probeH) || !strcmp(files[i], "basebox.conf");
        if (FileClose(probeH, FALSE) || !ok) return FALSE;
    }
    if ((FileGetAttributes("FREEGEOS") & (FA_SUBDIR | FA_LINK)) != FA_SUBDIR ||
        ThreadGetError()) return FALSE;

    if ((FileGetAttributes("BASEBOX") & (FA_SUBDIR | FA_LINK)) != FA_SUBDIR ||
        ThreadGetError()) return FALSE;

    strcpy(tempName, rootPath);
    probeH = FileCreateTempFile(tempName, FCF_NATIVE | FILE_ACCESS_RW | FILE_DENY_RW, 0);
    if (!probeH) return FALSE;
    ok = !FileClose(probeH, FALSE);
    nameP = strrchr(tempName, '\\');
    if (nameP) FileGetAttributes(nameP + 1);
    if (!nameP || ThreadGetError()) ok = FALSE;
    if (FileDelete(tempName)) ok = FALSE;
    *tempName = 0;
    return ok;
}

static Boolean _pascal PendingUpdate(void)
{
    return !Missing(REQUEST);
}

/* SETUP.NEW proves that these host setup files belong to an interrupted
 * publication. Never remove setup from an already published update.
 * The caller holds the exclusive update lock. Delete the guard last. */
static Boolean _pascal RecoverSetup(void)
{
    static const char *files[] = {
        "BASEBOX\\setup.sh.new", "BASEBOX\\setup.cmd.new",
        "BASEBOX\\setup.sh", "BASEBOX\\setup.cmd", SETUP_NEW
    };
    word i;

    if (PendingUpdate()) return FALSE;
    if (Missing(SETUP_NEW)) return TRUE;
    for (i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
        if (!Missing(files[i]) && FileDelete(files[i])) return FALSE;
    }
    return TRUE;
}

/* Map the local SP_PRIVATE_DATA directory to ENSROOT. Both ends of
 * FileMove must stay on the same HostFS volume. The lock file stays
 * outside the directory so a retry can open it after a move or exit. */
static FileHandle _pascal LockStage(void)
{
    word length = strlen(rootPath);
    char *privateP;

    if (!TempDirectory(stagePath, SP_PRIVATE_DATA) ||
        strncmp(stagePath, rootPath, length)) return 0;
    privateP = stagePath + length;
    if (rootPath[length - 1] != '\\') {
        if (*privateP != '\\') return 0;
        privateP++;
    }
    if (!*privateP || strchr(privateP, '\\') ||
        strlen(privateP) > FILE_LONGNAME_LENGTH ||
        (FileGetAttributes(privateP) & (FA_SUBDIR | FA_LINK)) != FA_SUBDIR ||
        ThreadGetError()) return 0;

    sprintf(stageDir, "%s\\" STAGE_NAME, privateP);
    sprintf(stagePath, "%s.LCK", stageDir);
    return FileCreate(stagePath, FCF_NATIVE | FILE_CREATE_NO_TRUNCATE |
                      FILE_DENY_RW | FILE_ACCESS_RW, 0);
}

/* The staging directory is reserved for incomplete package files.
 * Read a small batch at a time. Never follow GEOS links. */
static Boolean _pascal RemoveStage(const char *nameP, word depth)
{
    FileEnumParams params;
    MemHandle listH;
    FENameAndAttr *itemP;
    word extra, n;
    Boolean ok = TRUE;

    if (depth > 12 ||
        (FileGetAttributes(nameP) & (FA_SUBDIR | FA_LINK)) != FA_SUBDIR ||
        ThreadGetError()) return FALSE;

    FilePushDir();
    if (!FileSetCurrentPathRaw(0, nameP)) {
        FilePopDir();
        return FALSE;
    }
    memset(&params, 0, sizeof(params));
    params.FEP_searchFlags = FILE_ENUM_ALL_FILE_DIR_TYPES;
    params.FEP_returnAttrs = (void *)FESRT_NAME_AND_ATTR;
    params.FEP_returnSize = sizeof(FENameAndAttr);
    params.FEP_bufSize = 32;
    do {
        listH = 0;
        n = FileEnum(&params, &listH, &extra);
        if (!listH || !n || n > 32) {
            if (n) ok = FALSE;
            if (listH) MemFree(listH);
            break;
        }
        itemP = MemLock(listH);
        while (n-- && ok) {
            if (!*itemP->FENAA_name || !strcmp(itemP->FENAA_name, ".") ||
                !strcmp(itemP->FENAA_name, "..") || strchr(itemP->FENAA_name, ':') ||
                strchr(itemP->FENAA_name, '/') || strchr(itemP->FENAA_name, '\\')) {
                ok = FALSE;
                break;
            }
            if ((itemP->FENAA_attr & (FA_SUBDIR | FA_LINK)) == FA_SUBDIR)
                ok = RemoveStage(itemP->FENAA_name, depth + 1);
            else ok = !FileDelete(itemP->FENAA_name);
            itemP++;
        }
        MemFree(listH);
    } while (ok && extra);

    /* HostFS omits the DOS directory header from the list. */
    if (ok) FileDelete("@DIRNAME.000");
    FilePopDir();
    return ok && !FileDeleteDir(nameP);
}

/* Compare every byte when a retained version exists. Always create new
 * files exclusively, so two entries cannot share an output file. */
static Boolean _pascal ExtractFile(MemHandle zipH, const char *pathP,
                                   const char *compareP, dword size)
{
    FileHandle destH, oldH = 0;
    word amount;
    Boolean ok = FALSE;

    if (compareP) {
        /* HostFS hides the DOS directory header. Check and open that file
         * through the raw root path, in the same directory context. */
        FilePushDir();
        if ((!strstr(compareP, "\\@DIRNAME.000") ||
             FileSetCurrentPathRaw(0, rootPath)) &&
            !(FileGetAttributes(compareP) & (FA_SUBDIR | FA_LINK)) &&
            !ThreadGetError()) oldH = FileOpen(compareP, READ_FILE);
        FilePopDir();
        if (!oldH) return FALSE;
        if (FileSize(oldH) != size) goto done;
    }
    /* Read the root launcher for the CRC check only. */
    destH = pathP ? FileCreate(pathP, NEW_FILE, 0) : 0;
    if (pathP && !destH) goto done;
    if (UnzOpenCurrentFile(zipH) == UNZ_OK) {
        while (size) {
            amount = size > CHUNK ? CHUNK : (word)size;
            if (UnzReadCurrentFile(zipH, ioP, amount) != amount) break;
            if (oldH) {
                if (FileRead(oldH, ioP + CHUNK, amount, FALSE) != amount ||
                    memcmp(ioP, ioP + CHUNK, amount)) break;
            } else if (destH && FileWrite(destH, ioP, amount, FALSE) != amount) break;
            size -= amount;
            extracted += amount;
            ByteProgress(extracted, extractTotal);
        }
        ok = UnzCloseCurrentFile(zipH) == UNZ_OK && !size &&
             (!destH || !FileCommit(destH, FALSE));
    }
    if (destH && FileClose(destH, FALSE)) ok = FALSE;
    if (!ok && destH) FileDelete(pathP);
done:
    if (oldH) FileClose(oldH, FALSE);
    return ok;
}

/* Create missing parents in private staging. Check each existing directory
 * before using it. EnterRoot and LockStage verify the first component;
 * accept its native case or alias. Payload parents must keep their names.
 * The same check protects retained paths without writes. */
static Boolean _pascal CheckParents(char *pathP, Boolean directory, Boolean create)
{
    char *p = pathP, *nameP = pathP;
    FileLongName actual;
    Boolean ok;
    char saved;

    do {
        if (*p != '\\' && (*p || !directory)) continue;
        saved = *p;
        *p = 0;
        ok = !(create && Missing(pathP) && FileCreateDir(pathP));
        if (ok) {
            ok = (FileGetAttributes(pathP) & (FA_SUBDIR | FA_LINK)) == FA_SUBDIR &&
                 !ThreadGetError() &&
                 (nameP == pathP ||
                  (!FileGetPathExtAttributes(pathP, FEA_NAME, actual, sizeof(actual)) &&
                   !strcmp(actual, nameP)));
        }
        *p = saved;
        if (!ok) return FALSE;
        nameP = p + 1;
    } while (*p++);
    return TRUE;
}

/* Read complete lines with the existing I/O buffer. The candidate must
 * supply each key once in its system section, without an active INI chain.
 * File size and key positions do not depend on the 4 KiB read size. */
static OfferResult _pascal Metadata(const char *nameP, const char *tagP,
                                   const char *langP, const char *platformP)
{
    FileHandle fileH = FileOpen(nameP, READ_FILE);
    dword remaining;
    word amount, i, length = 0, seen = 0, bit, systemSection = 0;
    char *lineP = ioP + CHUNK, *p, *valueP;
    OfferResult result = OFFER_OK;

    if (!fileH) return OFFER_INVALID;
    remaining = FileSize(fileH);
    while (remaining) {
        amount = remaining > CHUNK ? CHUNK : (word)remaining;
        if (FileRead(fileH, ioP, amount, FALSE) != amount) goto invalid;
        remaining -= amount;
        for (i = 0; i < amount; i++) {
            if (!ioP[i]) goto invalid;
            if (ioP[i] != '\n') {
                if (length == CHUNK - 1) goto invalid;
                lineP[length++] = ioP[i];
                if (remaining || i + 1 < amount) continue;
            }
            lineP[length] = 0;
            length = 0;
            p = Trim(lineP);
            if (*p == '[') {
                systemSection = SameName(p, "[system]");
            } else if (systemSection && (valueP = strchr(p, '=')) != 0) {
                *valueP++ = 0;
                p = Trim(p);
                valueP = Trim(valueP);
                bit = 0;
                if (SameName(p, "versionTag")) {
                    if (strcmp(valueP, tagP)) goto invalid;
                    bit = 1;
                } else if (SameName(p, "languageTag")) {
                    if (strcmp(valueP, *langP ? langP : "EN")) result = WRONG_LANGUAGE;
                    bit = 2;
                } else if (SameName(p, "platform")) {
                    if (strcmp(valueP, platformP)) result = WRONG_PLATFORM;
                    bit = 4;
                }
                if (seen & bit) goto invalid;
                seen |= bit;
            }
        }
    }
    if (FileClose(fileH, FALSE) || !(seen & 1)) return OFFER_INVALID;
    if (!(seen & 4)) return NO_PLATFORM;
    if (!(seen & 2)) return NO_LANGUAGE;
    return result;

invalid:
    FileClose(fileH, FALSE);
    return OFFER_INVALID;
}

/* Keep the NC payload list equal to GSetup and packaging requirements. */
static dword _pascal RequiredFile(const char *p, word part)
{
    if (part == GEOS_PART) {
        if (!strcmp(p, "GSETUP.EXE")) return 1;
        if (!strcmp(p, "GSETUP.BAT")) return 2;
        if (!strcmp(p, "GACT.BAT")) return 4;
        if (!strcmp(p, "GINST.BAT")) return 8;
        if (!strcmp(p, "BOOT\\NET.INI")) return 16;
        if (!strcmp(p, "BOOT\\GFS.IMG")) return 32;
        if (!strcmp(p, "BOOT\\SYSTEM\\GEOS.GEO")) return 64;
        if (!strcmp(p, "SETUP\\ACTIVATE\\LOADER.EXE")) return 128;
        if (!strcmp(p, "SETUP\\ACTIVATE\\VERSION.TXT")) return 512;
        if (!strcmp(p, "BOOT\\SYSTEM\\HOSTIF.GEO")) return 0x00000800UL;
        if (!strcmp(p, "BOOT\\SYSTEM\\FS\\NTFAT.GEO")) return 0x00001000UL;
        if (!strcmp(p, "BOOT\\SYSTEM\\FS\\MS4.GEO")) return 0x00002000UL;
        if (!strcmp(p, "BOOT\\SYSTEM\\FS\\MSLF.GEO")) return 0x00004000UL;
        if (!strcmp(p, "BOOT\\SYSTEM\\FS\\DRI.GEO")) return 0x00008000UL;
        if (!strcmp(p, "BOOT\\SYSTEM\\FS\\CDROM.GEO")) return 0x00010000UL;
        if (!strcmp(p, "BOOT\\SYSTEM\\FS\\MSNET.GEO")) return 0x00020000UL;
        if (!strcmp(p, "BOOT\\SYSTEM\\FS\\OS2.GEO")) return 0x00040000UL;
        if (!strcmp(p, "BOOT\\SYSTEM\\FS\\MEGAFILE.GEO")) return 0x00080000UL;
        if (!strcmp(p, "BOOT\\SYSTEM\\FS\\HOSTFS.GEO")) return 0x00100000UL;
    } else {
        if (!strcmp(p, "ensemble-run.sh")) return 16;
        if (!strcmp(p, "ensemble-run.cmd")) return 32;
        if (!strcmp(p, "ensemble-linux-deps.sh")) return 64;
        if (!strcmp(p, "basebox.launch.templ.conf")) return 128;
        if (!strcmp(p, "binl64\\basebox")) return 1;
        if (!strcmp(p, "binmac\\basebox")) return 2;
        if (!strcmp(p, "binnt64\\basebox.exe")) return 4;
        if (!strcmp(p, "binrpi64\\basebox")) return 8;
    }
    return 0;
}

/***********************************************************************
 * FUNCTION: ExtractTree
 * DESCRIPTION: Check the package layout and CRCs in a new directory.
 *              Do not change any file in a retained version.
 ***********************************************************************/
static Boolean _pascal ExtractTree(MemHandle zipH, word part, const char *tagP,
                                   OfferResult *resultP)
{
    unz_global_info info;
    unz_file_info item;
    dword i, needed = 0, freeSpace, found = 0, bit;
    word mode, length, prefix;
    word directories = 0;
    char *p, *endP;
    const char *baseP = part == GEOS_PART ? "FREEGEOS" : "BASEBOX";
    Boolean dir, reuse = FALSE;

    if (UnzGetGlobalInfo(zipH, &info) || !info.number_entry ||
        UnzGoToFirstFile(zipH)) return FALSE;
    sprintf(oldPath, "%s\\%s", baseP, tagP);
    reuse = !Missing(oldPath);
    if (reuse && !CheckParents(oldPath, TRUE, FALSE)) return FALSE;

    /* Downloads already occupy disk space. Count remaining payload writes;
     * retained payloads need only empty conflict-detection files and setup.
     * This is a lower bound: directory metadata and other host writes can
     * still exhaust space. All write errors use the normal cleanup path. */
    extracted = extractTotal = 0;
    for (i = 0; i < info.number_entry; i++) {
        if (i && UnzGoToNextFile(zipH)) return FALSE;
        if (UnzGetCurrentFileInfo(zipH, &item, entryName, sizeof(entryName),
                                  (void*)0, 0, (void*)0, 0) ||
            !item.size_filename || item.size_filename >= sizeof(entryName) ||
            strlen(entryName) != item.size_filename ||
            item.uncompressed_size > MAX_EXPANDED - extractTotal) return FALSE;
        extractTotal += item.uncompressed_size;
        if ((!reuse && strcmp(entryName, "ENSEMBLE/ENSEMBLE.BAT")) ||
            !strcmp(entryName, "ENSEMBLE/FREEGEOS/SETUP.BAT") ||
            !strcmp(entryName, "ENSEMBLE/BASEBOX/setup.sh") ||
            !strcmp(entryName, "ENSEMBLE/BASEBOX/setup.cmd"))
            needed += item.uncompressed_size;
    }
    freeSpace = DiskGetVolumeFreeSpace(FileGetCurrentPath((void*)0, 0));
    if (ThreadGetError() || needed > freeSpace || !extractTotal ||
        UnzGoToFirstFile(zipH)) return FALSE;

    prefix = strlen(baseP);
    for (i = 0; i < info.number_entry; i++) {
        if (i && UnzGoToNextFile(zipH)) return FALSE;
        if (UnzGetCurrentFileInfo(zipH, &item, entryName, sizeof(entryName),
                                  (void*)0, 0, (void*)0, 0)) return FALSE;
        if (!item.size_filename || item.size_filename >= sizeof(entryName) ||
            strlen(entryName) != item.size_filename || item.disk_num_start ||
            item.version_needed >= 45 || (item.flag & ~0x080eUL) ||
            (item.compression_method != 0 && item.compression_method != 8) ||
            (!item.compression_method && item.compressed_size != item.uncompressed_size) ||
            strncmp(entryName, "ENSEMBLE/", 9)) return FALSE;
        if (item.uncompressed_size > extractTotal - extracted) return FALSE;
        length = (word)item.size_filename;
        dir = entryName[length - 1] == '/';
        mode = (word)(item.external_fa >> 16) & 0170000;
        if ((mode && mode != (dir ? 0040000 : 0100000)) ||
            (dir && (item.uncompressed_size || item.crc)) ||
            (item.external_fa & 0x408UL)) return FALSE;
        if (dir) entryName[length - 1] = 0;
        if (dir && !strcmp(entryName, "ENSEMBLE")) {
            if (directories & 1) return FALSE;
            directories |= 1;
            continue;
        }
        p = entryName + 9;
        if (!*p || !SafePath(p, part)) return FALSE;

        if (part == GEOS_PART && !strcmp(p, "ENSEMBLE.BAT")) {
            if (dir || (found & 256) || !item.uncompressed_size ||
                item.uncompressed_size > 65535UL ||
                !ExtractFile(zipH, (void*)0, (void*)0, item.uncompressed_size))
                return FALSE;
            found |= 256;
            continue;
        }
        if (dir && !strcmp(p, baseP)) {
            if (directories & 2) return FALSE;
            directories |= 2;
            continue;
        }
        if (strncmp(p, baseP, prefix) || p[prefix] != '\\') return FALSE;
        p += prefix + 1;
        /* Setup files are not part of a retained version. Keep their exact
         * bytes in private staging, separate from the version payload. */
        if ((part == GEOS_PART && !strcmp(p, "SETUP.BAT")) ||
            (part == BOX_PART && (!strcmp(p, "setup.sh") || !strcmp(p, "setup.cmd")))) {
            bit = part == GEOS_PART ? 1024 : (!strcmp(p, "setup.sh") ? 256 : 512);

            if (dir || (found & bit) || !item.uncompressed_size ||
                item.uncompressed_size > 65535UL) return FALSE;
            sprintf(stagePath, "%s\\%s", stageDir, p);
            if (!ExtractFile(zipH, stagePath, (void*)0, item.uncompressed_size)) return FALSE;
            found |= bit;
            continue;
        }
        endP = strchr(p, '\\');
        if (endP) *endP++ = 0;
        if (strcmp(p, tagP)) return FALSE;
        if (!endP) {
            if (!dir || (directories & 4)) return FALSE;
            directories |= 4;
            continue;
        }
        if (part == GEOS_PART && SameName(endP, "SETUP\\ACTIVATE\\ENSEMBLE.BAT"))
            return FALSE;
        if (strlen(treePath) + 1 + strlen(endP) >= sizeof(stagePath) ||
            strlen(baseP) + 1 + strlen(tagP) + 1 + strlen(endP) >= sizeof(oldPath))
            return FALSE;
        sprintf(stagePath, "%s\\%s", treePath, endP);
        sprintf(oldPath, "%s\\%s\\%s", baseP, tagP, endP);
        if (!CheckParents(stagePath, dir, TRUE) ||
            (reuse && !CheckParents(oldPath, dir, FALSE))) return FALSE;
        if (!dir) {
            if (!ExtractFile(zipH, stagePath, reuse ? oldPath : (void*)0,
                             item.uncompressed_size)) return FALSE;
            if (item.uncompressed_size) found |= RequiredFile(endP, part);
        }
    }
    if (part == GEOS_PART) {
        /* Require 19 payload files, the DOS launcher and supplied setup. */
        if (found != 0x001fffffUL) return FALSE;
        if (reuse) sprintf(oldPath, "FREEGEOS\\%s", tagP);
        sprintf(stagePath, "%s\\BOOT\\NET.INI", reuse ? oldPath : treePath);
        *resultP = Metadata(stagePath, tagP, language, platform);
        if (*resultP != OFFER_OK) return FALSE;
    } else if (found != 1023) return FALSE;

    if (extracted != extractTotal) return FALSE;
    if (!reuse) stagedParts |= part;
    return TRUE;
}

/***********************************************************************
 * FUNCTION: CommitUpdate
 * DESCRIPTION: Hold host setup behind SETUP.NEW. Publish DOS setup last.
 *              All files are closed and CRC-checked before this step.
 *              A failed publication keeps the guard for locked recovery.
 ***********************************************************************/
static Boolean _pascal CommitUpdate(word selected)
{
    static const char *files[] = {
        "BASEBOX\\setup.sh", "BASEBOX\\setup.cmd",
        "BASEBOX\\setup.sh.new", "BASEBOX\\setup.cmd.new"
    };
    word i;

    if (PendingUpdate() || !Missing(SETUP_NEW)) return FALSE;
    /* Do not replace setup supplied by an overlay or another operation. */
    for (i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
        if (!Missing(files[i])) return FALSE;
    }
    /* All required archives pass validation before a version moves. */
    if (stagedParts & GEOS_PART) {
        sprintf(stagePath, "%s\\GEOS", stageDir);
        sprintf(oldPath, "FREEGEOS\\%s", offer.geo.tag);
        if (FileMove(stagePath, oldPath, 0, 0)) return FALSE;
    }
    if (stagedParts & BOX_PART) {
        sprintf(stagePath, "%s\\BASEBOX", stageDir);
        sprintf(oldPath, "BASEBOX\\%s", offer.box.tag);
        if (FileMove(stagePath, oldPath, 0, 0)) return FALSE;
    }
    sprintf(stagePath, "%s\\SETUP.BAT", stageDir);
    if (FileMove(stagePath, SETUP_NEW, 0, 0)) return FALSE;
    if (selected & BOX_PART) {
        sprintf(stagePath, "%s\\setup.sh", stageDir);
        if (FileMove(stagePath, files[2], 0, 0)) return FALSE;
        sprintf(stagePath, "%s\\setup.cmd", stageDir);
        if (FileMove(stagePath, files[3], 0, 0) ||
            FileRename(files[2], "setup.sh") ||
            FileRename(files[3], "setup.cmd")) return FALSE;
    }
    return !PendingUpdate() && !FileRename(SETUP_NEW, "SETUP.BAT");
}
