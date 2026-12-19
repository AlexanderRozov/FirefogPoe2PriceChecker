#include "core/item.h"

#include <string.h>

int main(void)
{
    static const char item_text[] =
        "Item Class: Body Armours\r\n"
        "Rarity: Rare\r\n"
        "Dread Shell\r\n"
        "Astral Plate\r\n"
        "--------\r\n"
        "Item Level: 84\r\n"
        "--------\r\n"
        "Armour: 1200\r\n";

    PoeItem item;

    if (!poe_item_parse(&item, item_text)) return 1;
    if (strcmp(item.name, "Dread Shell") != 0) return 2;
    if (strcmp(item.base_type, "Astral Plate") != 0) return 3;
    if (item.rarity != POE_ITEM_RARITY_RARE) return 4;
    if (!item.has_item_level || item.item_level != 84) return 5;
    if (!poe_item_contains_text(item.name, "dread")) return 6;
    if (!poe_item_contains_text(item.base_type, "ASTRAL")) return 7;
    if (poe_item_parse(&item, "Rarity: Rare\n--------\n")) return 8;
    if (poe_item_parse(NULL, item_text)) return 9;
    if (poe_item_parse(&item, NULL)) return 10;

    return 0;
}
