#ifndef POE_LEAGUE_SERVICE_H
#define POE_LEAGUE_SERVICE_H

#include "market/market.h"

typedef int (*PoeLeagueCatalogProvider)(
    void *user_data,
    PoeLeagueCatalog *catalog);

typedef enum PoeLeagueRefreshStatus {
    POE_LEAGUE_REFRESH_OK = 0,
    POE_LEAGUE_REFRESH_NOT_DUE,
    POE_LEAGUE_REFRESH_PROVIDER_ERROR,
    POE_LEAGUE_REFRESH_INVALID_CATALOG
} PoeLeagueRefreshStatus;

typedef struct PoeLeagueService {
    PoeLeagueCatalogProvider provider;
    void *provider_user_data;
    PoeLeagueCatalog catalog;
    uint64_t refresh_interval_ms;
    uint64_t last_refresh_at_ms;
    int has_refresh_attempt;
    int last_refresh_succeeded;
} PoeLeagueService;

void poe_league_service_init(PoeLeagueService *service,
    PoeLeagueCatalogProvider provider, void *provider_user_data,
    uint64_t refresh_interval_ms);
PoeLeagueRefreshStatus poe_league_service_refresh(
    PoeLeagueService *service, uint64_t now_ms, int force_refresh);
const PoeLeagueCatalog *poe_league_service_catalog(const PoeLeagueService *service);

#endif
