/* All package paths are relative to the verified HostFS installation root. */
#define CHUNK 4096
#define NEW_FILE (FCF_NATIVE | FILE_CREATE_ONLY | FILE_DENY_RW | FILE_ACCESS_RW)
/* Include/Internal/fileInt.def defines FFAF_RAW. Retained GEOS files
 * include their headers in the ZIP and must be compared in full. */
#define FFAF_RAW 0x80
#define READ_FILE (FILE_ACCESS_R | FILE_DENY_W | FFAF_RAW)
#define STAGE "@ENSUPD"
#define RECORD "ENSUPD.1"
#define MARKER "UPDATE.TXT"

static char *ioP;
static char distribution[TAG_SIZE];
static PathName entryName, stagePath, oldPath;
static word scripts, backups;
static dword extracted, extractTotal;

static Boolean _pascal Missing(const char *pathP)
{
    FileGetAttributes(pathP);
    return ThreadGetError() == ERROR_FILE_NOT_FOUND;
}

static Boolean _pascal PutByte(const char *nameP, char value)
{
    FileHandle fileH = FileCreate(nameP, NEW_FILE, 0);
    Boolean ok;

    if (!fileH) return FALSE;
    ok = FileWrite(fileH, &value, 1, FALSE) == 1 && !FileCommit(fileH, FALSE);
    if (FileClose(fileH, FALSE)) ok = FALSE;
    if (!ok) FileDelete(nameP);
    return ok;
}

/* The launcher sets the working directory to the installation root.
 * Confirm that the HostFS drive and the loader refer to the same files. */
static Boolean _pascal EnterRoot(void)
{
    FileHandle probeH;
    char *nameP;
    char value;
    Boolean ok;

    if (!HostIfDetect(HIF_API_HOSTFS) || !*rootPath ||
        !FileSetCurrentPathRaw(0, "ENSROOT:\\")) return FALSE;
    probeH = FileOpen("ENSUPD.VER", READ_FILE);
    if (!probeH) return FALSE;
    ok = FileSize(probeH) == 1 && FileRead(probeH, &value, 1, FALSE) == 1 &&
         value == '1';
    FileClose(probeH, FALSE);
    if (!ok) return FALSE;

    strcpy(tempName, rootPath);
    probeH = FileCreateTempFile(tempName, FCF_NATIVE | FILE_ACCESS_RW | FILE_DENY_RW, 0);
    if (!probeH) return FALSE;
    ok = !FileClose(probeH, FALSE);
    nameP = strrchr(tempName, '\\');
    if (nameP) FileGetAttributes(nameP + 1);
    if (!nameP || ThreadGetError()) ok = FALSE;
    FileDelete(tempName);
    *tempName = 0;
    return ok;
}

static Boolean _pascal PendingUpdate(void)
{
    return !Missing(RECORD) || !Missing(MARKER);
}

/* Only remove a new, private staging directory created in this operation.
 * Read a small batch at a time. Never follow GEOS links. */
static Boolean _pascal RemoveStage(const char *nameP, word depth)
{
    FileEnumParams params;
    MemHandle listH;
    FENameAndAttr *itemP;
    word extra, n;
    Boolean ok = TRUE;

    if (depth > 12) return FALSE;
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
        /* HostFS hides the DOS directory header from its directory list. */
        if (strstr(compareP, "\\@DIRNAME.000")) {
            FilePushDir();
            if (FileSetCurrentPathRaw(0, rootPath)) oldH = FileOpen(compareP, READ_FILE);
            FilePopDir();
        } else {
            oldH = FileOpen(compareP, READ_FILE);
        }
        if (!oldH) return FALSE;
        if (FileSize(oldH) != size) goto done;
    }
    destH = FileCreate(pathP, NEW_FILE, 0);
    if (!destH) goto done;
    if (UnzOpenCurrentFile(zipH) == UNZ_OK) {
        while (size) {
            amount = size > CHUNK ? CHUNK : (word)size;
            if (UnzReadCurrentFile(zipH, ioP, amount) != amount) break;
            if (oldH) {
                if (FileRead(oldH, ioP + CHUNK, amount, FALSE) != amount ||
                    memcmp(ioP, ioP + CHUNK, amount)) break;
            } else if (FileWrite(destH, ioP, amount, FALSE) != amount) break;
            size -= amount;
            extracted += amount;
            ByteProgress(extracted, extractTotal);
        }
        ok = UnzCloseCurrentFile(zipH) == UNZ_OK && !size &&
             !FileCommit(destH, FALSE);
    }
    if (FileClose(destH, FALSE)) ok = FALSE;
    if (!ok) FileDelete(pathP);
done:
    if (oldH) FileClose(oldH, FALSE);
    return ok;
}

static Boolean _pascal ReadPrefix(const char *nameP)
{
    FileHandle fileH = FileOpen(nameP, READ_FILE);
    word len;

    if (!fileH) return FALSE;
    len = FileRead(fileH, ioP, CHUNK - 1, FALSE);
    FileClose(fileH, FALSE);
    if (!len || len >= CHUNK || memchr(ioP, 0, len)) return FALSE;
    ioP[len] = 0;
    return TRUE;
}

typedef struct {
    word part;
    const char *liveP;
    const char *stageP;
    const char *backupP;
} Script;

static Script files[] = {
    {GEOS_PART, "SETUP.BAT", "EUG.NEW", "EUG.BAK"},
    {BOX_PART, "BASEBOX\\ensemble-run.sh", "EUS.NEW", "EUS.BAK"},
    {BOX_PART, "BASEBOX\\ensemble-run.cmd", "EUC.NEW", "EUC.BAK"}
};

static Boolean _pascal ScriptMatches(word index)
{
    char *lineP, *endP;
    char expected[96];

    if (!ReadPrefix(files[index].stageP)) return FALSE;
    if (!index) {
        sprintf(expected, "call freegeos\\%s\\gsetup", distribution);
    } else if (index == 1) {
        sprintf(expected, "BASEBOX_BUILD=\"${BASEBOX_BUILD:-%s}\"", distribution);
    } else {
        sprintf(expected, "if not defined BASEBOX_BUILD set \"BASEBOX_BUILD=%s\"", distribution);
    }
    lineP = ioP;
    while ((endP = strchr(lineP, '\n')) != 0) {
        *endP++ = 0;
        lineP = Trim(lineP);
        if (index ? !strcmp(lineP, expected) : SameName(lineP, expected)) return TRUE;
        lineP = endP;
    }
    return FALSE;
}

static word _pascal RequiredFile(const char *p, word part)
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
    } else {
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
static Boolean _pascal ExtractTree(MemHandle zipH, word part, Offer *offerP)
{
    unz_global_info info;
    unz_file_info item;
    word i, index, mode, found = 0, length, prefix;
    word directories = 0;
    char *p, *endP;
    const char *baseP = part == GEOS_PART ? "FREEGEOS" : "BASEBOX";
    Boolean dir, reuse = FALSE;
    FileLongName actual;

    if (UnzGetGlobalInfo(zipH, &info) || !info.number_entry ||
        info.number_entry > 4096 || UnzGoToFirstFile(zipH)) return FALSE;
    /* Count bytes before extraction so a large GFS image advances the bar
     * as each block is written or compared with a retained version. */
    extracted = extractTotal = 0;
    for (i = 0; i < info.number_entry; i++) {
        if (i && UnzGoToNextFile(zipH)) return FALSE;
        if (UnzGetCurrentFileInfo(zipH, &item, (void*)0, 0,
                                  (void*)0, 0, (void*)0, 0) ||
            item.uncompressed_size > 256UL * 1024 * 1024 - extractTotal) return FALSE;
        extractTotal += item.uncompressed_size;
    }
    if (!extractTotal || UnzGoToFirstFile(zipH)) return FALSE;
    *distribution = 0;
    prefix = strlen(baseP);
    for (i = 0; i < info.number_entry; i++) {
        if (i && UnzGoToNextFile(zipH)) return FALSE;
        if (UnzGetCurrentFileInfo(zipH, &item, entryName, sizeof(entryName),
                                  (void*)0, 0, (void*)0, 0)) return FALSE;
        if (!item.size_filename || item.size_filename > 150 ||
            strlen(entryName) != item.size_filename || item.disk_num_start ||
            item.version_needed >= 45 || (item.flag & ~0x080eUL) ||
            (item.compression_method != 0 && item.compression_method != 8) ||
            (!item.compression_method && item.compressed_size != item.uncompressed_size) ||
            item.uncompressed_size > 128UL * 1024 * 1024 ||
            item.compressed_size > 256UL * 1024 * 1024 ||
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

        for (index = 0; index < 3; index++) {
            if (part == files[index].part && !strcmp(p, files[index].liveP)) break;
        }
        if (index != 3) {
            if (dir || (scripts & (1 << index)) || item.uncompressed_size > 32768L || !item.uncompressed_size ||
                !ExtractFile(zipH, files[index].stageP, (void*)0, item.uncompressed_size))
                return FALSE;
            scripts |= 1 << index;
            continue;
        }
        if (dir && !strcmp(p, baseP)) {
            if (directories & 2) return FALSE;
            directories |= 2;
            continue;
        }
        if (strncmp(p, baseP, prefix) || p[prefix] != '\\') return FALSE;
        p += prefix + 1;
        endP = strchr(p, '\\');
        if (endP) *endP++ = 0;
        if (!*distribution) {
            if (part == GEOS_PART ? !DosName(p) : strcmp(p, offerP->tag)) return FALSE;
            strcpy(distribution, p);
            sprintf(oldPath, "%s\\%s", baseP, p);
            reuse = !Missing(oldPath);
            if (reuse && (FileGetPathExtAttributes(oldPath, FEA_NAME, actual,
                          sizeof(actual)) || strcmp(actual, p))) return FALSE;
        }
        if (strcmp(p, distribution)) return FALSE;
        if (!endP) {
            if (!dir || (directories & 4)) return FALSE;
            directories |= 4;
            continue;
        }
        sprintf(stagePath, "%s\\" STAGE "\\%s", baseP, endP);
        sprintf(oldPath, "%s\\%s\\%s", baseP, distribution, endP);
        if (dir) {
            if (FileCreateDir(stagePath)) return FALSE;
            if (reuse && ((FileGetAttributes(oldPath) & (FA_SUBDIR | FA_LINK)) != FA_SUBDIR ||
                          ThreadGetError())) return FALSE;
        } else {
            if (!ExtractFile(zipH, stagePath, reuse ? oldPath : (void*)0,
                             item.uncompressed_size)) return FALSE;
            if (item.uncompressed_size) found |= RequiredFile(endP, part);
        }
    }
    if (part == GEOS_PART) {
        if (found != 255 || !(scripts & 1) || !ScriptMatches(0)) return FALSE;
        sprintf(oldPath, "FREEGEOS\\%s\\BOOT\\NET.INI", reuse ? distribution : STAGE);
        if (!ReadPrefix(oldPath) || !Metadata(ioP, offerP->tag, language, platform))
            return FALSE;
    } else if (found != 15 || (scripts & 6) != 6 ||
               !ScriptMatches(1) || !ScriptMatches(2)) return FALSE;

    if (extracted != extractTotal) return FALSE;
    if (reuse) return TRUE;
    sprintf(stagePath, "%s\\" STAGE, baseP);
    return !FileRename(stagePath, distribution);
}

static Boolean _pascal CopyScript(const char *fromP, const char *toP, Boolean backup)
{
    FileHandle inH, outH;
    dword size;
    word n;
    Boolean ok = FALSE;

    inH = FileOpen(fromP, READ_FILE);
    if (!inH) return FALSE;
    size = FileSize(inH);
    if (!size || size > 32768L) goto done;
    outH = FileCreate(toP, backup ? NEW_FILE :
                      FCF_NATIVE | FILE_CREATE_TRUNCATE | FILE_DENY_RW | FILE_ACCESS_RW, 0);
    if (!outH) goto done;
    while (size) {
        n = size > CHUNK ? CHUNK : (word)size;
        if (FileRead(inH, ioP, n, FALSE) != n ||
            FileWrite(outH, ioP, n, FALSE) != n) break;
        size -= n;
    }
    ok = !size && !FileCommit(outH, FALSE);
    if (FileClose(outH, FALSE)) ok = FALSE;
    if (backup && !ok) FileDelete(toP);
done:
    FileClose(inH, FALSE);
    return ok;
}

static Boolean _pascal Publish(const char *tempP, const char *nameP, char value)
{
    if (!PutByte(tempP, value)) return FALSE;
    if (!FileRename(tempP, nameP)) return TRUE;
    FileDelete(tempP);
    return FALSE;
}

/***********************************************************************
 * FUNCTION: CommitUpdate
 * DESCRIPTION: Keep backups until the unchanged outer launcher sees the
 *              marker or until all original scripts are back on disk.
 ***********************************************************************/
static Boolean _pascal CommitUpdate(word selected)
{
    word i;
    Boolean restored = TRUE;

    if (PendingUpdate()) return FALSE;
    for (i = 0; i < 3; i++) {
        if (!(selected & files[i].part)) continue;
        if (!CopyScript(files[i].liveP, files[i].backupP, TRUE)) return FALSE;
        backups |= 1 << i;
    }
    if (!Publish("EUREC.TMP", RECORD, (char)('0' + selected))) return FALSE;
    backups = 0;
    SetProgress(98);
    for (i = 0; i < 3; i++) {
        if ((selected & files[i].part) &&
            !CopyScript(files[i].stageP, files[i].liveP, FALSE)) break;
    }
    if (i == 3) {
        SetProgress(99);
        if (Publish("EUMK.TMP", MARKER, '1')) return TRUE;
    }

    for (i = 0; i < 3; i++) {
        if ((selected & files[i].part) &&
            !CopyScript(files[i].backupP, files[i].liveP, FALSE)) restored = FALSE;
    }
    if (restored && !FileDelete(RECORD)) backups = scripts;
    return FALSE;
}
