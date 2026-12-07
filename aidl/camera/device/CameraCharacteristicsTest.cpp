/* SPDX-License-Identifier: Apache-2.0 */

#include "CameraCharacteristics.h"
#include "SamsungPanoramaStream.h"
#include <algorithm>

#include <gtest/gtest.h>
#include <cstring>
#include <vector>

namespace android::hardware::camera::device::implementation {
namespace {

using common::helper::CameraMetadata;

TEST(CameraCharacteristics, PublicMetadataIsCopiedAndRemainsUnchanged) {
    CameraMetadata vendor;
    const uint8_t capabilities[] = {ANDROID_REQUEST_AVAILABLE_CAPABILITIES_BACKWARD_COMPATIBLE,
                                    ANDROID_REQUEST_AVAILABLE_CAPABILITIES_MANUAL_SENSOR};
    ASSERT_EQ(OK, vendor.update(ANDROID_REQUEST_AVAILABLE_CAPABILITIES, capabilities, 2));
    const int32_t orientation = 90;
    ASSERT_EQ(OK, vendor.update(ANDROID_SENSOR_ORIENTATION, &orientation, 1));
    const camera_metadata_t* source = vendor.getAndLock();
    const size_t sourceSize = get_camera_metadata_size(source);
    const auto* sourceBytes = reinterpret_cast<const uint8_t*>(source);
    const std::vector<uint8_t> originalBytes(sourceBytes, sourceBytes + sourceSize);
    for (int i = 0; i < 3; ++i) {
        CameraMetadata result;
        ASSERT_EQ(OK, copyCameraCharacteristics(source, false, &result));
        const camera_metadata_t* copy = result.getAndLock();
        EXPECT_NE(source, copy);
        EXPECT_EQ(get_camera_metadata_entry_count(source), get_camera_metadata_entry_count(copy));
        result.unlock(copy);
        const auto copiedFlags = result.find(ANDROID_REQUEST_AVAILABLE_CAPABILITIES);
        ASSERT_EQ(2u, copiedFlags.count);
        EXPECT_EQ(capabilities[0], copiedFlags.data.u8[0]);
        EXPECT_EQ(capabilities[1], copiedFlags.data.u8[1]);
        const auto copiedOrientation = result.find(ANDROID_SENSOR_ORIENTATION);
        ASSERT_EQ(1u, copiedOrientation.count);
        EXPECT_EQ(orientation, copiedOrientation.data.i32[0]);
        EXPECT_EQ(0, memcmp(originalBytes.data(), source, sourceSize));
    }
    vendor.unlock(source);
}

TEST(CameraCharacteristics, StockModeDoesNotMutateVendorOrPublicCapabilities) {
    CameraMetadata vendor;
    const uint8_t capability = ANDROID_REQUEST_AVAILABLE_CAPABILITIES_BACKWARD_COMPATIBLE;
    ASSERT_EQ(OK, vendor.update(ANDROID_REQUEST_AVAILABLE_CAPABILITIES, &capability, 1));
    const camera_metadata_t* source = vendor.getAndLock();
    {
        CameraMetadata stock;
        ASSERT_EQ(OK, copyCameraCharacteristics(source, true, &stock));
        const auto flags = stock.find(ANDROID_REQUEST_AVAILABLE_CAPABILITIES);
        ASSERT_EQ(2u, flags.count);
        EXPECT_EQ(capability, flags.data.u8[0]);
        EXPECT_EQ(ANDROID_REQUEST_AVAILABLE_CAPABILITIES_SYSTEM_CAMERA, flags.data.u8[1]);

        CameraMetadata repeated;
        const auto* stockBuffer = stock.getAndLock();
        ASSERT_EQ(OK, copyCameraCharacteristics(stockBuffer, true, &repeated));
        stock.unlock(stockBuffer);
        EXPECT_EQ(2u, repeated.find(ANDROID_REQUEST_AVAILABLE_CAPABILITIES).count);
    }
    vendor.unlock(source);
    const auto original = vendor.find(ANDROID_REQUEST_AVAILABLE_CAPABILITIES);
    ASSERT_EQ(1u, original.count);
    EXPECT_EQ(capability, original.data.u8[0]);
}

TEST(SamsungPanoramaStream, RejectsStandardWrongFormatAndInputStreams) {
    EXPECT_TRUE(isSamsungPanoramaStream(kSamsungPanoramaStreamUseCase, 0, 35, 4032, 3024));
    EXPECT_TRUE(isSamsungPanoramaStream(kSamsungPanoramaStreamUseCase, 0, 35, 4608, 3456));
    EXPECT_FALSE(isSamsungPanoramaStream(0, 0, 35, 4032, 3024));
    EXPECT_FALSE(isSamsungPanoramaStream(1, 0, 35, 4032, 3024));
    EXPECT_FALSE(isSamsungPanoramaStream(0x10023, 0, 35, 4032, 3024));
    EXPECT_FALSE(isSamsungPanoramaStream(kSamsungPanoramaStreamUseCase, 1, 35, 4032, 3024));
    EXPECT_FALSE(isSamsungPanoramaStream(kSamsungPanoramaStreamUseCase, 0, 256, 4032, 3024));
    EXPECT_FALSE(isSamsungPanoramaStream(kSamsungPanoramaStreamUseCase, 0, 35, 4031, 3024));
}

TEST(CameraCharacteristics, PanoramaContractIsRearOnlyAndNeverMutatesSource) {
    for (uint8_t facing : {uint8_t(ANDROID_LENS_FACING_FRONT), uint8_t(ANDROID_LENS_FACING_BACK)}) {
        CameraMetadata vendor;
        ASSERT_EQ(OK, vendor.update(ANDROID_LENS_FACING, &facing, 1));
        const int64_t originalCases[] = {0, 1};
        ASSERT_EQ(OK, vendor.update(ANDROID_SCALER_AVAILABLE_STREAM_USE_CASES, originalCases, 2));
        const camera_metadata_t* source = vendor.getAndLock();
        CameraMetadata result;
        ASSERT_EQ(OK, copyCameraCharacteristics(source, false, &result));
        vendor.unlock(source);
        EXPECT_EQ(2u, vendor.find(ANDROID_SCALER_AVAILABLE_STREAM_USE_CASES).count);
        const auto cases = result.find(ANDROID_SCALER_AVAILABLE_STREAM_USE_CASES);
#if defined(SAMSUNG_CAMERA_PANORAMA_STREAM_BRIDGE) && defined(__LP64__)
        if (facing == ANDROID_LENS_FACING_BACK) {
            EXPECT_EQ(3u, cases.count);
            EXPECT_EQ(kSamsungPanoramaStreamUseCase, cases.data.i64[2]);
            const auto keys = result.find(ANDROID_REQUEST_AVAILABLE_CHARACTERISTICS_KEYS);
            EXPECT_NE(keys.data.i32 + keys.count,
                      std::find(keys.data.i32, keys.data.i32 + keys.count,
                                ANDROID_SCALER_AVAILABLE_STREAM_USE_CASES));
            CameraMetadata repeated;
            const auto* copy = result.getAndLock();
            ASSERT_EQ(OK, copyCameraCharacteristics(copy, false, &repeated));
            result.unlock(copy);
            EXPECT_EQ(3u, repeated.find(ANDROID_SCALER_AVAILABLE_STREAM_USE_CASES).count);
        } else EXPECT_EQ(2u, cases.count);
#else
        EXPECT_EQ(2u, cases.count);
#endif
    }
}

TEST(CameraCharacteristics, RejectsNullArguments) {
    CameraMetadata result;
    EXPECT_EQ(BAD_VALUE, copyCameraCharacteristics(nullptr, true, &result));
    EXPECT_EQ(BAD_VALUE, copyCameraCharacteristics(nullptr, false, nullptr));
}

}  // namespace
}  // namespace android::hardware::camera::device::implementation
