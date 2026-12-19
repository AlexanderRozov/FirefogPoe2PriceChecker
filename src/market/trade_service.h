#ifndef POE_TRADE_SERVICE_H
#define POE_TRADE_SERVICE_H

#include "market/market.h"

#define POE_TRADE_CACHE_CAPACITY 32

typedef enum PoeTradeSearchStatus {
    POE_TRADE_SEARCH_OK = 0,
    POE_TRADE_SEARCH_CACHE_HIT,
    POE_TRADE_SEARCH_RATE_LIMITED,
    POE_TRADE_SEARCH_PROVIDER_ERROR,
    POE_TRADE_SEARCH_INVALID_QUERY
} PoeTradeSearchStatus;

typedef struct PoeTradeCacheEntry {
    uint64_t query_fingerprint;
    uint64_t expires_at_ms;
    PoeTradeSearchResult result;
    int valid;
} PoeTradeCacheEntry;

typedef struct PoeTradeSearchService {
    PoeTradeSearchCallback provider;
    void *provider_user_data;
    PoeTradeCacheEntry cache[POE_TRADE_CACHE_CAPACITY];
    size_t next_cache_slot;
    uint64_t last_request_at_ms;
    uint64_t minimum_interval_ms;
    uint64_t cache_ttl_ms;
    int has_sent_request;
} PoeTradeSearchService;

void poe_trade_search_service_init(PoeTradeSearchService *service,
    PoeTradeSearchCallback provider, void *provider_user_data,
    uint64_t minimum_interval_ms, uint64_t cache_ttl_ms);
PoeTradeSearchStatus poe_trade_search(
    PoeTradeSearchService *service,
    const PoeItemQuery *query,
    uint64_t now_ms,
    PoeTradeSearchResult *result);

#endif
