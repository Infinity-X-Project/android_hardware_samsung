/*
 * SPDX-License-Identifier: Apache-2.0
 */

#include "CameraIdRegistry.h"
#include "CameraProviderPlan.h"

#include <cstdlib>
#include <iostream>

using android::hardware::camera::provider::implementation::CameraIdRegistry;

static void expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

int main() {
    CameraIdRegistry ids;
    for (int id : {0, 1, 2, 3, 52}) expect(ids.add(id), "Cannot register a public lens");
    expect(ids.contains("52"), "Sparse built-in ID 52 was classified as external");
    expect(!ids.isSystemOnly("52"), "Public telephoto was hidden from Camera2 apps");
    expect(!ids.contains("4"), "A gap in the ID sequence was classified as internal");
    expect(!ids.contains("100"), "An external camera was classified as internal");

    expect(ids.add(20, true), "Cannot register an optional stock mode");
    expect(ids.contains("20"), "Stock mode is not registered as internal");
    expect(ids.isSystemOnly("20"), "Stock mode would leak into ordinary app lists");
    expect(!ids.add(52, true), "A duplicate stock entry changed public lens registration");
    expect(!ids.isSystemOnly("52"), "A duplicate stock entry hid a public camera");
    expect(!ids.add(-1), "Disabled camera ID -1 was accepted");
    expect(!ids.contains("-1"), "Invalid camera ID was registered");

    CameraIdRegistry f62;
    expect(f62.add(52) && f62.add(54), "F62 auxiliary IDs were rejected");
    expect(!f62.isSystemOnly("52") && !f62.isSystemOnly("54"),
           "F62 public depth/macro configuration changed");
    using android::hardware::camera::provider::implementation::makeProviderCameraIds;
    const auto publicIds = makeProviderCameraIds(4, {52}, {20, 21, 22}, false);
    expect(publicIds.size() == 5, "Stock enablement changed public provider count");
    for (const auto& camera : publicIds) {
        expect(!camera.systemOnly, "Public provider includes a system-only camera");
        expect(camera.id < 4 || camera.id == 52, "Logical mode leaked into public provider");
    }
    const auto stockIds = makeProviderCameraIds(4, {52}, {20, 21, 22, 52, 0, -1, 21}, true);
    expect(stockIds.size() == 3, "Stock provider accepted public/duplicate/disabled IDs");
    for (const auto& camera : stockIds) {
        expect(camera.systemOnly && !camera.required, "Stock mode is not optional/system-only");
        expect(camera.id >= 20 && camera.id <= 22, "Unexpected stock camera ID");
    }
    expect(makeProviderCameraIds(4, {}, {20, 21}, false).size() == 4,
           "S10e public provider enumeration changed");
    expect(makeProviderCameraIds(4, {52, 54}, {20, 22, 23}, false).size() == 6,
           "F62 public depth/macro enumeration changed");
#ifdef SAMSUNG_STOCK_MODE_PROVIDER_ONLY
    expect(std::string(android::hardware::camera::provider::implementation::cameraProviderInstance())
                   == "/internal/1", "Stock service would replace public service");
#else
    expect(std::string(android::hardware::camera::provider::implementation::cameraProviderInstance())
                   == "/internal/0", "Public service instance changed");
#endif
    std::cout << "Camera ID registry checks passed\n";
    return EXIT_SUCCESS;
}
