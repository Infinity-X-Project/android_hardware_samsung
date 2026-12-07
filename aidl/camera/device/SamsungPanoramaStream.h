/* SPDX-License-Identifier: Apache-2.0 */
#pragma once
#include <cstdint>

namespace android::hardware::camera::device::implementation {
// Vendor use cases start at 0x10000. Only this precise, opt-in contract is
// translated; standard use cases and unknown vendor values are never hints.
inline constexpr int64_t kSamsungPanoramaStreamUseCase = 0x10022;
inline constexpr uint32_t kSamsungPanoramaStreamOption = 0x22;
inline bool isSamsungPanoramaStream(int64_t useCase, int type, int format,
                                    int width, int height) {
    return useCase == kSamsungPanoramaStreamUseCase && type == 0 && format == 35 &&
           width > 0 && height > 0 && !(width & 1) && !(height & 1);
}
}
