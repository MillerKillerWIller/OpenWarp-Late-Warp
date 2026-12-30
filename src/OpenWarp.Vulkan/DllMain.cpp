// DllMain.cpp - Vulkan Layer DLL Entry Point
// Wird von OpenWarpVulkan.cpp bereits abgedeckt, aber als separate Datei für Build-System

#include "OpenWarpVulkan.h"

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    return OpenWarp::Vulkan::DllMain(hModule, ul_reason_for_call, lpReserved);
}