#ifndef POE_MARKET_STORE_H
#define POE_MARKET_STORE_H

#include "market/market.h"

typedef int (*PoeMarketObservationCallback)(
    void *user_data, const PoeMarketObservation *observation);

int poe_market_store_append(const PoeMarketObservation *observation);
int poe_market_store_load(
    PoeMarketObservationCallback callback, void *user_data, size_t *loaded_count);

#endif
