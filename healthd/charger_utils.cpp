/*
 * Copyright (C) 2019 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "charger_utils.h"

#include <android-base/logging.h>
#include <android-base/properties.h>
#include <android/hardware/health/2.1/IHealth.h>
#include <health/utils.h>
#include <health2impl/Health.h>

namespace android {
namespace hardware {
namespace health {

/**
 * Brief: creates the charger's built-in health implementation (the same default code the stock
 * health HAL service runs, configured by InitHealthdConfig).
 * @return a new in-process health implementation
 */
static sp<V2_1::IHealth> MakeBuiltinHealth() {
    auto config = std::make_unique<healthd_config>();
    InitHealthdConfig(config.get());
    return new V2_1::implementation::Health(std::move(config));
}

/**
 * Brief: returns the health HAL service, or the built-in implementation when the device asks
 * for it (ro.charger.use_builtin_health=true) or when no service is available.
 *
 * In charger mode the charger and the health HAL service start together and both wait for
 * hwservicemanager. On msm8974 (3.4 kernel binder), when the charger's first lookup came before
 * the HAL registered, hwservicemanager stopped receiving transactions: the charger and the HAL
 * stayed blocked forever, nothing was drawn and the bootloader's battery picture stayed on
 * screen. Devices whose HAL service is the stock default implementation lose nothing by using
 * the identical built-in one, which needs no binder at all.
 *
 * @return the health implementation to use; never null
 */
sp<V2_1::IHealth> GetHealthServiceOrDefault() {
    if (android::base::GetBoolProperty("ro.charger.use_builtin_health", false)) {
        LOG(INFO) << "Charger uses its built-in health implementation.";
        return MakeBuiltinHealth();
    }

    // No need to use get_health_service from libhealthhalutils that
    // checks for "backup" instance provided by healthd, since
    // V2_1::implementation::Health does the same thing.
    sp<V2_1::IHealth> service = V2_1::IHealth::getService();
    if (service != nullptr) {
        LOG(INFO) << "Charger uses health HAL service.";
    } else {
        LOG(WARNING) << "Charger uses system defaults.";
        service = MakeBuiltinHealth();
    }
    return service;
}

}  // namespace health
}  // namespace hardware
}  // namespace android
