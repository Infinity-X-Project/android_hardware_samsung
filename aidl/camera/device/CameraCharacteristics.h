/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <CameraMetadata.h>

namespace android::hardware::camera::device::implementation {

// The vendor owns source. Never acquire it into an owning CameraMetadata wrapper.
status_t copyCameraCharacteristics(const camera_metadata_t* source, bool systemOnly,
                                   common::helper::CameraMetadata* destination);

}  // namespace android::hardware::camera::device::implementation
