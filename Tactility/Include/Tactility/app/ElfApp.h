#pragma once

#include "AppManifest.h"
#include <Tactility/CoreDefines.h>

#ifdef ESP_PLATFORM

namespace tt::app {

typedef void* (*CreateData)();
typedef void (*DestroyData)(void* data);
typedef void (*OnCreate)(void* appContext, void* TT_NULLABLE data);
typedef void (*OnDestroy)(void* appContext, void* TT_NULLABLE data);
typedef void (*OnShow)(void* appContext, void* TT_NULLABLE data, lv_obj_t* parent);
typedef void (*OnHide)(void* appContext, void* TT_NULLABLE data);
typedef void (*OnResult)(void* appContext, void* TT_NULLABLE data, LaunchId launchId, Result result, Bundle* resultData);

void setElfAppParameters(
    CreateData TT_NULLABLE createData,
    DestroyData TT_NULLABLE destroyData,
    OnCreate TT_NULLABLE onCreate,
    OnDestroy TT_NULLABLE onDestroy,
    OnShow TT_NULLABLE onShow,
    OnHide TT_NULLABLE onHide,
    OnResult TT_NULLABLE onResult
);

std::shared_ptr<App> createElfApp(const std::shared_ptr<AppManifest>& manifest);

}
#endif // ESP_PLATFORM
