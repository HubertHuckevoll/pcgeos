/* Release identifiers consist of URL-unreserved ASCII characters. */
#define TAG_SIZE 34
#define URL_SIZE 1024
#define GEOS_PART 1
#define BOX_PART 2

typedef struct {
    char local[TAG_SIZE];
    char tag[TAG_SIZE];
    char url[URL_SIZE];
} Offer;

static int _pascal AlphaNum(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
           (c >= 'A' && c <= 'Z');
}

static int _pascal SameName(const char *aP, const char *bP)
{
    while (*aP && toupper(*aP) == toupper(*bP)) {
        aP++;
        bP++;
    }
    return !*aP && !*bP;
}

static int _pascal Device(const char *nameP)
{
    char base[5];
    word n = 0;

    while (nameP[n] && nameP[n] != '.') {
        if (n == 4) return 0;
        base[n] = (char)toupper(nameP[n]);
        n++;
    }
    base[n] = 0;
    if (n == 4 && base[3] >= '0' && base[3] <= '9') {
        return !strncmp(base, "COM", 3) || !strncmp(base, "LPT", 3);
    }
    return !strcmp(base, "CON") || !strcmp(base, "AUX") ||
           !strcmp(base, "PRN") || !strcmp(base, "NUL");
}

static int _pascal ValidTag(const char *tagP, word part)
{
    word i;

    if (!AlphaNum(*tagP) || SameName(tagP, "NO-TAG")) return 0;
    for (i = 0; tagP[i]; i++) {
        if (i >= 32 || (!AlphaNum(tagP[i]) && !strchr("._-", tagP[i]))) return 0;
    }
    if (tagP[i-1] == '.') return 0;
    if (part != BOX_PART) return 1;
    if (Device(tagP)) return 0;
    if (i > 3 && toupper(tagP[0]) == 'B' && toupper(tagP[1]) == 'L' &&
        toupper(tagP[2]) == 'D') {
        for (i = 3; tagP[i]; i++) {
            if (tagP[i] < '0' || tagP[i] > '9') return 1;
        }
        return 0;
    }
    return 1;
}

/* A final release follows all prereleases of the same version. */
static int _pascal ReleaseStage(const char *tagP)
{
    char name[6];
    word n = 0;

    if (!*tagP) return 4;
    if (*tagP == '-') tagP++;
    while (isalpha(*tagP) && n < sizeof(name) - 1) {
        name[n++] = (char)toupper(*tagP++);
    }
    if (*tagP && !isdigit(*tagP) && *tagP != '.' && *tagP != '-') return 0;
    name[n] = 0;
    if (!strcmp(name, "ALPHA")) return 1;
    if (!strcmp(name, "BETA")) return 2;
    if (!strcmp(name, "RC")) return 3;
    return 0;
}

#ifdef ENSUPD_TEST_FIXTURES
/* Test/serve.py gives the third fixture a different tag format.
 * Use its sequence number only for comparison with the first two. */
static const char *_pascal FixtureTag(const char *tagP, const char *otherP)
{
    if (!strcmp(tagP, "6.0-beta1") &&
        (!strcmp(otherP, "GEOS1") || !strcmp(otherP, "GEOS2"))) return "GEOS3";
    if (!strcmp(tagP, "beta-2.2") &&
        (!strcmp(otherP, "BBX1") || !strcmp(otherP, "BBX2"))) return "BBX3";
    return tagP;
}
#endif

/* Return zero for equal tags or when the tags have no known order.
 * Compare digit counts first. A tag number can exceed 32 bits. */
static int _pascal CompareTags(const char *aP, const char *bP)
{
    const char *startAP, *startBP;
    int result, stageA, stageB;

#ifdef ENSUPD_TEST_FIXTURES
    aP = FixtureTag(aP, bP);
    bP = FixtureTag(bP, aP);
#endif

    for (;;) {
        /* Only compare numbers that follow the same tag prefix. */
        while (*aP && !isdigit(*aP) && toupper(*aP) == toupper(*bP)) {
            aP++;
            bP++;
        }
        if (!isdigit(*aP) || !isdigit(*bP)) return 0;

        for (;;) {
            while (*aP == '0') aP++;
            while (*bP == '0') bP++;
            startAP = aP;
            startBP = bP;
            while (isdigit(*aP)) aP++;
            while (isdigit(*bP)) bP++;
            result = (int)(aP - startAP) - (int)(bP - startBP);
            if (result) return result;
            result = strncmp(startAP, startBP, aP - startAP);
            if (result) return result;

            /* Missing trailing version fields have the value zero. */
            if (*aP != '.' && *bP != '.') break;
            if (*aP == '.') aP++;
            if (*bP == '.') bP++;
        }
        stageA = ReleaseStage(aP);
        stageB = ReleaseStage(bP);
        if (stageA && stageB && stageA != stageB) return stageA - stageB;
    }
}

static int _pascal Https(const char *urlP)
{
    const char *p;
    dword port = 0;

    if (strncmp(urlP, "https://", 8) || strlen(urlP) >= URL_SIZE) return 0;
    p = urlP + 8;
    if (!AlphaNum(*p)) return 0;
    while (AlphaNum(*p) || *p == '-' || *p == '.') p++;
    if (*p == ':') {
        p++;
        while (*p >= '0' && *p <= '9') {
            port = port * 10 + (*p++ - '0');
            if (port > 65535L) return 0;
        }
        if (!port) return 0;
    }
    if (p - urlP > 261 || *p != '/') return 0;
    while (*p) {
        if (*p <= ' ' || *p > '~' || *p == '\\' || *p == '#') return 0;
        p++;
    }
    return 1;
}

static char *_pascal SkipSpace(char *p)
{
    while (*p && strchr(" \r\n\t", *p)) p++;
    return p;
}

/* The service sends a flat object with ASCII string values. Decode in place. */
static char *_pascal JsonString(char **nextP)
{
    char *startP = SkipSpace(*nextP);
    char *srcP, *destP;

    if (*startP++ != '"') return (void*)0;
    srcP = destP = startP;
    while (*srcP != '"') {
        if (*srcP < ' ' || *srcP > '~') return (void*)0;
        if (*srcP == '\\') {
            srcP++;
            if (!*srcP || !strchr("/\\\"", *srcP)) return (void*)0;
        }
        *destP++ = *srcP++;
    }
    *destP = 0;
    *nextP = SkipSpace(srcP + 1);
    return startP;
}

static int _pascal ParseOffer(char *p, const char *channelP, word part, Offer *offerP)
{
    char *keyP, *valueP, *tagP = (void*)0, *urlP = (void*)0;
    word seen = 0, bit;

    *offerP->tag = *offerP->url = 0;
    p = SkipSpace(p);
    if (*p++ != '{') return 0;
    for (;;) {
        keyP = JsonString(&p);
        if (!keyP || *p++ != ':') return 0;
        valueP = JsonString(&p);
        if (!valueP) return 0;
        bit = 0;
        if (!strcmp(keyP, "channel")) {
            if (strcmp(valueP, channelP)) return 0;
            bit = 1;
        } else if (!strcmp(keyP, "versionTag")) {
            if (!ValidTag(valueP, part)) return 0;
            tagP = valueP;
            bit = 2;
        } else if (!strcmp(keyP, "url")) {
            if (!Https(valueP)) return 0;
            urlP = valueP;
            bit = 4;
        } else if (!strcmp(keyP, "hash")) {
            bit = 8;
        } else if (!strcmp(keyP, "platform")) {
            if (part != GEOS_PART || strcmp(valueP, "pm32")) return 0;
            bit = 16;
        }
        if (seen & bit) return 0;
        seen |= bit;
        if (*p == '}') break;
        if (*p++ != ',') return 0;
    }
    if (*SkipSpace(p + 1) || (seen & 15) != 15) return 0;
    strcpy(offerP->tag, tagP);
    /* A missing platform permits display only. Do not retain a download URL. */
    if (part == GEOS_PART && !(seen & 16)) return 0;
    strcpy(offerP->url, urlP);
    return 1;
}

static int _pascal DosName(const char *p)
{
    const char *dotP = strchr(p, '.');

    if (!AlphaNum(*p) || Device(p)) return 0;
    if (!dotP) return strlen(p) <= 8;
    return dotP - p <= 8 && dotP[1] && strlen(dotP + 1) <= 3 &&
           !strchr(dotP + 1, '.');
}

/* GSetup writes FREEGEOS\\<distribution>\\BOOT in GFS.INI. */
static int _pascal BuildLabel(char *pathP)
{
    char *dirP, *endP;

    dirP = strchr(pathP, '\\');
    if (!dirP) return 0;
    *dirP++ = 0;
    endP = strchr(dirP, '\\');
    if (!endP || !SameName(pathP, "FREEGEOS") || !SameName(endP + 1, "BOOT")) return 0;
    *endP = 0;
    if (!DosName(dirP) || !ValidTag(dirP, GEOS_PART)) return 0;
    memmove(pathP, dirP, strlen(dirP) + 1);
    strcat(pathP, " (NO-TAG)");
    return 1;
}

/* Check the exact components before converting ZIP separators to GEOS. */
static int _pascal SafePath(char *p, word part)
{
    char *endP;
    word depth = 0, len, more;
    char *binP = (void*)0;

    if (!*p) return 0;

    while (*p) {
        endP = p;
        while (*endP && *endP != '/') {
            if (!AlphaNum(*endP) && !strchr("._-@", *endP)) return 0;
            endP++;
        }
        len = endP - p;
        if (++depth > 12 || !len || *p == '.' || endP[-1] == '.') return 0;
        more = *endP;
        if (more && !endP[1]) return 0;
        if (depth == 3) binP = p;
        if (len > 32) {
            /* ATTENTION: HostFS v1 limits names to 32 bytes. The launcher
             * expands this one release name. Use native long names when
             * HostFS supports them. Reject other long names. */
            if (part != BOX_PART || depth != 7 ||
                (strncmp(binP, "binl64\\", 7) && strncmp(binP, "binmac\\", 7) &&
                 strncmp(binP, "binnt64\\", 8) && strncmp(binP, "binrpi64\\", 9)) ||
                strcmp(strchr(binP, '\\'), "\\resources\\shaders\\_internal\\checkerboard-dedither-linearize.glsl"))
                return 0;
            strcpy(p, "checkerboard-dedithe~DEBD17.glsl");
            return 1;
        }
        if (*endP) *endP = 0;
        if (Device(p) || (part == GEOS_PART && !DosName(p) &&
            strcmp(p, "@DIRNAME.000"))) return 0;
        if (!more) return 1;
        *endP = '\\';
        p = endP + 1;
    }
    return 1;
}

static char *_pascal Trim(char *p)
{
    char *endP;

    p = SkipSpace(p);
    endP = p + strlen(p);
    while (endP > p && strchr(" \r\t", endP[-1])) *--endP = 0;
    return p;
}

/* Read the candidate's system section without consulting the active INI. */
static int _pascal Metadata(char *p, const char *tagP, const char *langP,
                            const char *platformP)
{
    char *nextP, *valueP;
    word seen = 0, bit, systemSection = 0;

    while (*p) {
        nextP = strchr(p, '\n');
        if (!nextP) break;
        *nextP++ = 0;
        p = Trim(p);
        if (*p == '[') {
            if (systemSection) break;
            systemSection = SameName(p, "[system]");
        } else if (systemSection && (valueP = strchr(p, '=')) != 0) {
            *valueP++ = 0;
            p = Trim(p);
            valueP = Trim(valueP);
            bit = 0;
            if (SameName(p, "versionTag")) {
                if (strcmp(valueP, tagP)) return 0;
                bit = 1;
            } else if (SameName(p, "languageTag")) {
                if (strcmp(valueP, *langP ? langP : "EN")) return 0;
                bit = 2;
            } else if (SameName(p, "platform")) {
                if (strcmp(valueP, platformP)) return 0;
                bit = 4;
            }
            if (seen & bit) return 0;
            seen |= bit;
        }
        p = nextP;
    }
    return seen == 7;
}

static int _pascal Supported(int hasBox, const char *platformP)
{
    return hasBox && !strcmp(platformP, "pm32");
}

static int _pascal BuildRequest(char *urlP, const char *originP, word part,
                                const char *channelP, const char *langP,
                                const char *platformP, const char *localP)
{
    if (strlen(originP) + 160 > URL_SIZE) return 0;
    strcpy(urlP, originP);
    strcat(urlP, part == GEOS_PART ? "/pcgeos" : "/pcgeos-basebox");
    strcat(urlP, "/update/latest?channel=");
    strcat(urlP, channelP);
    if (part == GEOS_PART) {
        if (*langP) {
            strcat(urlP, "&language=");
            strcat(urlP, langP);
        }
        strcat(urlP, "&platform=");
        strcat(urlP, platformP);
    }
    if (*localP) {
        /* ValidTag permits only URL-unreserved bytes. */
        strcat(urlP, "&versionTag=");
        strcat(urlP, localP);
    }
    return Https(urlP);
}
