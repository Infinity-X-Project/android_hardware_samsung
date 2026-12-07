S10+ Panorama stream bridge (experimental)
=========================================

This bridge is enabled only by beyond2lte/camera/BoardConfigCamera.mk using
samsungCameraVars.panorama_stream_bridge. Other devices retain the existing ABI
and need their own verification before opting in.

Contract
--------
The provider advertises vendor stream use case 0x10022 on rear cameras. A client
must explicitly select this value on an OUTPUT YUV_420_888 stream. Default and
standard stream use cases keep the existing behavior. This is not an additional
camera ID, an Android STREAM_USE_CASE capability claim, or a package-name gate.

On the verified 64-bit Exynos9820 API31 vendor ABI:
- camera3_stream_t.reserved[0] starts at offset 0x38. Its low 32 bits carry the
  Samsung stream option; the Panorama contract sends 0x22.
- camera3_device_ops_t.reserved[0] is HAL3_camera_device_set_parameters, with
  signature int(const camera3_device_t*, const char*). It accepts the flattened
  parameter samsungcamera=true before configure_streams. Sessions reconfigured
  back to default explicitly restore samsungcamera=false.
- The vendor m_setStreamInfo discards stream options for clients that have not
  initialized the Samsung session. Both parts are necessary.

Evidence: active S10+ vendor libexynoscamera3.so Build ID
460a1194017645f93dfce1b45dd22014, m_setStreamInfo disassembly and the camera module's
.gnu_debugdata symbols / ops table. Do not apply these offsets or callbacks to
another vendor ABI based solely on a shared SoC name.

The bridge does not expand the static stream map, alias lenses, clamp dimensions,
or implement Samsung image processing. Clients must request supported dimensions.
The app's packed NV21 conversion must use the actual ImageReader plane strides;
full-resolution mode must keep stitcher input size consistent with that stream.

Validation
----------
Run samsung_camera_characteristics_test for both architectures and the common
device-profile make tests. Verify explicit vendor-stream routing and actual
full-resolution frames on hardware, then standard Photo/Video, third-party app
handoff, torch and every public lens. Successful compilation is not evidence
that full-resolution stitching and output work.
