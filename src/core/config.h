#ifndef POE_CONFIG_H
#define POE_CONFIG_H
typedef enum PoeRendererBackend { POE_BACKEND_AUTO=0, POE_BACKEND_D3D12, POE_BACKEND_VULKAN } PoeRendererBackend;
typedef struct PoeAppConfig { PoeRendererBackend backend; int language; } PoeAppConfig;
void poe_config_defaults(PoeAppConfig *config);
#endif
