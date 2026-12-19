#include "application/application.h"

#include <stdio.h>
#include <string.h>

static void poe_application_set_status(PoeApplicationState *application, const char *message)
{
    (void)snprintf(application->status, sizeof(application->status), "%s", message);
}

void poe_application_init(PoeApplicationState *application, const PoeAppConfig *settings)
{
    if (application == NULL) return;
    memset(application, 0, sizeof(*application));
    if (settings != NULL && poe_config_is_valid(settings)) application->settings = *settings;
    else poe_config_defaults(&application->settings);
    application->next_sequence = 1;
    poe_application_set_status(application, "Ready. Paste an item description to begin.");
}

static void poe_application_add_recent(PoeApplicationState *application, const PoeItem *item)
{
    size_t index;
    if (application->recent_count == POE_RECENT_CHECK_CAPACITY) {
        for (index = 1; index < POE_RECENT_CHECK_CAPACITY; ++index)
            application->recent[index - 1] = application->recent[index];
        --application->recent_count;
    }
    application->recent[application->recent_count].item = *item;
    application->recent[application->recent_count].sequence = application->next_sequence++;
    ++application->recent_count;
    ++application->history_revision;
}

static int poe_application_search_match(const PoeRecentCheck *entry, const PoeItemSearchQuery *query)
{
    if (query->rarity != POE_ITEM_RARITY_UNKNOWN && entry->item.rarity != query->rarity) return 0;
    return poe_item_contains_text(entry->item.name, query->text) ||
        poe_item_contains_text(entry->item.base_type, query->text);
}

int poe_application_dispatch(PoeApplicationState *application, const PoeApplicationIntent *intent)
{
    size_t index;
    if (application == NULL || intent == NULL) return 0;

    switch (intent->type) {
    case POE_INTENT_CHECK_ITEM: {
        PoeItem item;
        if (!poe_item_parse(&item, intent->data.item_text)) {
            poe_application_set_status(application, "The item text could not be parsed.");
            return 0;
        }
        poe_application_add_recent(application, &item);
        application->selected_item = item;
        application->has_selected_item = 1;
        poe_application_set_status(application, "Item parsed and added to Recent Checks. Market provider is not configured.");
        return 1;
    }
    case POE_INTENT_SEARCH_ITEMS:
        application->last_search = intent->data.search;
        application->search_match_count = 0;
        for (index = 0; index < application->recent_count; ++index)
            if (poe_application_search_match(&application->recent[index], &application->last_search))
                ++application->search_match_count;
        poe_application_set_status(application, "Search is currently scoped to locally recorded checks; no remote trade provider is configured.");
        return 1;
    case POE_INTENT_OPEN_RECENT_ITEM:
        if (intent->data.recent_index >= application->recent_count) return 0;
        application->selected_item = application->recent[application->recent_count - intent->data.recent_index - 1].item;
        application->has_selected_item = 1;
        poe_application_set_status(application, "Selected item from local history.");
        return 1;
    case POE_INTENT_CLEAR_RECENT:
        memset(application->recent, 0, sizeof(application->recent));
        memset(&application->selected_item, 0, sizeof(application->selected_item));
        application->recent_count = 0;
        application->search_match_count = 0;
        application->has_selected_item = 0;
        ++application->history_revision;
        poe_application_set_status(application, "Recent checks cleared.");
        return 1;
    case POE_INTENT_UPDATE_SETTINGS:
        if (!poe_config_is_valid(&intent->data.settings)) return 0;
        application->settings = intent->data.settings;
        poe_application_set_status(application, "Settings updated. They will be saved on exit.");
        return 1;
    default:
        return 0;
    }
}

const PoeRecentCheck *poe_application_recent_at(const PoeApplicationState *application, size_t index)
{
    if (application == NULL || index >= application->recent_count) return NULL;
    return &application->recent[application->recent_count - index - 1];
}

const PoeRecentCheck *poe_application_search_result_at(
    const PoeApplicationState *application, size_t result_index, size_t *recent_index)
{
    size_t index;
    size_t match_index = 0;
    if (application == NULL || result_index >= application->search_match_count) return NULL;

    for (index = 0; index < application->recent_count; ++index) {
        const PoeRecentCheck *entry = poe_application_recent_at(application, index);
        if (entry == NULL || !poe_application_search_match(entry, &application->last_search)) continue;
        if (match_index == result_index) {
            if (recent_index != NULL) *recent_index = index;
            return entry;
        }
        ++match_index;
    }
    return NULL;
}
