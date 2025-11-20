#include "CloudWiFiSetupRK.h"

CloudWiFiSetupRK *CloudWiFiSetupRK::_instance;

// [static]
CloudWiFiSetupRK &CloudWiFiSetupRK::instance() {
    if (!_instance) {
        _instance = new CloudWiFiSetupRK();
    }
    return *_instance;
}

CloudWiFiSetupRK::CloudWiFiSetupRK() {
}

CloudWiFiSetupRK::~CloudWiFiSetupRK() {
}

void CloudWiFiSetupRK::setup() {
    os_mutex_recursive_create(&mutex);

    thread = new Thread("CloudWiFiSetupRK", [this]() { return threadFunction(); }, OS_THREAD_PRIORITY_DEFAULT, 3072);
}

os_thread_return_t CloudWiFiSetupRK::threadFunction(void) {
    while(true) {
        // Put your code to run in the worker thread here
        delay(1);
    }
}

