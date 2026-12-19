#include "market/league_service.h"

#include <string.h>

void poe_league_service_init(PoeLeagueService *service,
    PoeLeagueCatalogProvider provider, void *provider_user_data,
    uint64_t refresh_interval_ms)
{
    if (service == NULL) return;
    memset(service, 0, sizeof(*service));
    service->provider = provider;
    service->provider_user_data = provider_user_data;
    service->refresh_interval_ms = refresh_interval_ms;
}

PoeLeagueRefreshStatus poe_league_service_refresh(
    PoeLeagueService *service, uint64_t now_ms, int force_refresh)
{
    PoeLeagueCatalog refreshed;
    if (service == NULL || service->provider == NULL)
        return POE_LEAGUE_REFRESH_PROVIDER_ERROR;
    if (!force_refresh && service->has_refresh_attempt &&
        now_ms >= service->last_refresh_at_ms &&
        now_ms - service->last_refresh_at_ms < service->refresh_interval_ms)
        return POE_LEAGUE_REFRESH_NOT_DUE;

    service->last_refresh_at_ms = now_ms;
    service->has_refresh_attempt = 1;
    memset(&refreshed, 0, sizeof(refreshed));
    if (!service->provider(service->provider_user_data, &refreshed)) {
        service->last_refresh_succeeded = 0;
        return POE_LEAGUE_REFRESH_PROVIDER_ERROR;
    }
    if (!poe_league_catalog_validate(&refreshed)) {
        service->last_refresh_succeeded = 0;
        return POE_LEAGUE_REFRESH_INVALID_CATALOG;
    }
    service->catalog = refreshed;
    service->last_refresh_succeeded = 1;
    return POE_LEAGUE_REFRESH_OK;
}

const PoeLeagueCatalog *poe_league_service_catalog(const PoeLeagueService *service)
{
    if (service == NULL || !poe_league_catalog_validate(&service->catalog)) return NULL;
    return &service->catalog;
}
