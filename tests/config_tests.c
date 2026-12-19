#include "core/config.h"
#include <assert.h>
int main(void){PoeAppConfig c;poe_config_defaults(&c);assert(c.backend==POE_BACKEND_AUTO);assert(c.language==0);return 0;}
