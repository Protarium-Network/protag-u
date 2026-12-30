#include "main.h"
#include <cctype>
#include <cstring>
#include <curl/curl.h>
#include <malloc.h>
#include <mutex>
#include <nn/acp/title.h>
#include <utils/logger.h>
#include <wups.h>


#ifndef SERVER
#define SERVER "tag.protarium.online"
#endif

WUPS_PLUGIN_NAME("ProTag U");
WUPS_PLUGIN_DESCRIPTION("Display the last played titles on your Protag.");
WUPS_PLUGIN_VERSION(VERSION_FULL);
WUPS_PLUGIN_AUTHOR("t0g3pii, WiiLink former RiiConnect24, WiiDatabase.de");
WUPS_PLUGIN_LICENSE("GPLv3");

WUPS_USE_WUT_DEVOPTAB();

char key[129];
uint64_t title_id;

// Titles that start a Wii or GameCube game have the first four characters of its ID in
// meta.xml, whatever their own title ID is. The makers of injects (UWUVCI, TeconMoon) fill
// it in too. Returns 0 when there is none.
static uint32_t get_wii_id(uint64_t titleId) {
    // needs to be aligned to 0x40 for IOSU
    auto *meta = (ACPMetaXml *) memalign(0x40, sizeof(ACPMetaXml));
    if (!meta) {
        DEBUG_FUNCTION_LINE("Allocation of meta failed!");
        return 0;
    }

    uint32_t id = 0;
    if (ACPGetTitleMetaXml(titleId, meta) == ACPResult::ACP_RESULT_SUCCESS) {
        id = meta->reserved_flag2;
    }
    free(meta);

    for (int shift = 0; shift < 32; shift += 8) {
        const char c = (char) (id >> shift);
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) {
            return 0;
        }
    }
    return id;
}

INITIALIZE_PLUGIN() {
    initLogging();

    DEBUG_FUNCTION_LINE("Initializing");

    FILE *fp = fopen("fs:/vol/external01/wiiu/protag.txt", "r");
    if (!fp) {
        DEBUG_FUNCTION_LINE("protag.txt not found in SD://wiiu/protag.txt");
        return;
    }
    size_t length = fread(key, 1, sizeof(key) - 1, fp);
    fclose(fp);
    // Text editors like to add an empty line
    while (length > 0 && isspace((unsigned char) key[length - 1])) {
        length--;
    }
    key[length] = '\0';

    deinitLogging();
}

ON_APPLICATION_START() {
    initLogging();
}

ON_APPLICATION_ENDS() {
    deinitLogging();
}

DECL_FUNCTION(int32_t, ACPCheckTitleLaunchByTitleListTypeEx,
              MCPTitleListType *title, uint32_t u2) {
    DEBUG_FUNCTION_LINE("TitleID: %016llX", title->titleId);

    if (strlen(key) != 0) {
        title_id = title->titleId;
    }

    return real_ACPCheckTitleLaunchByTitleListTypeEx(title, u2);
}

WUPS_MUST_REPLACE(ACPCheckTitleLaunchByTitleListTypeEx,
                  WUPS_LOADER_LIBRARY_NN_ACP,
                  ACPCheckTitleLaunchByTitleListTypeEx);

ON_APPLICATION_REQUESTS_EXIT() {
    initLogging();

    DEBUG_FUNCTION_LINE("ON_APPLICATION_REQUESTS_EXIT called");

    if (strlen(key) == 0) {
        DEBUG_FUNCTION_LINE("Key not loaded, so ignoring.");
        return;
    } else if (title_id == 0) {
        DEBUG_FUNCTION_LINE("Title ID is not set, so ignoring.");
        return;
    }

    char tagURL[256];
    char TID[17];

    uint32_t title_type     = title_id >> 32;
    uint16_t title_gid_high = (title_id >> 16) & 0xffff;
    uint32_t wii_id         = 0;

    if (title_type == 0x00050000 || title_type == 0x00050002) {
        wii_id = get_wii_id(title_id);
    }

    if (title_type == 0x00050002 && wii_id != 0) {
        // transform it to (TeconMoon's) vc injection id format
        sprintf(TID, "%08X%08X", title_type, wii_id);
    } else { // normal wiiu tid
        sprintf(TID, "%016llX", title_id);
    }

    if (title_type == 0x00050000 || // normal wii u titles
        wii_id != 0 ||
        // (TeconMoon's) vc injections
        // should exclude all demos accroding to
        // https://wiiubrew.org/w/index.php?title=Title_database&oldid=3473#00050002:_Kiosk_Interactive_Demo_and_eShop_Demo
        (title_type == 0x00050002 &&
         (title_gid_high < 0x1010 || title_gid_high > 0x1021))) {
        snprintf(tagURL, sizeof(tagURL), "http://%s/wiiu?game=%s&key=%s", SERVER,
                 TID, key);
        if (wii_id != 0) {
            const size_t used = strlen(tagURL);
            snprintf(tagURL + used, sizeof(tagURL) - used, "&wii=%c%c%c%c",
                     (char) (wii_id >> 24), (char) (wii_id >> 16),
                     (char) (wii_id >> 8), (char) wii_id);
        }

        DEBUG_FUNCTION_LINE_VERBOSE("Tag URL is %s", tagURL);
        DEBUG_FUNCTION_LINE("Contacting Protag");

        CURL *curl = curl_easy_init();
        CURLcode ec;
        curl_easy_setopt(curl, CURLOPT_URL, tagURL);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L);
        ec = curl_easy_perform(curl);
        if (ec != CURLE_OK) {
            DEBUG_FUNCTION_LINE("curl failed with exit code %s",
                                curl_easy_strerror(ec));
        } else {
            DEBUG_FUNCTION_LINE("Protag updated");
        }
        curl_easy_cleanup(curl);
    }

    title_id = 0;
    deinitLogging();
}
