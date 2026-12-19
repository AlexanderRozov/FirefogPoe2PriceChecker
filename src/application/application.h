#ifndef POE_APPLICATION_H
#define POE_APPLICATION_H

#include "core/config.h"
#include "core/item.h"
#include "market/market.h"

#define POE_RECENT_CHECK_CAPACITY 32

typedef enum PoeApplicationIntentType {
    POE_INTENT_CHECK_ITEM = 0,
    POE_INTENT_SEARCH_ITEMS,
    POE_INTENT_OPEN_RECENT_ITEM,
    POE_INTENT_CLEAR_RECENT,
    POE_INTENT_UPDATE_SETTINGS
} PoeApplicationIntentType;

typedef struct PoeRecentCheck {
    PoeItem item;
    unsigned long long sequence;
} PoeRecentCheck;

typedef struct PoeItemSearchQuery {
    char text[160];
    PoeItemRarity rarity;
} PoeItemSearchQuery;

typedef struct PoeApplicationIntent {
    PoeApplicationIntentType type;
    union {
        const char *item_text;
        PoeItemSearchQuery search;
        size_t recent_index;
        PoeAppConfig settings;
    } data;
} PoeApplicationIntent;

typedef struct PoeApplicationState {
    PoeAppConfig settings;
    PoeRecentCheck recent[POE_RECENT_CHECK_CAPACITY];
    size_t recent_count;
    unsigned long long next_sequence;
    unsigned long long history_revision;
    PoeItem selected_item;
    int has_selected_item;
    char status[256];
    PoeItemSearchQuery last_search;
    size_t search_match_count;
    PoeLeagueCatalog league_catalog;
    volatile long league_catalog_state;
    int league_refresh_requested;
} PoeApplicationState;

void poe_application_init(PoeApplicationState *application, const PoeAppConfig *settings);
int poe_application_dispatch(PoeApplicationState *application, const PoeApplicationIntent *intent);
const PoeRecentCheck *poe_application_recent_at(const PoeApplicationState *application, size_t index);
const PoeRecentCheck *poe_application_search_result_at(
    const PoeApplicationState *application, size_t result_index, size_t *recent_index);

#endif
