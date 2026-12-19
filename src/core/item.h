#ifndef POE_CORE_ITEM_H
#define POE_CORE_ITEM_H

#include <stddef.h>

#define POE_ITEM_TEXT_CAPACITY 8192
#define POE_ITEM_NAME_CAPACITY 160
#define POE_ITEM_BASE_CAPACITY 160
#define POE_ITEM_RARITY_CAPACITY 32

typedef enum PoeItemRarity {
    POE_ITEM_RARITY_UNKNOWN = 0,
    POE_ITEM_RARITY_NORMAL,
    POE_ITEM_RARITY_MAGIC,
    POE_ITEM_RARITY_RARE,
    POE_ITEM_RARITY_UNIQUE
} PoeItemRarity;

typedef struct PoeItem {
    char raw_text[POE_ITEM_TEXT_CAPACITY];
    char name[POE_ITEM_NAME_CAPACITY];
    char base_type[POE_ITEM_BASE_CAPACITY];
    char rarity_text[POE_ITEM_RARITY_CAPACITY];
    PoeItemRarity rarity;
    int item_level;
    int has_item_level;
} PoeItem;

/* Parses the common plain-text item format copied from Path of Exile. */
int poe_item_parse(PoeItem *item, const char *text);
const char *poe_item_rarity_name(PoeItemRarity rarity);

#endif
