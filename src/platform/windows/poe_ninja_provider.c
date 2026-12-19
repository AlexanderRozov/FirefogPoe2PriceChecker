#include "platform/windows/poe_ninja_provider.h"

#include <windows.h>
#include <winhttp.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define POE_NINJA_HOST L"poe.ninja"
#define POE_NINJA_LEAGUES_PATH L"/poe2/api/economy/leagues"
#define POE_NINJA_RESPONSE_CAPACITY (128u * 1024u)

static int poe_json_read_string(const char **cursor, const char *end,
    char *destination, size_t capacity)
{
    size_t written = 0;
    const char *p = *cursor;
    if (p >= end || *p != '"' || capacity == 0) return 0;
    ++p;
    while (p < end && *p != '"') {
        unsigned char value = (unsigned char)*p++;
        if (value == '\\') {
            if (p >= end) return 0;
            value = (unsigned char)*p++;
            switch (value) {
            case '"': case '\\': case '/': break;
            case 'b': value = '\b'; break;
            case 'f': value = '\f'; break;
            case 'n': value = '\n'; break;
            case 'r': value = '\r'; break;
            case 't': value = '\t'; break;
            case 'u':
                /* League identifiers and names are currently ASCII. Reject
                   escaped Unicode rather than silently corrupting an ID. */
                return 0;
            default: return 0;
            }
        }
        if (written + 1 >= capacity || value < 0x20) return 0;
        destination[written++] = (char)value;
    }
    if (p >= end || *p != '"') return 0;
    destination[written] = '\0';
    *cursor = p + 1;
    return 1;
}

static const char *poe_json_skip_space(const char *p, const char *end)
{
    while (p < end && (*p == ' ' || *p == '\r' || *p == '\n' || *p == '\t')) ++p;
    return p;
}

static int poe_json_read_member(const char *object, const char *object_end,
    const char *member, char *destination, size_t capacity)
{
    const char *p = object;
    size_t member_length = strlen(member);
    while (p < object_end) {
        char key[64];
        p = poe_json_skip_space(p, object_end);
        if (p >= object_end || *p == '}') break;
        if (*p != '"' || !poe_json_read_string(&p, object_end, key, sizeof(key))) return 0;
        p = poe_json_skip_space(p, object_end);
        if (p >= object_end || *p++ != ':') return 0;
        p = poe_json_skip_space(p, object_end);
        if (strlen(key) == member_length && memcmp(key, member, member_length) == 0)
            return poe_json_read_string(&p, object_end, destination, capacity);
        if (p < object_end && *p == '"') {
            char ignored[256];
            if (!poe_json_read_string(&p, object_end, ignored, sizeof(ignored))) return 0;
        } else {
            while (p < object_end && *p != ',' && *p != '}') ++p;
        }
        p = poe_json_skip_space(p, object_end);
        if (p < object_end && *p == ',') ++p;
    }
    return 0;
}

static int poe_json_parse_leagues(const char *json, size_t length, PoeLeagueCatalog *catalog)
{
    const char *p = json;
    const char *end = json + length;
    if (catalog == NULL) return 0;
    memset(catalog, 0, sizeof(*catalog));
    p = poe_json_skip_space(p, end);
    if (p >= end || *p++ != '[') return 0;
    while (p < end) {
        const char *object_start;
        const char *object_end;
        unsigned int depth = 0;
        int in_string = 0;
        int escaped = 0;
        PoeLeague league;
        p = poe_json_skip_space(p, end);
        if (p < end && *p == ']') break;
        if (p >= end || *p != '{') return 0;
        object_start = ++p;
        object_end = NULL;
        for (; p < end; ++p) {
            if (in_string) {
                if (escaped) escaped = 0;
                else if (*p == '\\') escaped = 1;
                else if (*p == '"') in_string = 0;
                continue;
            }
            if (*p == '"') in_string = 1;
            else if (*p == '{') ++depth;
            else if (*p == '}') {
                if (depth == 0) { object_end = p; break; }
                --depth;
            }
        }
        if (object_end == NULL) return 0;
        memset(&league, 0, sizeof(league));
        if (!poe_json_read_member(object_start, object_end, "id",
                league.id, sizeof(league.id)) ||
            !poe_json_read_member(object_start, object_end, "name",
                league.name, sizeof(league.name))) return 0;
        (void)snprintf(league.realm, sizeof(league.realm), "poe2");
        if (strcmp(league.id, "Standard") == 0 ||
            strcmp(league.id, "Early Access") == 0) {
            league.kind = POE_LEAGUE_PERMANENT;
        } else if (strcmp(league.id, "Hardcore") == 0 ||
            strncmp(league.id, "HC ", 3) == 0) {
            league.kind = POE_LEAGUE_HARDCORE;
        } else {
            league.kind = POE_LEAGUE_CHALLENGE;
        }
        league.is_active = 1;
        if (catalog->count >= POE_LEAGUE_CATALOG_CAPACITY) return 0;
        catalog->entries[catalog->count++] = league;
        p = object_end + 1;
        p = poe_json_skip_space(p, end);
        if (p < end && *p == ',') ++p;
        else if (p < end && *p == ']') break;
        else return 0;
    }
    catalog->refreshed_at_utc = 0;
    catalog->is_valid = 1;
    return poe_league_catalog_validate(catalog);
}

int poe_ninja_league_catalog_provider(void *user_data, PoeLeagueCatalog *catalog)
{
    HINTERNET session = NULL;
    HINTERNET connection = NULL;
    HINTERNET request = NULL;
    char *response = NULL;
    DWORD available = 0;
    DWORD received = 0;
    size_t used = 0;
    int succeeded = 0;
    FILETIME file_time;
    ULARGE_INTEGER timestamp;
    (void)user_data;
    if (catalog == NULL) return 0;

    session = WinHttpOpen(L"FirefogPoe2PriceChecker/0.1 (GitHub: AlexanderRozov/FirefogPoe2PriceChecker)",
        WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS, 0);
    if (session == NULL) goto cleanup;
    (void)WinHttpSetTimeouts(session, 3000, 3000, 5000, 5000);
    connection = WinHttpConnect(session, POE_NINJA_HOST, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (connection == NULL) goto cleanup;
    request = WinHttpOpenRequest(connection, L"GET", POE_NINJA_LEAGUES_PATH,
        NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (request == NULL) goto cleanup;
    if (!WinHttpSendRequest(request, L"Accept: application/json\r\n",
            (DWORD)-1L, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(request, NULL)) goto cleanup;
    {
        DWORD status = 0;
        DWORD status_size = sizeof(status);
        if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                WINHTTP_HEADER_NAME_BY_INDEX, &status, &status_size, WINHTTP_NO_HEADER_INDEX) ||
            status != 200) goto cleanup;
    }
    response = (char *)HeapAlloc(GetProcessHeap(), 0, POE_NINJA_RESPONSE_CAPACITY + 1);
    if (response == NULL) goto cleanup;
    do {
        if (!WinHttpQueryDataAvailable(request, &available)) goto cleanup;
        if (available == 0) break;
        if (used + available > POE_NINJA_RESPONSE_CAPACITY) goto cleanup;
        if (!WinHttpReadData(request, response + used, available, &received) || received == 0)
            goto cleanup;
        used += received;
    } while (available != 0);
    response[used] = '\0';
    if (!poe_json_parse_leagues(response, used, catalog)) goto cleanup;
    GetSystemTimeAsFileTime(&file_time);
    timestamp.LowPart = file_time.dwLowDateTime;
    timestamp.HighPart = file_time.dwHighDateTime;
    catalog->refreshed_at_utc = (uint64_t)(timestamp.QuadPart / 10000000ULL - 11644473600ULL);
    succeeded = 1;

cleanup:
    if (response != NULL) HeapFree(GetProcessHeap(), 0, response);
    if (request != NULL) WinHttpCloseHandle(request);
    if (connection != NULL) WinHttpCloseHandle(connection);
    if (session != NULL) WinHttpCloseHandle(session);
    return succeeded;
}
