/* SPDX-License-Identifier: Apache-2.0 */

#include "CameraCharacteristics.h"
#include "SamsungPanoramaStream.h"

#include <algorithm>
#include <vector>

namespace android::hardware::camera::device::implementation {

status_t copyCameraCharacteristics(const camera_metadata_t* source, bool systemOnly,
                                   common::helper::CameraMetadata* destination) {
    if (source == nullptr || destination == nullptr) return BAD_VALUE;

    // Assignment clones; the raw-pointer constructor would take ownership.
    *destination = source;
    if (destination->isEmpty()) return NO_MEMORY;
#if defined(SAMSUNG_CAMERA_PANORAMA_STREAM_BRIDGE) && defined(__LP64__)
    // Only advertise the explicit vendor contract on rear-facing cameras.
    // This does not claim Android's STREAM_USE_CASE capability or add modes.
    const auto facing = destination->find(ANDROID_LENS_FACING);
    if (facing.count == 1 && facing.data.u8[0] == ANDROID_LENS_FACING_BACK) {
        const auto existing = destination->find(ANDROID_SCALER_AVAILABLE_STREAM_USE_CASES);
        std::vector<int64_t> useCases{0};
        if (existing.count) useCases.assign(existing.data.i64, existing.data.i64 + existing.count);
        if (std::find(useCases.begin(), useCases.end(), kSamsungPanoramaStreamUseCase) == useCases.end())
            useCases.push_back(kSamsungPanoramaStreamUseCase);
        auto result = destination->update(ANDROID_SCALER_AVAILABLE_STREAM_USE_CASES,
                                          useCases.data(), useCases.size());
        if (result != OK) return result;
        const auto existingKeys = destination->find(ANDROID_REQUEST_AVAILABLE_CHARACTERISTICS_KEYS);
        std::vector<int32_t> keys;
        if (existingKeys.count) keys.assign(existingKeys.data.i32, existingKeys.data.i32 + existingKeys.count);
        if (std::find(keys.begin(), keys.end(), ANDROID_SCALER_AVAILABLE_STREAM_USE_CASES) == keys.end())
            keys.push_back(ANDROID_SCALER_AVAILABLE_STREAM_USE_CASES);
        result = destination->update(ANDROID_REQUEST_AVAILABLE_CHARACTERISTICS_KEYS, keys.data(), keys.size());
        if (result != OK) return result;
    }
#endif
    if (!systemOnly) return OK;

    const auto capabilities = destination->find(ANDROID_REQUEST_AVAILABLE_CAPABILITIES);
    std::vector<uint8_t> values;
    if (capabilities.count > 0) {
        values.assign(capabilities.data.u8, capabilities.data.u8 + capabilities.count);
    }
    constexpr uint8_t systemCamera = ANDROID_REQUEST_AVAILABLE_CAPABILITIES_SYSTEM_CAMERA;
    if (std::find(values.begin(), values.end(), systemCamera) == values.end()) {
        values.push_back(systemCamera);
    }
    return destination->update(ANDROID_REQUEST_AVAILABLE_CAPABILITIES, values.data(),
                               values.size());
}

}  // namespace android::hardware::camera::device::implementation
