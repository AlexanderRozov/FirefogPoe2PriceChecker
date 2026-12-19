#include "application/application.h"

#include <stdio.h>
#include <string.h>

static const char sample_item[] =
    "Item Class: Body Armours\n"
    "Rarity: Unique\n"
    "The Brass Dome\n"
    "Gladiator Plate\n"
    "--------\n"
    "Item Level: 72\n";

int main(void)
{
    PoeAppConfig config;
    PoeApplicationState application;
    PoeApplicationIntent intent;

    poe_config_defaults(&config);
    poe_application_init(&application, &config);

    memset(&intent, 0, sizeof(intent));
    intent.type = POE_INTENT_CHECK_ITEM;
    intent.data.item_text = sample_item;
    if (!poe_application_dispatch(&application, &intent)) return 1;
    if (application.recent_count != 1 || !application.has_selected_item) return 2;
    if (strcmp(application.selected_item.name, "The Brass Dome") != 0) return 3;

    memset(&intent, 0, sizeof(intent));
    intent.type = POE_INTENT_SEARCH_ITEMS;
    (void)snprintf(intent.data.search.text, sizeof(intent.data.search.text), "brass");
    intent.data.search.rarity = POE_ITEM_RARITY_UNIQUE;
    if (!poe_application_dispatch(&application, &intent)) return 4;
    if (application.search_match_count != 1) return 5;

    memset(&intent, 0, sizeof(intent));
    intent.type = POE_INTENT_OPEN_RECENT_ITEM;
    intent.data.recent_index = 0;
    if (!poe_application_dispatch(&application, &intent)) return 6;
    if (strcmp(application.selected_item.base_type, "Gladiator Plate") != 0) return 7;

    memset(&intent, 0, sizeof(intent));
    intent.type = POE_INTENT_CLEAR_RECENT;
    if (!poe_application_dispatch(&application, &intent)) return 8;
    if (application.recent_count != 0 || application.has_selected_item) return 9;

    return 0;
}
