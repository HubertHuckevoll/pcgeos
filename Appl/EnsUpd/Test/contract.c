/* Compile with wcl386 -bt=linux -i="$WATCOM/lh" -q contract.c. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

typedef unsigned short word;
typedef unsigned long dword;
#include "../contract.h"

static Offer offer;
static char url[URL_SIZE];

int main(void)
{
    char good[] = "{\"versionTag\":\"6.0-beta1\",\"url\":\"https://test/one\","
                  "\"hash\":\"\",\"channel\":\"release\",\"platform\":\"pm32\"}";
    char bad[] = "{\"channel\":\"release\",\"channel\":\"release\","
                 "\"url\":\"https://test/two\",\"hash\":\"\",\"versionTag\":\"2\"}";
    char ini[] = "[system]\r\nversionTag = GEOS1\r\nlanguageTag=EN\r\nplatform=pm32\r\n";
    char wrong[] = "[system]\nversionTag=GEOS1\nlanguageTag=DE\nplatform=pm32\n";
    char preview[] = "{\"versionTag\":\"6.0.1\",\"url\":\"https://test/one\","
                     "\"hash\":\"\",\"channel\":\"beta\"}";
    char mismatch[] = "{\"versionTag\":\"6.0.1\",\"url\":\"https://test/one\","
                      "\"hash\":\"\",\"channel\":\"beta\",\"platform\":\"pm16\"}";
    char path[200];

    assert(!Supported(1, "rm16") && !Supported(1, "pm16"));
    assert(!Supported(0, "pm32") && !Supported(1, ""));
    assert(Supported(1, "pm32"));
    assert(ValidTag("beta-2.2", BOX_PART) && !ValidTag("BLD285", BOX_PART));
    assert(!ValidTag("COM1.ini", BOX_PART) && !ValidTag("NO-TAG", GEOS_PART));
    assert(!ValidTag("bad.", BOX_PART) && !ValidTag("bad/dir", GEOS_PART));
    assert(!Https("http://test/x") && !Https("https://a@b/x"));
    assert(!Https("https://test/x\r\n") && Https("https://test:8443/x?a=b"));
    assert(BuildRequest(url, "https://test", GEOS_PART, "beta", "", "pm32", ""));
    assert(!strcmp(url, "https://test/pcgeos/update/latest?channel=beta&platform=pm32"));
    assert(BuildRequest(url, "https://test", GEOS_PART, "latest", "DE", "pm32", "GEOS1"));
    assert(!strcmp(url, "https://test/pcgeos/update/latest?channel=latest"
                        "&language=DE&platform=pm32&versionTag=GEOS1"));
    assert(BuildRequest(url, "https://test", BOX_PART, "release", "", "", "BBX2"));
    assert(!strcmp(url, "https://test/pcgeos-basebox/update/latest?channel=release&versionTag=BBX2"));
    assert(ParseOffer(good, "release", GEOS_PART, &offer));
    assert(!strcmp(offer.tag, "6.0-beta1") && !strcmp(offer.url, "https://test/one"));
    assert(!ParseOffer(preview, "beta", GEOS_PART, &offer));
    assert(!strcmp(offer.tag, "6.0.1") && !*offer.url);
    assert(!ParseOffer(mismatch, "beta", GEOS_PART, &offer));
    assert(!*offer.tag && !*offer.url);
    strcpy(path, "FREEGEOS\\600BETA\\BOOT");
    assert(BuildLabel(path) && !strcmp(path, "600BETA (NO-TAG)"));
    strcpy(path, "FREEGEOS\\..\\BOOT");
    assert(!BuildLabel(path));
    assert(!ParseOffer(bad, "release", BOX_PART, &offer));
    assert(Metadata(ini, "GEOS1", "", "pm32"));
    assert(!Metadata(wrong, "GEOS1", "", "pm32"));
    strcpy(path, "BASEBOX/foo/../outside");
    assert(!SafePath(path, BOX_PART));
    strcpy(path, "BASEBOX/foo/");
    assert(!SafePath(path, BOX_PART));
    strcpy(path, "BASEBOX/foo/checkerboard-dedither-linearize.glsl");
    assert(!SafePath(path, BOX_PART));
    strcpy(path, "FREEGEOS/GEOS1/BOOT/NET.INI");
    assert(SafePath(path, GEOS_PART));
    assert(!strcmp(path, "FREEGEOS\\GEOS1\\BOOT\\NET.INI"));
    puts("PASS: session, requests, offers, metadata and paths");
    return 0;
}
