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

static OfferResult _pascal Parse(const char *jsonP, const char *langP, const char *boxP)
{
    static char data[1024];

    assert(strlen(jsonP) < sizeof(data));
    return ParseOffer(strcpy(data, jsonP), langP, boxP, &offer);
}

#define GEO "\"versionTag\":\"600BETA1\",\"url\":\"https://test/geo\""
#define COMPAT "\"language\":\"en\",\"platform\":\"pm32\""
#define BOX "\"versionTagBasebox\":\"202\",\"urlBasebox\":\"https://test/box\""

int main(void)
{
    static const char *tags[] = {"600", "600BETA1", "BLD1765"};
    char ini[] = "[system]\r\nversionTag=600\r\nlanguageTag=EN\r\nplatform=pm32\r\n";
    char wrong[] = "[system]\nversionTag=600\nlanguageTag=DE\nplatform=pm32\n";
    char missing[] = "[system]\nversionTag=600\nlanguageTag=EN\n";
    char other[] = "[system]\nversionTag=600\nlanguageTag=EN\nplatform=pm16\n";
    char noLang[] = "[system]\nversionTag=600\nplatform=pm32\n";
    char badTag[] = "[system]\nversionTag=600\nlanguageTag=EN\nplatform=pm32\n";
    char path[200];
    int i, j;

    assert(!Supported(1, "rm16") && !Supported(1, "pm16"));
    assert(!Supported(0, "pm32") && Supported(1, "pm32"));
    assert(ValidTag("BLD573", BOX_PART) && ValidTag("600BETA1", GEOS_PART));
    assert(!ValidTag("COM1.ini", BOX_PART) && !ValidTag("123456789", GEOS_PART));
    assert(!ValidTag("bad.", BOX_PART) && !ValidTag("bad/dir", GEOS_PART));
    assert(!Https("http://test/x") && !Https("https://a@b/x"));
    assert(!Https("https://test/x\r\n") && Https("https://test:8443/x?a=b"));
    assert(BuildRequest(url, "https://test", "beta", "", "pm32", ""));
    assert(!strcmp(url, "https://test/pcgeos/update/latest?channel=beta&platform=pm32"));
    assert(BuildRequest(url, "https://test", "latest", "DE", "pm32", "600"));
    assert(!strcmp(url, "https://test/pcgeos/update/latest?channel=latest"
                        "&language=DE&platform=pm32&versionTag=600"));

    assert(Parse("{\"buildNoBasebox\":573," BOX "," COMPAT ","
                 "\"buildNo\":123456789012345," GEO "}", "EN", "BLD573") == OFFER_OK);
    assert(!strcmp(offer.geo.url, "https://test/geo"));
    assert(!strcmp(offer.box.url, "https://test/box"));
    assert(!strcmp(offer.geo.tag, "600BETA1") && !strcmp(offer.box.tag, "202"));
    assert(UpdateParts(&offer, "", "") == 3);
    for (i = 0; i < 3; i++) {
        strcpy(offer.geo.tag, tags[i]);
        for (j = 0; j < 3; j++) {
            assert(UpdateParts(&offer, tags[j], "202") == (i == j ? 0 : 1));
            assert(UpdateParts(&offer, tags[j], "BLD573") == (i == j ? 0 : 3));
            assert(UpdateParts(&offer, tags[j], NULL) == (i == j ? 0 : 1));
        }
    }

    assert(Parse("{" GEO "," COMPAT "}", "", NULL) == OFFER_OK);
    assert(Parse("{" GEO "," COMPAT "}", "", "202") == BAD_DEPENDENCY);
    assert(Parse("{" GEO "," COMPAT ",\"versionTagBasebox\":\"202\"}", "", "202") == OFFER_OK);
    assert(!*offer.box.url && UpdateParts(&offer, "600", "202") == 1);
    assert(Parse("{" GEO "," COMPAT ",\"versionTagBasebox\":\"202\"}", "", "") == BAD_DEPENDENCY);
    assert(Parse("{" GEO "," COMPAT ",\"versionTagBasebox\":\"BLD573\","
                 "\"urlBasebox\":\"http://test/box\"}", "", "202") == BAD_DEPENDENCY);
    assert(Parse("{" GEO "," COMPAT "}", "DE", NULL) == WRONG_LANGUAGE);
    assert(Parse("{" GEO ",\"platform\":\"pm16\"}", "", NULL) == WRONG_PLATFORM);
    assert(Parse("{" GEO ",\"platform\":\"pm32\"}", "", NULL) == NO_LANGUAGE);
    assert(Parse("{" GEO "}", "", NULL) == NO_PLATFORM);
    assert(!strcmp(offer.geo.tag, "600BETA1") && !*offer.geo.url);
    assert(Parse("{" GEO "," GEO "}", "", NULL) == OFFER_INVALID);
    assert(!*offer.geo.tag);
    assert(Parse("{" GEO ",\"buildNo\":12x}", "", NULL) == OFFER_INVALID);
    assert(Parse("{\"error\":\"unknown channel or language\"}", "", NULL) == NO_CHANNEL);

    assert(Metadata(missing, "600", "", "pm32") == NO_PLATFORM);
    assert(Metadata(other, "600", "", "pm32") == WRONG_PLATFORM);
    assert(Metadata(noLang, "600", "", "pm32") == NO_LANGUAGE);
    assert(Metadata(ini, "600", "", "pm32") == OFFER_OK);
    assert(Metadata(wrong, "600", "", "pm32") == WRONG_LANGUAGE);
    assert(Metadata(badTag, "600BETA1", "", "pm32") == OFFER_INVALID);
    strcpy(path, "BASEBOX/foo/../outside");
    assert(!SafePath(path, BOX_PART));
    strcpy(path, "BASEBOX/foo/");
    assert(!SafePath(path, BOX_PART));
    strcpy(path, "BASEBOX/foo/checkerboard-dedither-linearize.glsl");
    assert(!SafePath(path, BOX_PART));
    strcpy(path, "FREEGEOS/600/BOOT/NET.INI");
    assert(SafePath(path, GEOS_PART));
    assert(!strcmp(path, "FREEGEOS\\600\\BOOT\\NET.INI"));
    puts("PASS: session, package selection, requests, offers, metadata and paths");
    return 0;
}
