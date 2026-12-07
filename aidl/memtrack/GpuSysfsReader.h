
#pragma once

#include <inttypes.h>
#include <sys/types.h>

namespace GpuSysfsReader {
uint64_t getDmaBufGpuMem(pid_t pid = 0);
uint64_t getGpuMemTotal(pid_t pid = 0);
uint64_t getPrivateGpuMem(pid_t pid = 0);

// Kernel Panfrost memory accounting is exposed on the GPU platform device.
// The same byte counters are available globally and under kprcs/<tgid>/.
constexpr char kSysfsDevicePath[] = "/sys/devices/platform/18500000.gpu";
constexpr char kProcessDir[] = "kprcs";
constexpr char kMappedDmaBufsDir[] = "dma_bufs";
constexpr char kTotalGpuMemNode[] = "total_gpu_mem";
constexpr char kDmaBufGpuMemNode[] = "dma_buf_gpu_mem";
}  // namespace GpuSysfsReader
