#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vk_layer.h>
#include <vulkan/vulkan.h>

#define LAYER_NAME "VK_LAYER_SHELKEN_hide_quad_control"
#define EXT_QUAD_CONTROL "VK_KHR_shader_quad_control"
#define EXT_MAXIMAL_RECONVERGENCE "VK_KHR_shader_maximal_reconvergence"

#define MAX_ENTRIES 64

typedef struct InstanceData {
  VkInstance instance;
  void *dispatch_key;
  PFN_vkGetInstanceProcAddr next_gipa;
  PFN_vkDestroyInstance DestroyInstance;
  PFN_vkEnumeratePhysicalDevices EnumeratePhysicalDevices;
  PFN_vkEnumeratePhysicalDeviceGroups EnumeratePhysicalDeviceGroups;
  PFN_vkEnumeratePhysicalDeviceGroupsKHR EnumeratePhysicalDeviceGroupsKHR;
  PFN_vkEnumerateDeviceExtensionProperties EnumerateDeviceExtensionProperties;
  PFN_vkGetPhysicalDeviceFeatures2 GetPhysicalDeviceFeatures2;
  PFN_vkGetPhysicalDeviceFeatures2KHR GetPhysicalDeviceFeatures2KHR;
} InstanceData;

typedef struct PhysDevEntry {
  VkPhysicalDevice handle;
  InstanceData *inst;
  bool checked;
  bool hide_quad;
} PhysDevEntry;

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static InstanceData *g_instances[MAX_ENTRIES];
static PhysDevEntry g_physdevs[MAX_ENTRIES];

static void *get_dispatch_key(const void *obj) {
  return *(void *const *)obj;
}

static InstanceData *find_instance_locked(void *key) {
  for (int i = 0; i < MAX_ENTRIES; i++) {
    if (g_instances[i] && g_instances[i]->dispatch_key == key) {
      return g_instances[i];
    }
  }
  return NULL;
}

static PhysDevEntry *find_physdev_locked(VkPhysicalDevice pd) {
  for (int i = 0; i < MAX_ENTRIES; i++) {
    if (g_physdevs[i].inst && g_physdevs[i].handle == pd) {
      return &g_physdevs[i];
    }
  }
  return NULL;
}

static void register_physdev_locked(VkPhysicalDevice pd, InstanceData *inst) {
  if (!pd || !inst) return;
  PhysDevEntry *existing = find_physdev_locked(pd);
  if (existing) {
    if (existing->inst != inst) {
      existing->inst = inst;
      existing->checked = false;
      existing->hide_quad = false;
    }
    return;
  }
  for (int i = 0; i < MAX_ENTRIES; i++) {
    if (!g_physdevs[i].inst) {
      g_physdevs[i].handle = pd;
      g_physdevs[i].inst = inst;
      g_physdevs[i].checked = false;
      g_physdevs[i].hide_quad = false;
      return;
    }
  }
}

static VkLayerInstanceCreateInfo *get_chain_info(const VkInstanceCreateInfo *pCreateInfo) {
  VkLayerInstanceCreateInfo *chain = (VkLayerInstanceCreateInfo *)pCreateInfo->pNext;
  while (chain) {
    if (chain->sType == VK_STRUCTURE_TYPE_LOADER_INSTANCE_CREATE_INFO &&
        chain->function == VK_LAYER_LINK_INFO) {
      return chain;
    }
    chain = (VkLayerInstanceCreateInfo *)chain->pNext;
  }
  return NULL;
}

static bool should_hide_quad(VkPhysicalDevice pd, InstanceData *inst) {
  pthread_mutex_lock(&g_lock);
  PhysDevEntry *entry = find_physdev_locked(pd);
  if (entry && entry->checked) {
    bool res = entry->hide_quad;
    pthread_mutex_unlock(&g_lock);
    return res;
  }
  pthread_mutex_unlock(&g_lock);

  uint32_t count = 0;
  if (inst->EnumerateDeviceExtensionProperties(pd, NULL, &count, NULL) != VK_SUCCESS || count == 0) {
    return false;
  }
  VkExtensionProperties *props = (VkExtensionProperties *)malloc(count * sizeof(VkExtensionProperties));
  if (!props) return false;

  bool has_quad = false;
  bool has_reconv = false;
  if (inst->EnumerateDeviceExtensionProperties(pd, NULL, &count, props) == VK_SUCCESS) {
    for (uint32_t i = 0; i < count; i++) {
      if (strcmp(props[i].extensionName, EXT_QUAD_CONTROL) == 0) {
        has_quad = true;
      } else if (strcmp(props[i].extensionName, EXT_MAXIMAL_RECONVERGENCE) == 0) {
        has_reconv = true;
      }
    }
  }
  free(props);

  bool hide = has_quad && !has_reconv;
  pthread_mutex_lock(&g_lock);
  entry = find_physdev_locked(pd);
  if (entry) {
    entry->checked = true;
    entry->hide_quad = hide;
  }
  pthread_mutex_unlock(&g_lock);
  return hide;
}

static VKAPI_ATTR VkResult VKAPI_CALL layer_CreateInstance(
    const VkInstanceCreateInfo *pCreateInfo,
    const VkAllocationCallbacks *pAllocator,
    VkInstance *pInstance) {
  VkLayerInstanceCreateInfo *chain = get_chain_info(pCreateInfo);
  if (!chain || !chain->u.pLayerInfo) {
    return VK_ERROR_INITIALIZATION_FAILED;
  }

  PFN_vkGetInstanceProcAddr next_gipa = chain->u.pLayerInfo->pfnNextGetInstanceProcAddr;
  chain->u.pLayerInfo = chain->u.pLayerInfo->pNext;

  PFN_vkCreateInstance next_create = (PFN_vkCreateInstance)next_gipa(VK_NULL_HANDLE, "vkCreateInstance");
  if (!next_create) {
    return VK_ERROR_INITIALIZATION_FAILED;
  }

  VkResult res = next_create(pCreateInfo, pAllocator, pInstance);
  if (res != VK_SUCCESS) {
    return res;
  }

  PFN_vkDestroyInstance next_destroy = (PFN_vkDestroyInstance)next_gipa(*pInstance, "vkDestroyInstance");
  InstanceData *data = (InstanceData *)calloc(1, sizeof(InstanceData));
  if (!data) {
    if (next_destroy) next_destroy(*pInstance, pAllocator);
    *pInstance = VK_NULL_HANDLE;
    return VK_ERROR_OUT_OF_HOST_MEMORY;
  }
  data->instance = *pInstance;
  data->dispatch_key = get_dispatch_key(*pInstance);
  data->next_gipa = next_gipa;
  data->DestroyInstance = next_destroy;
  data->EnumeratePhysicalDevices = (PFN_vkEnumeratePhysicalDevices)next_gipa(*pInstance, "vkEnumeratePhysicalDevices");
  data->EnumeratePhysicalDeviceGroups = (PFN_vkEnumeratePhysicalDeviceGroups)next_gipa(*pInstance, "vkEnumeratePhysicalDeviceGroups");
  data->EnumeratePhysicalDeviceGroupsKHR = (PFN_vkEnumeratePhysicalDeviceGroupsKHR)next_gipa(*pInstance, "vkEnumeratePhysicalDeviceGroupsKHR");
  data->EnumerateDeviceExtensionProperties = (PFN_vkEnumerateDeviceExtensionProperties)next_gipa(*pInstance, "vkEnumerateDeviceExtensionProperties");
  data->GetPhysicalDeviceFeatures2 = (PFN_vkGetPhysicalDeviceFeatures2)next_gipa(*pInstance, "vkGetPhysicalDeviceFeatures2");
  data->GetPhysicalDeviceFeatures2KHR = (PFN_vkGetPhysicalDeviceFeatures2KHR)next_gipa(*pInstance, "vkGetPhysicalDeviceFeatures2KHR");

  bool stored = false;
  pthread_mutex_lock(&g_lock);
  for (int i = 0; i < MAX_ENTRIES; i++) {
    if (!g_instances[i]) {
      g_instances[i] = data;
      stored = true;
      break;
    }
  }
  pthread_mutex_unlock(&g_lock);
  if (!stored) {
    if (next_destroy) next_destroy(*pInstance, pAllocator);
    *pInstance = VK_NULL_HANDLE;
    free(data);
    return VK_ERROR_OUT_OF_HOST_MEMORY;
  }
  return VK_SUCCESS;
}

static VKAPI_ATTR void VKAPI_CALL layer_DestroyInstance(
    VkInstance instance,
    const VkAllocationCallbacks *pAllocator) {
  if (!instance) return;
  void *key = get_dispatch_key(instance);
  InstanceData *data = NULL;

  pthread_mutex_lock(&g_lock);
  for (int i = 0; i < MAX_ENTRIES; i++) {
    if (g_instances[i] && g_instances[i]->dispatch_key == key) {
      data = g_instances[i];
      g_instances[i] = NULL;
      break;
    }
  }
  if (data) {
    for (int i = 0; i < MAX_ENTRIES; i++) {
      if (g_physdevs[i].inst == data) {
        g_physdevs[i].handle = VK_NULL_HANDLE;
        g_physdevs[i].inst = NULL;
        g_physdevs[i].checked = false;
        g_physdevs[i].hide_quad = false;
      }
    }
  }
  pthread_mutex_unlock(&g_lock);

  if (data) {
    if (data->DestroyInstance) {
      data->DestroyInstance(instance, pAllocator);
    }
    free(data);
  }
}

static VKAPI_ATTR VkResult VKAPI_CALL layer_EnumeratePhysicalDevices(
    VkInstance instance,
    uint32_t *pPhysicalDeviceCount,
    VkPhysicalDevice *pPhysicalDevices) {
  pthread_mutex_lock(&g_lock);
  InstanceData *inst = find_instance_locked(get_dispatch_key(instance));
  pthread_mutex_unlock(&g_lock);
  if (!inst || !inst->EnumeratePhysicalDevices) {
    return VK_ERROR_INITIALIZATION_FAILED;
  }

  VkResult res = inst->EnumeratePhysicalDevices(instance, pPhysicalDeviceCount, pPhysicalDevices);
  if ((res == VK_SUCCESS || res == VK_INCOMPLETE) && pPhysicalDevices && pPhysicalDeviceCount) {
    pthread_mutex_lock(&g_lock);
    for (uint32_t i = 0; i < *pPhysicalDeviceCount; i++) {
      register_physdev_locked(pPhysicalDevices[i], inst);
    }
    pthread_mutex_unlock(&g_lock);
  }
  return res;
}

static VkResult enum_physdev_groups_common(
    VkInstance instance,
    uint32_t *pPhysicalDeviceGroupCount,
    VkPhysicalDeviceGroupProperties *pPhysicalDeviceGroupProperties,
    bool use_khr) {
  pthread_mutex_lock(&g_lock);
  InstanceData *inst = find_instance_locked(get_dispatch_key(instance));
  pthread_mutex_unlock(&g_lock);
  if (!inst) {
    return VK_ERROR_INITIALIZATION_FAILED;
  }
  PFN_vkEnumeratePhysicalDeviceGroups fn = use_khr ? inst->EnumeratePhysicalDeviceGroupsKHR : inst->EnumeratePhysicalDeviceGroups;
  if (!fn) {
    return VK_ERROR_INITIALIZATION_FAILED;
  }

  VkResult res = fn(instance, pPhysicalDeviceGroupCount, pPhysicalDeviceGroupProperties);
  if ((res == VK_SUCCESS || res == VK_INCOMPLETE) && pPhysicalDeviceGroupProperties && pPhysicalDeviceGroupCount) {
    pthread_mutex_lock(&g_lock);
    for (uint32_t g = 0; g < *pPhysicalDeviceGroupCount; g++) {
      for (uint32_t d = 0; d < pPhysicalDeviceGroupProperties[g].physicalDeviceCount; d++) {
        register_physdev_locked(pPhysicalDeviceGroupProperties[g].physicalDevices[d], inst);
      }
    }
    pthread_mutex_unlock(&g_lock);
  }
  return res;
}

static VKAPI_ATTR VkResult VKAPI_CALL layer_EnumeratePhysicalDeviceGroups(
    VkInstance instance,
    uint32_t *pPhysicalDeviceGroupCount,
    VkPhysicalDeviceGroupProperties *pPhysicalDeviceGroupProperties) {
  return enum_physdev_groups_common(instance, pPhysicalDeviceGroupCount, pPhysicalDeviceGroupProperties, false);
}

static VKAPI_ATTR VkResult VKAPI_CALL layer_EnumeratePhysicalDeviceGroupsKHR(
    VkInstance instance,
    uint32_t *pPhysicalDeviceGroupCount,
    VkPhysicalDeviceGroupProperties *pPhysicalDeviceGroupProperties) {
  return enum_physdev_groups_common(instance, pPhysicalDeviceGroupCount, pPhysicalDeviceGroupProperties, true);
}

static InstanceData *find_instance_for_physdev(VkPhysicalDevice pd) {
  pthread_mutex_lock(&g_lock);
  PhysDevEntry *entry = find_physdev_locked(pd);
  InstanceData *inst = entry ? entry->inst : find_instance_locked(get_dispatch_key(pd));
  pthread_mutex_unlock(&g_lock);
  return inst;
}

static VKAPI_ATTR VkResult VKAPI_CALL layer_EnumerateDeviceExtensionProperties(
    VkPhysicalDevice physicalDevice,
    const char *pLayerName,
    uint32_t *pPropertyCount,
    VkExtensionProperties *pProperties) {
  if (pLayerName) {
    if (strcmp(pLayerName, LAYER_NAME) == 0) {
      *pPropertyCount = 0;
      return VK_SUCCESS;
    }
    InstanceData *inst = find_instance_for_physdev(physicalDevice);
    if (!inst || !inst->EnumerateDeviceExtensionProperties) {
      return VK_ERROR_INITIALIZATION_FAILED;
    }
    return inst->EnumerateDeviceExtensionProperties(physicalDevice, pLayerName, pPropertyCount, pProperties);
  }

  InstanceData *inst = find_instance_for_physdev(physicalDevice);
  if (!inst || !inst->EnumerateDeviceExtensionProperties) {
    return VK_ERROR_INITIALIZATION_FAILED;
  }

  uint32_t raw_count = 0;
  VkResult res = inst->EnumerateDeviceExtensionProperties(physicalDevice, NULL, &raw_count, NULL);
  if (res != VK_SUCCESS) {
    return res;
  }
  if (raw_count == 0) {
    *pPropertyCount = 0;
    return VK_SUCCESS;
  }

  VkExtensionProperties *raw = (VkExtensionProperties *)malloc(raw_count * sizeof(VkExtensionProperties));
  if (!raw) {
    return VK_ERROR_OUT_OF_HOST_MEMORY;
  }
  res = inst->EnumerateDeviceExtensionProperties(physicalDevice, NULL, &raw_count, raw);
  if (res != VK_SUCCESS && res != VK_INCOMPLETE) {
    free(raw);
    return res;
  }

  bool has_quad = false;
  bool has_reconv = false;
  for (uint32_t i = 0; i < raw_count; i++) {
    if (strcmp(raw[i].extensionName, EXT_QUAD_CONTROL) == 0) {
      has_quad = true;
    } else if (strcmp(raw[i].extensionName, EXT_MAXIMAL_RECONVERGENCE) == 0) {
      has_reconv = true;
    }
  }
  bool hide_quad = has_quad && !has_reconv;

  uint32_t filtered_count = 0;
  for (uint32_t i = 0; i < raw_count; i++) {
    if (hide_quad && strcmp(raw[i].extensionName, EXT_QUAD_CONTROL) == 0) {
      continue;
    }
    filtered_count++;
  }

  if (!pProperties) {
    *pPropertyCount = filtered_count;
    free(raw);
    return VK_SUCCESS;
  }

  uint32_t capacity = *pPropertyCount;
  uint32_t written = 0;
  for (uint32_t i = 0; i < raw_count && written < capacity; i++) {
    if (hide_quad && strcmp(raw[i].extensionName, EXT_QUAD_CONTROL) == 0) {
      continue;
    }
    pProperties[written++] = raw[i];
  }
  *pPropertyCount = written;
  free(raw);

  return (written < filtered_count) ? VK_INCOMPLETE : VK_SUCCESS;
}

static void scrub_quad_control_feature(VkPhysicalDeviceFeatures2 *pFeatures) {
  VkBaseOutStructure *node = (VkBaseOutStructure *)pFeatures->pNext;
  while (node) {
    if (node->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_QUAD_CONTROL_FEATURES_KHR) {
      VkPhysicalDeviceShaderQuadControlFeaturesKHR *qf =
          (VkPhysicalDeviceShaderQuadControlFeaturesKHR *)node;
      qf->shaderQuadControl = VK_FALSE;
    }
    node = node->pNext;
  }
}

static VKAPI_ATTR void VKAPI_CALL layer_GetPhysicalDeviceFeatures2(
    VkPhysicalDevice physicalDevice,
    VkPhysicalDeviceFeatures2 *pFeatures) {
  InstanceData *inst = find_instance_for_physdev(physicalDevice);
  if (!inst || !inst->GetPhysicalDeviceFeatures2) return;
  inst->GetPhysicalDeviceFeatures2(physicalDevice, pFeatures);
  if (pFeatures && should_hide_quad(physicalDevice, inst)) {
    scrub_quad_control_feature(pFeatures);
  }
}

static VKAPI_ATTR void VKAPI_CALL layer_GetPhysicalDeviceFeatures2KHR(
    VkPhysicalDevice physicalDevice,
    VkPhysicalDeviceFeatures2 *pFeatures) {
  InstanceData *inst = find_instance_for_physdev(physicalDevice);
  if (!inst || !inst->GetPhysicalDeviceFeatures2KHR) return;
  inst->GetPhysicalDeviceFeatures2KHR(physicalDevice, pFeatures);
  if (pFeatures && should_hide_quad(physicalDevice, inst)) {
    scrub_quad_control_feature(pFeatures);
  }
}

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL layer_GetInstanceProcAddr(
    VkInstance instance,
    const char *pName) {
  if (!pName) return NULL;
  if (strcmp(pName, "vkGetInstanceProcAddr") == 0) return (PFN_vkVoidFunction)layer_GetInstanceProcAddr;
  if (strcmp(pName, "vkCreateInstance") == 0) return (PFN_vkVoidFunction)layer_CreateInstance;
  if (strcmp(pName, "vkDestroyInstance") == 0) return (PFN_vkVoidFunction)layer_DestroyInstance;
  if (strcmp(pName, "vkEnumeratePhysicalDevices") == 0) return (PFN_vkVoidFunction)layer_EnumeratePhysicalDevices;
  if (strcmp(pName, "vkEnumeratePhysicalDeviceGroups") == 0) return (PFN_vkVoidFunction)layer_EnumeratePhysicalDeviceGroups;
  if (strcmp(pName, "vkEnumeratePhysicalDeviceGroupsKHR") == 0) return (PFN_vkVoidFunction)layer_EnumeratePhysicalDeviceGroupsKHR;
  if (strcmp(pName, "vkEnumerateDeviceExtensionProperties") == 0) return (PFN_vkVoidFunction)layer_EnumerateDeviceExtensionProperties;
  if (strcmp(pName, "vkGetPhysicalDeviceFeatures2") == 0) return (PFN_vkVoidFunction)layer_GetPhysicalDeviceFeatures2;
  if (strcmp(pName, "vkGetPhysicalDeviceFeatures2KHR") == 0) return (PFN_vkVoidFunction)layer_GetPhysicalDeviceFeatures2KHR;

  if (!instance) return NULL;
  pthread_mutex_lock(&g_lock);
  InstanceData *inst = find_instance_locked(get_dispatch_key(instance));
  pthread_mutex_unlock(&g_lock);
  if (!inst || !inst->next_gipa) return NULL;
  return inst->next_gipa(instance, pName);
}

__attribute__((visibility("default"))) VKAPI_ATTR VkResult VKAPI_CALL vkNegotiateLoaderLayerInterfaceVersion(
    VkNegotiateLayerInterface *pVersionStruct) {
  if (!pVersionStruct || pVersionStruct->sType != LAYER_NEGOTIATE_INTERFACE_STRUCT) {
    return VK_ERROR_INITIALIZATION_FAILED;
  }
  if (pVersionStruct->loaderLayerInterfaceVersion > 2) {
    pVersionStruct->loaderLayerInterfaceVersion = 2;
  }
  pVersionStruct->pfnGetInstanceProcAddr = layer_GetInstanceProcAddr;
  pVersionStruct->pfnGetDeviceProcAddr = NULL;
  pVersionStruct->pfnGetPhysicalDeviceProcAddr = NULL;
  return VK_SUCCESS;
}
