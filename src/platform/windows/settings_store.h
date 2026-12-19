#ifndef POE_SETTINGS_STORE_H
#define POE_SETTINGS_STORE_H

#include "core/config.h"
#include "application/application.h"

int poe_settings_load(PoeAppConfig *config);
int poe_settings_save(const PoeAppConfig *config);
int poe_history_load(PoeApplicationState *application);
int poe_history_save(const PoeApplicationState *application);

#endif
