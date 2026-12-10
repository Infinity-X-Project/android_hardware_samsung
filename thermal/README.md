# Samsung thermal HAL

This is the Pixel AIDL thermal implementation hosted in the Samsung hardware
repository for Exynos device integration. The upstream implementation was
imported from `hardware/google/pixel/thermal` at
`8bd3c71cf2be40cfbe8f5a4b9bf5574ee9fbc624`. Original source headers and
licenses are retained.

The local addition is explicit `ReadOnly` cooling-device support. Kernel
thermal governors own the CPU, GPU and ISP frequency/FPS requests. The HAL
continues reporting current cooling states and sensor callbacks without
registering writers, clearing kernel states, or expecting HAL request votes
for those devices. Configuring a HAL throttling binding to a read-only cooler
is rejected. Writable cooling devices keep their existing behavior.

Products select `hardware/samsung/thermal` in `PRODUCT_SOONG_NAMESPACES`
instead of `hardware/google/pixel/thermal`. Module, executable, init-service
and VINTF names are retained for compatibility with existing SELinux and
service configuration. Only one of these thermal namespaces may be exported
to Make for a product. Other Google Pixel components remain upstream.

Infinity and Ressurected share the same source and device configuration.
The device's `configs/thermal/README.md` documents kernel cooling ownership.
The native parser/logger regression harness in the build evidence was run
against the actual HAL objects on beyond2lte; it validates read-only settings,
retained sensors and writable-policy compatibility.
