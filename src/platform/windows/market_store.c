#include "platform/windows/market_store.h"

#include <windows.h>
#include <stdio.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#define POE_MARKET_RECORD_MAGIC 0x314D3250u
#define POE_MARKET_RECORD_VERSION 1u

static int poe_market_store_path(wchar_t *path, size_t capacity, int create_directory)
{
    DWORD length;
    if (path == NULL || capacity == 0) return 0;
    length = GetEnvironmentVariableW(L"APPDATA", path, (DWORD)capacity);
    if (length == 0 || length >= capacity) return 0;
    if (wcslen(path) + 9 >= capacity) return 0;
    (void)wcscat_s(path, capacity, L"\\Firefog");
    if (create_directory && !CreateDirectoryW(path, NULL) &&
        GetLastError() != ERROR_ALREADY_EXISTS) return 0;
    if (wcslen(path) + 18 >= capacity) return 0;
    (void)wcscat_s(path, capacity, L"\\Poe2PriceChecker");
    if (create_directory && !CreateDirectoryW(path, NULL) &&
        GetLastError() != ERROR_ALREADY_EXISTS) return 0;
    if (wcslen(path) + 27 >= capacity) return 0;
    (void)wcscat_s(path, capacity, L"\\market-observations.bin");
    return 1;
}

static int poe_market_write_field(FILE *file, const void *value, size_t size)
{
    return fwrite(value, 1, size, file) == size;
}

static int poe_market_read_field(FILE *file, void *value, size_t size)
{
    return fread(value, 1, size, file) == size;
}

static int poe_market_write_record(FILE *file, const PoeMarketObservation *item)
{
    const uint32_t magic = POE_MARKET_RECORD_MAGIC;
    const uint32_t version = POE_MARKET_RECORD_VERSION;
    const uint64_t listing_count = (uint64_t)item->listing_count;
    const uint32_t source = (uint32_t)item->source;
    return poe_market_write_field(file, &magic, sizeof(magic)) &&
        poe_market_write_field(file, &version, sizeof(version)) &&
        poe_market_write_field(file, item->league_id, sizeof(item->league_id)) &&
        poe_market_write_field(file, item->query_fingerprint, sizeof(item->query_fingerprint)) &&
        poe_market_write_field(file, item->currency_id, sizeof(item->currency_id)) &&
        poe_market_write_field(file, &item->observed_at_utc, sizeof(item->observed_at_utc)) &&
        poe_market_write_field(file, &item->median_price, sizeof(item->median_price)) &&
        poe_market_write_field(file, &item->lower_quantile, sizeof(item->lower_quantile)) &&
        poe_market_write_field(file, &item->upper_quantile, sizeof(item->upper_quantile)) &&
        poe_market_write_field(file, &listing_count, sizeof(listing_count)) &&
        poe_market_write_field(file, &source, sizeof(source));
}

int poe_market_store_append(const PoeMarketObservation *observation)
{
    wchar_t path[MAX_PATH * 4];
    FILE *file;
    int succeeded;
    if (observation == NULL ||
        memchr(observation->league_id, '\\0', sizeof(observation->league_id)) == NULL ||
        observation->league_id[0] == '\\0' ||
        memchr(observation->query_fingerprint, '\\0', sizeof(observation->query_fingerprint)) == NULL ||
        observation->query_fingerprint[0] == '\\0' ||
        memchr(observation->currency_id, '\\0', sizeof(observation->currency_id)) == NULL ||
        observation->currency_id[0] == '\\0' ||
        !isfinite(observation->median_price) || observation->median_price < 0.0 ||
        !isfinite(observation->lower_quantile) || !isfinite(observation->upper_quantile) ||
        observation->lower_quantile < 0.0 ||
        observation->lower_quantile > observation->median_price ||
        observation->upper_quantile < observation->median_price) return 0;
    if (!poe_market_store_path(path, sizeof(path) / sizeof(path[0]), 1)) return 0;
    file = _wfopen(path, L"ab");
    if (file == NULL) return 0;
    succeeded = poe_market_write_record(file, observation) && fflush(file) == 0;
    if (fclose(file) != 0) succeeded = 0;
    return succeeded;
}

static int poe_market_read_record(FILE *file, PoeMarketObservation *item)
{
    uint32_t magic;
    uint32_t version;
    uint64_t listing_count;
    uint32_t source;
    size_t first = fread(&magic, 1, sizeof(magic), file);
    if (first == 0 && feof(file)) return 0;
    if (first != sizeof(magic) || !poe_market_read_field(file, &version, sizeof(version)) ||
        magic != POE_MARKET_RECORD_MAGIC || version != POE_MARKET_RECORD_VERSION ||
        !poe_market_read_field(file, item->league_id, sizeof(item->league_id)) ||
        !poe_market_read_field(file, item->query_fingerprint, sizeof(item->query_fingerprint)) ||
        !poe_market_read_field(file, item->currency_id, sizeof(item->currency_id)) ||
        !poe_market_read_field(file, &item->observed_at_utc, sizeof(item->observed_at_utc)) ||
        !poe_market_read_field(file, &item->median_price, sizeof(item->median_price)) ||
        !poe_market_read_field(file, &item->lower_quantile, sizeof(item->lower_quantile)) ||
        !poe_market_read_field(file, &item->upper_quantile, sizeof(item->upper_quantile)) ||
        !poe_market_read_field(file, &listing_count, sizeof(listing_count)) ||
        !poe_market_read_field(file, &source, sizeof(source))) return -1;
    if (memchr(item->league_id, '\\0', sizeof(item->league_id)) == NULL ||
        memchr(item->query_fingerprint, '\\0', sizeof(item->query_fingerprint)) == NULL ||
        memchr(item->currency_id, '\\0', sizeof(item->currency_id)) == NULL ||
        !isfinite(item->median_price) || !isfinite(item->lower_quantile) ||
        !isfinite(item->upper_quantile) || item->median_price < 0.0 ||
        item->lower_quantile < 0.0 || item->lower_quantile > item->median_price ||
        item->upper_quantile < item->median_price || listing_count > SIZE_MAX) return -1;
    item->listing_count = (size_t)listing_count;
    item->source = source;
    return 1;
}

int poe_market_store_load(
    PoeMarketObservationCallback callback, void *user_data, size_t *loaded_count)
{
    wchar_t path[MAX_PATH * 4];
    FILE *file;
    PoeMarketObservation item;
    size_t count = 0;
    int record_status;
    if (loaded_count != NULL) *loaded_count = 0;
    if (callback == NULL || !poe_market_store_path(path, sizeof(path) / sizeof(path[0]), 0))
        return 0;
    file = _wfopen(path, L"rb");
    if (file == NULL) return 0;
    while ((record_status = poe_market_read_record(file, &item)) > 0) {
        if (!callback(user_data, &item)) break;
        ++count;
    }
    if (ferror(file) || record_status < 0) {
        fclose(file);
        return 0;
    }
    fclose(file);
    if (loaded_count != NULL) *loaded_count = count;
    return 1;
}
