#ifndef POE_SETTINGS_STORE_H
#define POE_SETTINGS_STORE_H

#include "core/config.h"

int poe_settings_load(PoeAppConfig *config);
int poe_settings_save(const PoeAppConfig *config);

#endif
