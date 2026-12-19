#include "market/trade_service.h"

#include <string.h>

void poe_trade_search_service_init(PoeTradeSearchService *service,
    PoeTradeSearchCallback provider, void *provider_user_data,
    uint64_t minimum_interval_ms, uint64_t cache_ttl_ms)
{
    if (service == NULL) return;
    memset(service, 0, sizeof(*service));
    service->provider = provider;
    service->provider_user_data = provider_user_data;
    service->minimum_interval_ms = minimum_interval_ms;
    service->cache_ttl_ms = cache_ttl_ms;
}

static PoeTradeCacheEntry *poe_trade_cache_find(
    PoeTradeSearchService *service, uint64_t fingerprint, uint64_t now_ms)
{
    size_t index;
    for (index = 0; index < POE_TRADE_CACHE_CAPACITY; ++index) {
        PoeTradeCacheEntry *entry = &service->cache[index];
        if (!entry->valid) continue;
        if (entry->expires_at_ms <= now_ms) {
            memset(entry, 0, sizeof(*entry));
            continue;
        }
        if (entry->query_fingerprint == fingerprint) return entry;
    }
    return NULL;
}

PoeTradeSearchStatus poe_trade_search(
    PoeTradeSearchService *service,
    const PoeItemQuery *query,
    uint64_t now_ms,
    PoeTradeSearchResult *result)
{
    uint64_t fingerprint;
    PoeTradeCacheEntry *cached;
    PoeTradeSearchResult fetched;
    if (service == NULL || result == NULL || !poe_item_query_validate(query))
        return POE_TRADE_SEARCH_INVALID_QUERY;
    fingerprint = poe_item_query_fingerprint(query);
    if (fingerprint == 0) return POE_TRADE_SEARCH_INVALID_QUERY;
    cached = poe_trade_cache_find(service, fingerprint, now_ms);
    if (cached != NULL) {
        *result = cached->result;
        return POE_TRADE_SEARCH_CACHE_HIT;
    }
    if (service->provider == NULL) return POE_TRADE_SEARCH_PROVIDER_ERROR;
    if (service->has_sent_request && now_ms >= service->last_request_at_ms &&
        now_ms - service->last_request_at_ms < service->minimum_interval_ms)
        return POE_TRADE_SEARCH_RATE_LIMITED;

    memset(&fetched, 0, sizeof(fetched));
    service->last_request_at_ms = now_ms;
    service->has_sent_request = 1;
    if (!service->provider(service->provider_user_data, query, &fetched))
        return POE_TRADE_SEARCH_PROVIDER_ERROR;
    if (memchr(fetched.trade_url, '\\0', sizeof(fetched.trade_url)) == NULL ||
        memchr(fetched.search_id, '\\0', sizeof(fetched.search_id)) == NULL ||
        strncmp(fetched.trade_url, "https://", 8) != 0 ||
        fetched.search_id[0] == '\\0')
        return POE_TRADE_SEARCH_PROVIDER_ERROR;

    *result = fetched;
    if (service->cache_ttl_ms != 0) {
        PoeTradeCacheEntry *entry = &service->cache[service->next_cache_slot];
        service->next_cache_slot = (service->next_cache_slot + 1) % POE_TRADE_CACHE_CAPACITY;
        memset(entry, 0, sizeof(*entry));
        entry->query_fingerprint = fingerprint;
        entry->expires_at_ms = now_ms + service->cache_ttl_ms;
        if (entry->expires_at_ms < now_ms) entry->expires_at_ms = UINT64_MAX;
        entry->result = fetched;
        entry->valid = 1;
    }
    return POE_TRADE_SEARCH_OK;
}
