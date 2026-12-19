#include "market/market.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_league_catalog_and_cache_key(void)
{
    PoeLeagueCatalog catalog;
    char key[192];
    memset(&catalog, 0, sizeof(catalog));
    catalog.count = 2;
    catalog.is_valid = 1;
    (void)snprintf(catalog.entries[0].id, sizeof(catalog.entries[0].id), "Standard");
    (void)snprintf(catalog.entries[0].name, sizeof(catalog.entries[0].name), "Standard");
    (void)snprintf(catalog.entries[0].realm, sizeof(catalog.entries[0].realm), "poe2");
    (void)snprintf(catalog.entries[1].id, sizeof(catalog.entries[1].id), "Hardcore");
    (void)snprintf(catalog.entries[1].name, sizeof(catalog.entries[1].name), "Hardcore");
    (void)snprintf(catalog.entries[1].realm, sizeof(catalog.entries[1].realm), "poe2");
    assert(poe_league_catalog_validate(&catalog));
    assert(poe_league_find(&catalog, "Hardcore") == &catalog.entries[1]);
    assert(poe_league_cache_key(key, sizeof(key), "Hardcore", "trade-search"));
    assert(strcmp(key, "Hardcore:trade-search") == 0);
    assert(!poe_league_cache_key(key, sizeof(key), "", "trade-search"));
    (void)snprintf(catalog.entries[1].id, sizeof(catalog.entries[1].id), "Standard");
    assert(!poe_league_catalog_validate(&catalog));
}

static void test_item_query_validation_and_fingerprint(void)
{
    PoeItemQuery query;
    uint64_t first;
    memset(&query, 0, sizeof(query));
    (void)snprintf(query.league_id, sizeof(query.league_id), "Standard");
    (void)snprintf(query.base_type, sizeof(query.base_type), "Expert Dualstring Bow");
    query.category = POE_ITEM_CATEGORY_WEAPON;
    query.stat_count = 1;
    (void)snprintf(query.stats[0].id, sizeof(query.stats[0].id), "explicit.stat_example");
    query.stats[0].group = POE_STAT_EXPLICIT;
    query.stats[0].minimum = 20.0;
    query.stats[0].has_minimum = 1;
    query.stats[0].enabled = 1;
    assert(poe_item_query_validate(&query));
    first = poe_item_query_fingerprint(&query);
    assert(first != 0);
    query.stats[0].minimum = 25.0;
    assert(poe_item_query_fingerprint(&query) != first);
    query.stats[0].maximum = 10.0;
    query.stats[0].has_maximum = 1;
    assert(!poe_item_query_validate(&query));
}

static void test_price_analytics(void)
{
    PoeMarketObservation current[5];
    PoeMarketObservation previous[3];
    PoePriceAnalytics analytics;
    size_t index;
    memset(current, 0, sizeof(current));
    memset(previous, 0, sizeof(previous));
    for (index = 0; index < 5; ++index) {
        (void)snprintf(current[index].league_id, sizeof(current[index].league_id), "Standard");
        (void)snprintf(current[index].query_fingerprint, sizeof(current[index].query_fingerprint), "a1b2c3");
        (void)snprintf(current[index].currency_id, sizeof(current[index].currency_id), "exalted");
        current[index].median_price = (double)(index + 1) * 10.0;
        current[index].listing_count = 4;
    }
    for (index = 0; index < 3; ++index) {
        (void)snprintf(previous[index].league_id, sizeof(previous[index].league_id), "Standard");
        (void)snprintf(previous[index].query_fingerprint, sizeof(previous[index].query_fingerprint), "a1b2c3");
        (void)snprintf(previous[index].currency_id, sizeof(previous[index].currency_id), "exalted");
        previous[index].median_price = 20.0;
        previous[index].listing_count = 3;
    }
    assert(poe_market_analytics_calculate(current, 5, previous, 3, &analytics));
    assert(analytics.sample_count == 5);
    assert(analytics.listing_count == 20);
    assert(analytics.median_price == 30.0);
    assert(analytics.has_previous_period);
    assert(analytics.percentage_change == 50.0);
    assert(!analytics.is_low_confidence);
    (void)snprintf(current[4].league_id, sizeof(current[4].league_id), "Hardcore");
    assert(!poe_market_analytics_calculate(current, 5, previous, 3, &analytics));
}

int main(void)
{
    test_league_catalog_and_cache_key();
    test_item_query_validation_and_fingerprint();
    test_price_analytics();
    (void)puts("Market domain tests passed.");
    return 0;
}
