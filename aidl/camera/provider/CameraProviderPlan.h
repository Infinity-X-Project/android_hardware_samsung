/* SPDX-License-Identifier: Apache-2.0 */
#pragma once
#include <set>
#include <vector>
namespace android::hardware::camera::provider::implementation {
struct ProviderCameraId { int id; bool systemOnly; bool required; };
inline std::vector<ProviderCameraId> makeProviderCameraIds(
        int baseCount, const std::vector<int>& extras, const std::vector<int>& stock,
        bool stockOnly) {
    std::vector<ProviderCameraId> result;
    std::set<int> seen;
    auto add = [&](int id, bool systemOnly, bool required) {
        if (id >= 0 && seen.insert(id).second) result.push_back({id, systemOnly, required});
    };
    if (stockOnly) {
        // A stock mode must never duplicate an existing public camera ID.
        std::set<int> publicIds(extras.begin(), extras.end());
        for (int id = 0; id < baseCount; ++id) publicIds.insert(id);
        for (int id : stock) if (!publicIds.count(id)) add(id, true, false);
    } else {
        for (int id = 0; id < baseCount; ++id) add(id, false, true);
        for (int id : extras) add(id, false, false);
    }
    return result;
}
#ifdef SAMSUNG_STOCK_MODE_PROVIDER_ONLY
inline constexpr bool kStockModeProviderOnly = true;
#else
inline constexpr bool kStockModeProviderOnly = false;
#endif
inline constexpr const char* cameraProviderInstance() {
    return kStockModeProviderOnly ? "/internal/1" : "/internal/0";
}
} // namespace android::hardware::camera::provider::implementation
