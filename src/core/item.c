#include "core/item.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static void poe_item_copy_trimmed(char *destination, size_t capacity, const char *source, size_t length)
{
    size_t start = 0;
    while (start < length && isspace((unsigned char)source[start])) ++start;
    while (length > start && isspace((unsigned char)source[length - 1])) --length;
    if (capacity == 0) return;
    if (length >= capacity) length = capacity - 1;
    memcpy(destination, source + start, length);
    destination[length] = '\0';
}

static int poe_item_line_value(const char *line, size_t length, const char *key, char *out, size_t capacity)
{
    size_t key_length = strlen(key);
    if (length <= key_length || memcmp(line, key, key_length) != 0) return 0;
    poe_item_copy_trimmed(out, capacity, line + key_length, length - key_length);
    return out[0] != '\0';
}

static PoeItemRarity poe_item_parse_rarity(const char *value)
{
    if (strcmp(value, "Normal") == 0) return POE_ITEM_RARITY_NORMAL;
    if (strcmp(value, "Magic") == 0) return POE_ITEM_RARITY_MAGIC;
    if (strcmp(value, "Rare") == 0) return POE_ITEM_RARITY_RARE;
    if (strcmp(value, "Unique") == 0) return POE_ITEM_RARITY_UNIQUE;
    return POE_ITEM_RARITY_UNKNOWN;
}

int poe_item_parse(PoeItem *item, const char *text)
{
    const char *line;
    int found_content = 0;

    if (item == NULL || text == NULL || text[0] == '\0') return 0;
    memset(item, 0, sizeof(*item));
    {
        size_t text_length = strlen(text);
        if (text_length >= sizeof(item->raw_text)) text_length = sizeof(item->raw_text) - 1;
        memcpy(item->raw_text, text, text_length);
        item->raw_text[text_length] = '\0';
    }

    line = item->raw_text;
    while (*line != '\0') {
        const char *end = strchr(line, '\n');
        size_t length = end != NULL ? (size_t)(end - line) : strlen(line);
        char value[POE_ITEM_BASE_CAPACITY];

        if (length > 0 && line[length - 1] == '\r') --length;
        if (poe_item_line_value(line, length, "Rarity: ", value, sizeof(value))) {
            poe_item_copy_trimmed(item->rarity_text, sizeof(item->rarity_text),
                value, strlen(value));
            item->rarity = poe_item_parse_rarity(value);
        } else if (poe_item_line_value(line, length, "Item Level: ", value, sizeof(value))) {
            char *end_number = NULL;
            long parsed = strtol(value, &end_number, 10);
            if (end_number != value && *end_number == '\0' && parsed >= 0 && parsed <= 1000) {
                item->item_level = (int)parsed;
                item->has_item_level = 1;
            }
        } else if (length > 0 && line[0] != '-' &&
                   !isspace((unsigned char)line[0]) &&
                   memchr(line, ':', length) == NULL &&
                   !(length == sizeof("Unidentified") - 1 &&
                     memcmp(line, "Unidentified", sizeof("Unidentified") - 1) == 0)) {
            if (item->name[0] == '\0')
                poe_item_copy_trimmed(item->name, sizeof(item->name), line, length);
            else if (item->base_type[0] == '\0')
                poe_item_copy_trimmed(item->base_type, sizeof(item->base_type), line, length);
        }

        if (length > 0) found_content = 1;
        if (end == NULL) break;
        line = end + 1;
    }

    if (!found_content) return 0;
    if (item->base_type[0] == '\0' && item->name[0] != '\0')
        poe_item_copy_trimmed(item->base_type, sizeof(item->base_type),
            item->name, strlen(item->name));
    return item->name[0] != '\0' || item->base_type[0] != '\0';
}

int poe_item_contains_text(const char *value, const char *query)
{
    const unsigned char *candidate;
    size_t query_length;
    if (value == NULL || query == NULL) return 0;
    query_length = strlen(query);
    if (query_length == 0) return 1;

    for (candidate = (const unsigned char *)value; *candidate != '\0'; ++candidate) {
        size_t index = 0;
        while (index < query_length && candidate[index] != '\0' &&
            tolower(candidate[index]) == tolower((unsigned char)query[index])) ++index;
        if (index == query_length) return 1;
    }
    return 0;
}

const char *poe_item_rarity_name(PoeItemRarity rarity)
{
    switch (rarity) {
    case POE_ITEM_RARITY_NORMAL: return "Normal";
    case POE_ITEM_RARITY_MAGIC: return "Magic";
    case POE_ITEM_RARITY_RARE: return "Rare";
    case POE_ITEM_RARITY_UNIQUE: return "Unique";
    default: return "Unknown";
    }
}
