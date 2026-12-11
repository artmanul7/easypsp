// EasyPSP: DRM presentation on the chosen RG DS Plus panel (implementation in EasypspDrm.h, built into VulkanContext.cpp).
#pragma once
#include "Common/GPU/Vulkan/VulkanLoader.h"

#ifdef PPSSPP_EASYPSP_DRM
bool EasypspDrm_Wanted();                    // EASYPSP_DRM=1 in the environment
bool EasypspDrm_Open(int screen);            // 0 = top (DSI-2), 1 = bottom (DSI-1); before vkCreateInstance
bool EasypspDrm_Active();
void EasypspDrm_Size(int *w, int *h);
float EasypspDrm_RefreshRate();
VkSurfaceKHR EasypspDrm_Surface();           // fake surface handle used with the replaced functions
void EasypspDrm_InstallInstanceFunctions();  // after the loader filled the instance function pointers
void EasypspDrm_Close();                     // restore CRTC, drop DRM master
#else
inline bool EasypspDrm_Wanted() { return false; }
inline bool EasypspDrm_Open(int) { return false; }
inline bool EasypspDrm_Active() { return false; }
inline void EasypspDrm_Size(int *, int *) {}
inline float EasypspDrm_RefreshRate() { return 0.0f; }
inline VkSurfaceKHR EasypspDrm_Surface() { return VK_NULL_HANDLE; }
inline void EasypspDrm_InstallInstanceFunctions() {}
inline void EasypspDrm_Close() {}
#endif
