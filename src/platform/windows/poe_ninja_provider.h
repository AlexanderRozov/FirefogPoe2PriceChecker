#ifndef POE_NINJA_PROVIDER_H
#define POE_NINJA_PROVIDER_H

#include "market/league_service.h"

/* Uses poe.ninja's documented public PoE 2 economy-leagues endpoint. */
int poe_ninja_league_catalog_provider(void *user_data, PoeLeagueCatalog *catalog);

#endif
