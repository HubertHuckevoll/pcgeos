/* Leave one extra byte to detect a truncated DOS environment value. */
#define TAG_SIZE 34
#define URL_SIZE 1024
#define GEOS_PART 1
#define BOX_PART 2

typedef enum {
    OFFER_INVALID, OFFER_OK, NO_PLATFORM, WRONG_PLATFORM, WRONG_LANGUAGE,
    NO_CHANNEL, NO_LANGUAGE, BAD_DEPENDENCY
} OfferResult;

typedef struct {
    char tag[TAG_SIZE];
    char url[URL_SIZE];
} Package;

typedef struct {
    Package geo, box;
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

static int _pascal DosName(const char *p)
{
    const char *dotP = strchr(p, '.');

    if (!AlphaNum(*p) || Device(p)) return 0;
    if (!dotP) return strlen(p) <= 8;
    return dotP - p <= 8 && dotP[1] && strlen(dotP + 1) <= 3 &&
           !strchr(dotP + 1, '.');
}

static int _pascal ValidTag(const char *tagP, word part)
{
    word i;

    if (!AlphaNum(*tagP)) return 0;
    for (i = 0; tagP[i]; i++) {
        if (i >= 32 || (!AlphaNum(tagP[i]) && !strchr("._-", tagP[i]))) return 0;
    }
    if (tagP[i-1] == '.') return 0;
    return part == GEOS_PART ? DosName(tagP) : !Device(tagP);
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

/* Only PC/GEOS can start an update. A null box tag means native DOS. */
static word _pascal UpdateParts(const Offer *offerP, const char *geoP,
                                const char *boxP)
{
    if (!*offerP->geo.tag || !strcmp(offerP->geo.tag, geoP)) return 0;
    if (boxP && strcmp(offerP->box.tag, boxP)) return GEOS_PART | BOX_PART;
    return GEOS_PART;
}

/* Parse one flat response. Skip build numbers without a 16-bit conversion. */
static OfferResult _pascal ParseOffer(char *p, const char *langP,
                                      const char *boxP, Offer *offerP)
{
    enum { TAG = 1, URL = 2, LANG = 4, PLATFORM = 8, BOX_TAG = 16,
           BOX_URL = 32, ERROR_FIELD = 64, BUILD = 128, BOX_BUILD = 256 };
    char *keyP, *valueP, *tagP = (void*)0, *urlP = (void*)0;
    char *boxTagP = (void*)0, *boxUrlP = (void*)0;
    word seen = 0, bit;
    int wrongPlatform = 0, wrongLanguage = 0, unavailable = 0;

    *offerP->geo.tag = *offerP->geo.url = 0;
    *offerP->box.tag = *offerP->box.url = 0;
    p = SkipSpace(p);
    if (*p++ != '{') return OFFER_INVALID;
    for (;;) {
        keyP = JsonString(&p);
        if (!keyP || *p++ != ':') return OFFER_INVALID;
        p = SkipSpace(p);
        bit = 0;
        if (!strcmp(keyP, "buildNo")) bit = BUILD;
        else if (!strcmp(keyP, "buildNoBasebox")) bit = BOX_BUILD;
        if (bit) {
            if (*p < '0' || *p > '9') return OFFER_INVALID;
            if (*p == '0') p++;
            else while (*p >= '0' && *p <= '9') p++;
            p = SkipSpace(p);
        } else {
            valueP = JsonString(&p);
            if (!valueP) return OFFER_INVALID;
            if (!strcmp(keyP, "versionTag")) {
                tagP = valueP;
                bit = TAG;
            } else if (!strcmp(keyP, "url")) {
                urlP = valueP;
                bit = URL;
            } else if (!strcmp(keyP, "language")) {
                wrongLanguage = !SameName(valueP, *langP ? langP : "EN");
                bit = LANG;
            } else if (!strcmp(keyP, "platform")) {
                wrongPlatform = strcmp(valueP, "pm32");
                bit = PLATFORM;
            } else if (!strcmp(keyP, "versionTagBasebox")) {
                boxTagP = valueP;
                bit = BOX_TAG;
            } else if (!strcmp(keyP, "urlBasebox")) {
                boxUrlP = valueP;
                bit = BOX_URL;
            } else if (!strcmp(keyP, "error")) {
                unavailable = !strcmp(valueP, "unknown channel or language");
                bit = ERROR_FIELD;
            }
        }
        if (seen & bit) return OFFER_INVALID;
        seen |= bit;
        if (*p == '}') break;
        if (*p++ != ',') return OFFER_INVALID;
    }
    if (*SkipSpace(p + 1)) return OFFER_INVALID;
    if (seen & ERROR_FIELD) return unavailable ? NO_CHANNEL : OFFER_INVALID;
    if (!tagP || !ValidTag(tagP, GEOS_PART)) return OFFER_INVALID;

    /* Keep a valid tag visible even if installation is blocked. */
    strcpy(offerP->geo.tag, tagP);
    if (!(seen & PLATFORM)) return NO_PLATFORM;
    if (wrongPlatform) return WRONG_PLATFORM;
    if (!(seen & LANG)) return NO_LANGUAGE;
    if (wrongLanguage) return WRONG_LANGUAGE;
    if (!urlP || !Https(urlP)) return OFFER_INVALID;
    if (boxP) {
        if (!boxTagP || !ValidTag(boxTagP, BOX_PART)) return BAD_DEPENDENCY;
        if (strcmp(boxTagP, boxP)) {
            if (!boxUrlP || !Https(boxUrlP)) return BAD_DEPENDENCY;
            strcpy(offerP->box.url, boxUrlP);
        }
        strcpy(offerP->box.tag, boxTagP);
    }
    strcpy(offerP->geo.url, urlP);
    return OFFER_OK;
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
static OfferResult _pascal Metadata(char *p, const char *tagP, const char *langP,
                            const char *platformP)
{
    char *nextP, *valueP;
    word seen = 0, bit, systemSection = 0;
    OfferResult result = OFFER_OK;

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
                if (strcmp(valueP, tagP)) return OFFER_INVALID;
                bit = 1;
            } else if (SameName(p, "languageTag")) {
                if (strcmp(valueP, *langP ? langP : "EN")) result = WRONG_LANGUAGE;
                bit = 2;
            } else if (SameName(p, "platform")) {
                if (strcmp(valueP, platformP)) result = WRONG_PLATFORM;
                bit = 4;
            }
            if (seen & bit) return OFFER_INVALID;
            seen |= bit;
        }
        p = nextP;
    }
    if (!(seen & 1)) return OFFER_INVALID;
    if (!(seen & 4)) return NO_PLATFORM;
    if (!(seen & 2)) return NO_LANGUAGE;
    return result;
}

static int _pascal Supported(int hasBox, const char *platformP)
{
    return hasBox && !strcmp(platformP, "pm32");
}

static int _pascal BuildRequest(char *urlP, const char *originP,
                                const char *channelP, const char *langP,
                                const char *platformP, const char *localP)
{
    if (strlen(originP) + 160 > URL_SIZE) return 0;
    strcpy(urlP, originP);
    strcat(urlP, "/pcgeos/update/latest?channel=");
    strcat(urlP, channelP);
    if (*langP) {
        strcat(urlP, "&language=");
        strcat(urlP, langP);
    }
    strcat(urlP, "&platform=");
    strcat(urlP, platformP);
    if (*localP) {
        /* ValidTag permits only URL-unreserved bytes. */
        strcat(urlP, "&versionTag=");
        strcat(urlP, localP);
    }
    return Https(urlP);
}
