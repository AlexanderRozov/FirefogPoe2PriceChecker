#include "renderer/renderer_internal.h"
#include <vulkan/vulkan.h>
#include <stdlib.h>
typedef struct VkState{VkInstance instance;}VkState;
static void cleanup(void *p){VkState *s=(VkState *)p;if(s){if(s->instance)vkDestroyInstance(s->instance,NULL);free(s);}}
int poe_vulkan_create(PoeRenderer *r,PoeWindow *w){VkState *s;VkApplicationInfo a={VK_STRUCTURE_TYPE_APPLICATION_INFO};VkInstanceCreateInfo c={VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};uint32_t n=0;(void)w;if(!r)return 0;s=(VkState *)calloc(1,sizeof(*s));if(!s)return 0;a.pApplicationName="Firefog PoE2 Price Checker";a.apiVersion=VK_API_VERSION_1_0;c.pApplicationInfo=&a;if(vkCreateInstance(&c,NULL,&s->instance)!=VK_SUCCESS||vkEnumeratePhysicalDevices(s->instance,&n,NULL)!=VK_SUCCESS||n==0){cleanup(s);return 0;}r->state=s;r->destroy=cleanup;return 1;}
