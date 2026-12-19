#include "market/market.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int poe_market_text_is_valid(const char *value, size_t capacity, int allow_empty)
{
    const char *terminator;
    if (value == NULL || capacity == 0) return 0;
    terminator = (const char *)memchr(value, '\\0', capacity);
    if (terminator == NULL) return 0;
    return allow_empty || terminator != value;
}

int poe_league_catalog_validate(const PoeLeagueCatalog *catalog)
{
    size_t index;
    if (catalog == NULL || !catalog->is_valid ||
        catalog->count == 0 || catalog->count > POE_LEAGUE_CATALOG_CAPACITY) return 0;
    for (index = 0; index < catalog->count; ++index) {
        size_t other;
        const PoeLeague *league = &catalog->entries[index];
        if (!poe_market_text_is_valid(league->id, sizeof(league->id), 0) ||
            !poe_market_text_is_valid(league->name, sizeof(league->name), 0) ||
            !poe_market_text_is_valid(league->realm, sizeof(league->realm), 0) ||
            league->kind < POE_LEAGUE_PERMANENT || league->kind > POE_LEAGUE_OTHER ||
            (league->is_active != 0 && league->is_active != 1)) return 0;
        for (other = index + 1; other < catalog->count; ++other)
            if (strcmp(league->id, catalog->entries[other].id) == 0) return 0;
    }
    return 1;
}

const PoeLeague *poe_league_find(const PoeLeagueCatalog *catalog, const char *league_id)
{
    size_t index;
    if (catalog == NULL || !poe_market_text_is_valid(league_id, POE_LEAGUE_ID_CAPACITY, 0) ||
        catalog->count > POE_LEAGUE_CATALOG_CAPACITY) return NULL;
    for (index = 0; index < catalog->count; ++index)
        if (strcmp(catalog->entries[index].id, league_id) == 0)
            return &catalog->entries[index];
    return NULL;
}

int poe_league_cache_key(char *destination, size_t capacity,
    const char *league_id, const char *resource_key)
{
    int written;
    if (destination == NULL || capacity == 0 ||
        !poe_market_text_is_valid(league_id, POE_LEAGUE_ID_CAPACITY, 0) ||
        !poe_market_text_is_valid(resource_key, capacity, 0)) return 0;
    written = snprintf(destination, capacity, "%s:%s", league_id, resource_key);
    return written >= 0 && (size_t)written < capacity;
}

int poe_item_query_validate(const PoeItemQuery *query)
{
    size_t index;
    if (query == NULL ||
        !poe_market_text_is_valid(query->league_id, sizeof(query->league_id), 0) ||
        !poe_market_text_is_valid(query->name, sizeof(query->name), 1) ||
        !poe_market_text_is_valid(query->base_type, sizeof(query->base_type), 1) ||
        !poe_market_text_is_valid(query->category_id, sizeof(query->category_id), 1) ||
        !poe_market_text_is_valid(query->currency_id, sizeof(query->currency_id), 1) ||
        query->category < POE_ITEM_CATEGORY_ANY || query->category > POE_ITEM_CATEGORY_UNIQUE ||
        query->stat_count > POE_QUERY_STAT_CAPACITY) return 0;
    if (query->has_item_level_min && query->item_level_min < 0) return 0;
    if (query->has_item_level_max && query->item_level_max < 0) return 0;
    if (query->has_item_level_min && query->has_item_level_max &&
        query->item_level_min > query->item_level_max) return 0;
    for (index = 0; index < query->stat_count; ++index) {
        const PoeStatFilter *stat = &query->stats[index];
        if (!poe_market_text_is_valid(stat->id, sizeof(stat->id), 0) ||
            stat->group < POE_STAT_EXPLICIT || stat->group > POE_STAT_PSEUDO ||
            (stat->has_minimum && !isfinite(stat->minimum)) ||
            (stat->has_maximum && !isfinite(stat->maximum)) ||
            (stat->has_minimum && stat->has_maximum && stat->minimum > stat->maximum))
            return 0;
    }
    return 1;
}

static uint64_t poe_market_hash_bytes(uint64_t hash, const void *data, size_t size)
{
    const unsigned char *bytes = (const unsigned char *)data;
    size_t index;
    for (index = 0; index < size; ++index) {
        hash ^= bytes[index];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

static uint64_t poe_market_hash_string(uint64_t hash, const char *value)
{
    return poe_market_hash_bytes(hash, value, strlen(value) + 1);
}

uint64_t poe_item_query_fingerprint(const PoeItemQuery *query)
{
    uint64_t hash = UINT64_C(14695981039346656037);
    size_t index;
    if (!poe_item_query_validate(query)) return 0;
    hash = poe_market_hash_string(hash, query->league_id);
    hash = poe_market_hash_string(hash, query->name);
    hash = poe_market_hash_string(hash, query->base_type);
    hash = poe_market_hash_string(hash, query->category_id);
    hash = poe_market_hash_string(hash, query->currency_id);
    hash = poe_market_hash_bytes(hash, &query->category, sizeof(query->category));
    hash = poe_market_hash_bytes(hash, &query->rarity, sizeof(query->rarity));
    hash = poe_market_hash_bytes(hash, &query->item_level_min, sizeof(query->item_level_min));
    hash = poe_market_hash_bytes(hash, &query->item_level_max, sizeof(query->item_level_max));
    hash = poe_market_hash_bytes(hash, &query->has_item_level_min, sizeof(query->has_item_level_min));
    hash = poe_market_hash_bytes(hash, &query->has_item_level_max, sizeof(query->has_item_level_max));
    for (index = 0; index < query->stat_count; ++index) {
        const PoeStatFilter *stat = &query->stats[index];
        hash = poe_market_hash_string(hash, stat->id);
        hash = poe_market_hash_bytes(hash, &stat->group, sizeof(stat->group));
        hash = poe_market_hash_bytes(hash, &stat->minimum, sizeof(stat->minimum));
        hash = poe_market_hash_bytes(hash, &stat->maximum, sizeof(stat->maximum));
        hash = poe_market_hash_bytes(hash, &stat->has_minimum, sizeof(stat->has_minimum));
        hash = poe_market_hash_bytes(hash, &stat->has_maximum, sizeof(stat->has_maximum));
        hash = poe_market_hash_bytes(hash, &stat->enabled, sizeof(stat->enabled));
    }
    return hash;
}

static int poe_market_compare_double(const void *left, const void *right)
{
    double a = *(const double *)left;
    double b = *(const double *)right;
    return (a > b) - (a < b);
}

static double poe_market_quantile(const double *values, size_t count, double quantile)
{
    double position = (double)(count - 1) * quantile;
    size_t lower = (size_t)position;
    size_t upper = lower + 1;
    double fraction = position - (double)lower;
    if (upper >= count) return values[count - 1];
    return values[lower] + (values[upper] - values[lower]) * fraction;
}

static int poe_market_same_cohort(
    const PoeMarketObservation *left,
    const PoeMarketObservation *right)
{
    return strcmp(left->league_id, right->league_id) == 0 &&
        strcmp(left->query_fingerprint, right->query_fingerprint) == 0 &&
        strcmp(left->currency_id, right->currency_id) == 0;
}

static int poe_market_collect_prices(const PoeMarketObservation *observations,
    size_t count, double *prices, size_t *valid_count, size_t *listing_count,
    const PoeMarketObservation *required_cohort)
{
    size_t index;
    const PoeMarketObservation *cohort = required_cohort;
    *valid_count = 0;
    *listing_count = 0;
    for (index = 0; index < count; ++index) {
        const PoeMarketObservation *observation = &observations[index];
        if (!poe_market_text_is_valid(observation->league_id, sizeof(observation->league_id), 0) ||
            !poe_market_text_is_valid(observation->query_fingerprint,
                sizeof(observation->query_fingerprint), 0) ||
            !poe_market_text_is_valid(observation->currency_id,
                sizeof(observation->currency_id), 0)) return 0;
        if (!isfinite(observation->median_price) || observation->median_price <= 0.0)
            continue;
        if (cohort == NULL) cohort = observation;
        if (!poe_market_same_cohort(cohort, observation)) return 0;
        prices[(*valid_count)++] = observation->median_price;
        *listing_count += observation->listing_count;
    }
    if (*valid_count == 0) return 0;
    qsort(prices, *valid_count, sizeof(prices[0]), poe_market_compare_double);
    return 1;
}

int poe_market_analytics_calculate(
    const PoeMarketObservation *observations,
    size_t observation_count,
    const PoeMarketObservation *previous_period,
    size_t previous_count,
    PoePriceAnalytics *analytics)
{
    double current_prices[POE_MARKET_OBSERVATION_CAPACITY];
    double previous_prices[POE_MARKET_OBSERVATION_CAPACITY];
    size_t current_count;
    size_t previous_valid_count = 0;
    size_t current_listings;
    size_t previous_listings;
    const PoeMarketObservation *current_cohort = NULL;
    size_t cohort_index;
    if (analytics == NULL || observations == NULL || observation_count == 0 ||
        observation_count > POE_MARKET_OBSERVATION_CAPACITY ||
        previous_count > POE_MARKET_OBSERVATION_CAPACITY ||
        (previous_count != 0 && previous_period == NULL)) return 0;
    memset(analytics, 0, sizeof(*analytics));
    if (!poe_market_collect_prices(observations, observation_count,
            current_prices, &current_count, &current_listings, NULL)) return 0;
    for (cohort_index = 0; cohort_index < observation_count; ++cohort_index) {
        if (isfinite(observations[cohort_index].median_price) &&
            observations[cohort_index].median_price > 0.0) {
            current_cohort = &observations[cohort_index];
            break;
        }
    }
    analytics->sample_count = current_count;
    analytics->listing_count = current_listings;
    analytics->minimum_price = current_prices[0];
    analytics->maximum_price = current_prices[current_count - 1];
    analytics->median_price = poe_market_quantile(current_prices, current_count, 0.50);
    analytics->lower_quantile = poe_market_quantile(current_prices, current_count, 0.25);
    analytics->upper_quantile = poe_market_quantile(current_prices, current_count, 0.75);
    analytics->is_low_confidence = current_count < 5 || current_listings < 5;
    if (previous_count != 0 &&
        poe_market_collect_prices(previous_period, previous_count,
            previous_prices, &previous_valid_count, &previous_listings, current_cohort)) {
        double previous_median = poe_market_quantile(previous_prices, previous_valid_count, 0.50);
        (void)previous_listings;
        analytics->absolute_change = analytics->median_price - previous_median;
        if (previous_median > 0.0)
            analytics->percentage_change = analytics->absolute_change / previous_median * 100.0;
        analytics->has_previous_period = 1;
    }
    return 1;
}
