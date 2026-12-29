// SPDX-License-Identifier: Apache-2.0
#include <gui/SensorManager.h>
#include <utils/Mutex.h>
#include <utils/String16.h>
#include <cstring>

// HTC's singleton locks this mutex and allocates 36 bytes on first use.
// Store only a borrowed pointer there. Never construct the larger N object
// in the blob's allocation or connect to sensorservice during dlopen.
using namespace android;
extern "C" {
Mutex holiday_lock asm("_ZN7android9SingletonINS_13SensorManagerEE5sLockE");
void *holiday_instance asm("_ZN7android9SingletonINS_13SensorManagerEE9sInstanceE") = nullptr;
void holiday_init(void *) asm("_ZN7android13SensorManagerC1Ev");
void holiday_init(void *storage) {
    SensorManager *manager = &SensorManager::getInstanceForPackage(String16(""));
    memcpy(storage, &manager, sizeof(manager));
}
}

static SensorManager& managerFor(void *storage) {
    SensorManager *manager;
    memcpy(&manager, storage, sizeof(manager));
    return *manager;
}

// Keep the C++ strong-pointer return ABI of the legacy member function.
sp<SensorEventQueue> holidayQueue(void *) asm("_ZN7android13SensorManager16createEventQueueEv");
sp<SensorEventQueue> holidayQueue(void *storage) {
    return managerFor(storage).createEventQueue();
}

extern "C" const Sensor *holiday_camera_default_sensor_for_legacy_00008(void *storage, int type) {
    return managerFor(storage).getDefaultSensor(type);
}
