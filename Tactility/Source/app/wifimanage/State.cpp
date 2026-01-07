#include <Tactility/app/wifimanage/WifiManagePrivate.h>

namespace tt::app::wifimanage {

void State::setScanning(bool isScanning) {
    if (mutex.lock(10 / portTICK_PERIOD_MS)) {
        scanning = isScanning;
        scannedAfterRadioOn |= isScanning;
        mutex.unlock();
    }
}

void State::setRadioState(service::wifi::RadioState state) {
    if (mutex.lock(10 / portTICK_PERIOD_MS)) {
        radioState = state;
        if (radioState == service::wifi::RadioState::Off) {
            scannedAfterRadioOn = false;
        }
        mutex.unlock();
    }
}

service::wifi::RadioState State::getRadioState() const {
    if (mutex.lock(10 / portTICK_PERIOD_MS)) {
        auto result = radioState;
        mutex.unlock();
        return result;
    }
    return service::wifi::RadioState::Off;
}

bool State::isScanning() const {
    if (mutex.lock(10 / portTICK_PERIOD_MS)) {
        bool result = scanning;
        mutex.unlock();
        return result;
    }
    return false;
}

void State::updateApRecords() {
    if (mutex.lock(10 / portTICK_PERIOD_MS)) {
        apRecords = service::wifi::getScanResults();
        mutex.unlock();
    }
}

void State::setConnectSsid(const std::string& ssid) {
    if (mutex.lock(10 / portTICK_PERIOD_MS)) {
        connectSsid = ssid;
        mutex.unlock();
    }
}

std::string State::getConnectSsid() const {
    if (mutex.lock(10 / portTICK_PERIOD_MS)) {
        auto result = connectSsid;
        mutex.unlock();
        return result;
    }
    return "";
}

} // namespace
