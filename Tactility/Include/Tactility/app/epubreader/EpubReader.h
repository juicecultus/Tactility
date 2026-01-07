#pragma once

#include <string>
#include <Tactility/app/AppManifest.h>

namespace tt::app::epubreader {

extern const AppManifest manifest;

/**
 * @brief Start the EPUB Reader app with a specific file
 * @param file The absolute path to the EPUB file
 * @return The launch ID
 */
LaunchId start(const std::string& file);

} // namespace tt::app::epubreader
