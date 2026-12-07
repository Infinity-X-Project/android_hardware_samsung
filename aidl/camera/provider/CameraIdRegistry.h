/*
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <map>
#include <string>

namespace android::hardware::camera::provider::implementation {

// Camera IDs are sparse, not indices into the number of cameras. Keep optional
// stock modes separate from public cameras without changing existing IDs.
class CameraIdRegistry {
  public:
    bool add(int id, bool systemOnly = false) {
        return id >= 0 && mIds.emplace(std::to_string(id), systemOnly).second;
    }

    bool contains(const std::string& id) const { return mIds.count(id) != 0; }

    bool isSystemOnly(const std::string& id) const {
        auto it = mIds.find(id);
        return it != mIds.end() && it->second;
    }

  private:
    std::map<std::string, bool> mIds;
};

}  // namespace android::hardware::camera::provider::implementation
