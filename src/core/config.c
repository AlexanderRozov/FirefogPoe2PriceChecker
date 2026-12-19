#include "core/config.h"
void poe_config_defaults(PoeAppConfig *c) { if(c){c->backend=POE_BACKEND_AUTO;c->language=0;} }
