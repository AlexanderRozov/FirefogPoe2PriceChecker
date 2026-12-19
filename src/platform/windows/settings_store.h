#ifndef POE_SETTINGS_STORE_H
#define POE_SETTINGS_STORE_H

#include <stddef.h>
#include "core/config.h"
#include "core/item.h"

typedef int (*PoeHistoryLoadItemCallback)(void *user_data, const char *item_text);
typedef const char *(*PoeHistoryGetItemCallback)(void *user_data, size_t index);

int poe_settings_load(PoeAppConfig *config);
int poe_settings_save(const PoeAppConfig *config);
int poe_history_load(PoeHistoryLoadItemCallback callback, void *user_data, size_t *loaded_count);
int poe_history_save(size_t item_count, PoeHistoryGetItemCallback get_item, void *user_data);

#endif
