#ifndef POE_MARKET_H
#define POE_MARKET_H

#include <stddef.h>
#include <stdint.h>

#define POE_LEAGUE_ID_CAPACITY 96
#define POE_LEAGUE_NAME_CAPACITY 128
#define POE_LEAGUE_CATALOG_CAPACITY 64
#define POE_QUERY_TEXT_CAPACITY 160
#define POE_QUERY_STAT_CAPACITY 32
#define POE_QUERY_STAT_ID_CAPACITY 96
#define POE_QUERY_CURRENCY_CAPACITY 24
#define POE_MARKET_OBSERVATION_CAPACITY 512

typedef enum PoeLeagueKind {
    POE_LEAGUE_PERMANENT = 0,
    POE_LEAGUE_CHALLENGE,
    POE_LEAGUE_HARDCORE,
    POE_LEAGUE_OTHER
} PoeLeagueKind;

typedef struct PoeLeague {
    char id[POE_LEAGUE_ID_CAPACITY];
    char name[POE_LEAGUE_NAME_CAPACITY];
    char realm[16];
    PoeLeagueKind kind;
    int is_active;
} PoeLeague;

typedef struct PoeLeagueCatalog {
    PoeLeague entries[POE_LEAGUE_CATALOG_CAPACITY];
    size_t count;
    uint64_t refreshed_at_utc;
    int is_valid;
} PoeLeagueCatalog;

typedef enum PoeItemCategory {
    POE_ITEM_CATEGORY_ANY = 0,
    POE_ITEM_CATEGORY_WEAPON,
    POE_ITEM_CATEGORY_ARMOUR,
    POE_ITEM_CATEGORY_ACCESSORY,
    POE_ITEM_CATEGORY_FLASK,
    POE_ITEM_CATEGORY_GEM,
    POE_ITEM_CATEGORY_MAP,
    POE_ITEM_CATEGORY_CURRENCY,
    POE_ITEM_CATEGORY_UNIQUE
} PoeItemCategory;

typedef enum PoeStatGroup {
    POE_STAT_EXPLICIT = 0,
    POE_STAT_IMPLICIT,
    POE_STAT_ENCHANT,
    POE_STAT_RUNE,
    POE_STAT_PSEUDO
} PoeStatGroup;

typedef struct PoeStatFilter {
    char id[POE_QUERY_STAT_ID_CAPACITY];
    PoeStatGroup group;
    double minimum;
    double maximum;
    int has_minimum;
    int has_maximum;
    int enabled;
} PoeStatFilter;

typedef struct PoeItemQuery {
    char league_id[POE_LEAGUE_ID_CAPACITY];
    char name[POE_QUERY_TEXT_CAPACITY];
    char base_type[POE_QUERY_TEXT_CAPACITY];
    char category_id[POE_QUERY_TEXT_CAPACITY];
    char currency_id[POE_QUERY_CURRENCY_CAPACITY];
    PoeItemCategory category;
    int rarity;
    int item_level_min;
    int item_level_max;
    int has_item_level_min;
    int has_item_level_max;
    PoeStatFilter stats[POE_QUERY_STAT_CAPACITY];
    size_t stat_count;
} PoeItemQuery;

typedef struct PoeMarketObservation {
    char league_id[POE_LEAGUE_ID_CAPACITY];
    char query_fingerprint[17];
    char currency_id[POE_QUERY_CURRENCY_CAPACITY];
    uint64_t observed_at_utc;
    double median_price;
    double lower_quantile;
    double upper_quantile;
    size_t listing_count;
    unsigned int source;
} PoeMarketObservation;

typedef struct PoePriceAnalytics {
    double median_price;
    double lower_quantile;
    double upper_quantile;
    double minimum_price;
    double maximum_price;
    double absolute_change;
    double percentage_change;
    size_t sample_count;
    size_t listing_count;
    int has_previous_period;
    int is_low_confidence;
} PoePriceAnalytics;

typedef struct PoeTradeSearchResult {
    char search_id[96];
    char trade_url[512];
    size_t total;
    uint64_t fetched_at_utc;
} PoeTradeSearchResult;

typedef int (*PoeTradeSearchCallback)(
    void *user_data,
    const PoeItemQuery *query,
    PoeTradeSearchResult *result);

int poe_league_catalog_validate(const PoeLeagueCatalog *catalog);
const PoeLeague *poe_league_find(const PoeLeagueCatalog *catalog, const char *league_id);
int poe_league_cache_key(char *destination, size_t capacity,
    const char *league_id, const char *resource_key);

int poe_item_query_validate(const PoeItemQuery *query);
uint64_t poe_item_query_fingerprint(const PoeItemQuery *query);
int poe_market_analytics_calculate(
    const PoeMarketObservation *observations,
    size_t observation_count,
    const PoeMarketObservation *previous_period,
    size_t previous_count,
    PoePriceAnalytics *analytics);

#endif
