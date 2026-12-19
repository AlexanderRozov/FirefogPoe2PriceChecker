#ifndef POE_PRICE_CHECK_VIEW_H
#define POE_PRICE_CHECK_VIEW_H

#include <stddef.h>

#include <nuklear.h>

typedef enum PoePriceCheckPage {
    POE_PRICE_CHECK_PAGE_PRICE = 0,
    POE_PRICE_CHECK_PAGE_SEARCH,
    POE_PRICE_CHECK_PAGE_RECENT,
    POE_PRICE_CHECK_PAGE_SETTINGS
} PoePriceCheckPage;

typedef int (*PoePriceCheckPasteCallback)(
    void *user_data,
    char *destination,
    size_t destination_capacity);

typedef struct PoePriceCheckView {
    struct nk_context *context;
    char item_text[8192];
    char status_text[256];
    PoePriceCheckPage active_page;
    int has_checked_item;
    PoePriceCheckPasteCallback paste_callback;
    void *paste_user_data;
} PoePriceCheckView;

void poe_price_check_view_init(
    PoePriceCheckView *view,
    struct nk_context *context);

void poe_price_check_view_set_paste_callback(
    PoePriceCheckView *view,
    PoePriceCheckPasteCallback callback,
    void *user_data);

void poe_price_check_view_build(
    PoePriceCheckView *view,
    int width,
    int height);

#endif
