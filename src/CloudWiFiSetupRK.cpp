#include "CloudWiFiSetupRK.h"

CloudWiFiSetupRK *CloudWiFiSetupRK::_instance;

static Logger _log("app.wifiSetup");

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

    if (eventPrefix.length() == 0) {
        eventPrefix = System.deviceID() + String("/wifiSetup/");
    }

    thread = new Thread("CloudWiFiSetupRK", [this]() { return threadFunction(); }, OS_THREAD_PRIORITY_DEFAULT, 3072);

    Particle.function(functionName, &CloudWiFiSetupRK::functionHandler, this);
}

void CloudWiFiSetupRK::queueToPublish(const char *eventNameSuffix, const Variant &eventData) {
    EventSuffixAndData eventSuffixAndData;

    eventSuffixAndData.eventNameSuffix = eventNameSuffix;
    eventSuffixAndData.eventData = eventData;
    toPublish.append(eventSuffixAndData);
}


 // [static]

 SecurityType CloudWiFiSetupRK::securityTypeFromString(const char *str) {
    SecurityType result = (SecurityType)WLAN_SEC_NOT_SET; // 0xff

    if (strcmp(str, "UNSEC") == 0) {
        result = UNSEC;
    }
    else
    if (strcmp(str, "WEP") == 0) {
        result = WEP;
    }
    else
    if (strcmp(str, "WPA") == 0) {
        result = WPA;
    }
    else
    if (strcmp(str, "WPA2") == 0) {
        result = WPA2;
    }
    else
    if (strcmp(str, "WPA_ENTERPRISE") == 0) {
        result = WPA_ENTERPRISE;
    }
    else
    if (strcmp(str, "WPA2_ENTERPRISE") == 0) {
        result = WPA2_ENTERPRISE;
    }
    else
    if (strcmp(str, "WPA3") == 0) {
        result = WPA3;
    }


    return result;
 }


 // [static]
const char *CloudWiFiSetupRK::stringFromSecurityType(SecurityType securityType) {
    const char *result = "UNKNOWN";

    switch(securityType) {
        case UNSEC:
            result = "UNSEC";
            break;

        case WEP:
            result = "WEP";
            break;

        case WPA:
            result = "WPA";
            break;

        case WPA2:
            result = "WPA2";
            break;

        case WPA_ENTERPRISE:
            result = "WPA_ENTERPRISE";
            break;

        case WPA2_ENTERPRISE:
            result = "WPA2_ENTERPRISE";
            break;

        case WPA3:
            result = "WPA3";
            break;

        // No default case to generate a warning if a case is missing
    }

    return result;
}

// [static]
const char *CloudWiFiSetupRK::stringFromWLanSecurityType(WLanSecurityType securityType) {
    const char *result = "UNKNOWN";

    switch(securityType) {
        case WLAN_SEC_UNSEC:
            result = "UNSEC";
            break;

        case WLAN_SEC_WEP:
            result = "WEP";
            break;

        case WLAN_SEC_WPA:
            result = "WPA";
            break;

        case WLAN_SEC_WPA2:
            result = "WPA2";
            break;

        case WLAN_SEC_WPA_ENTERPRISE:
            result = "WPA_ENTERPRISE";
            break;

        case WLAN_SEC_WPA2_ENTERPRISE:
            result = "WPA2_ENTERPRISE";
            break;

        case WLAN_SEC_WPA3:
            result = "WPA3";
            break;

        // No default case to generate a warning if a case is missing
    }

    return result;    
}


// [static]
WLanSecurityCipher CloudWiFiSetupRK::securityCipherFromString(const char *str) {
    WLanSecurityCipher result = WLAN_CIPHER_NOT_SET; // 0
    if (strcmp(str, "AES") == 0) {
        result = WLAN_CIPHER_AES;
    }
    else
    if (strcmp(str, "TKIP") == 0) {
        result = WLAN_CIPHER_TKIP;
    }
    else
    if (strcmp(str, "AES_TKIP") == 0) {
        result = WLAN_CIPHER_AES_TKIP;
    }
    
    return result;
}


// [static]
const char *CloudWiFiSetupRK::stringFromSecurityCipher(WLanSecurityCipher cipher) {
    const char *result = "NOT_SET";

    switch(cipher) {
        case WLAN_CIPHER_NOT_SET:
            // Already set above
            break;

        case WLAN_CIPHER_AES:
            result = "AES";
            break;

        case WLAN_CIPHER_TKIP:
            result = "TKIP";
            break;

        case WLAN_CIPHER_AES_TKIP:
            result = "AES_TKIP"; // this is either AES or TKIP
            break;
   
        // No default case to generate a warning if a case is missing
    }

    return result;
}


// [static]
void CloudWiFiSetupRK::wiFiCredentialsFromVariant(WiFiCredentials &dst, const Variant &src) {
    if (src.has("security")) {
        dst.setSecurity(securityTypeFromString(src.get("security").toString()));
    }
    if (src.has("ssid")) {
        dst.setSsid(src.get("ssid").toString());
    }
    if (src.has("cipher")) {
        dst.setCipher(securityCipherFromString(src.get("cipher").toString()));
    }
    if (src.has("password")) {
        dst.setPassword(src.get("password").toString());
    }
    if (src.has("channel")) {
        dst.setChannel(src.get("channel").toInt());
    }
    if (src.has("hidden")) {
        dst.setHidden(src.get("hidden").toBool());
    }
    if (src.has("validate")) {
        dst.setValidate(src.get("validate").toBool());
    }
    
    // There are a bunch of Enterprise Wi-Fi options that aren't included here since they're not supported on any current devices
    // but could be added in the future if desired.
}

// [static]
String CloudWiFiSetupRK::stringFromBSSID(const uint8_t *bssid) {
    char temp[20];
    snprintf(temp, sizeof(temp) - 1, "%02x:%02x:%02x:%02x:%02x:%02x", bssid[0], bssid[1], bssid[2], bssid[3], bssid[4], bssid[5]);

    return String(temp);
}


// [static]
Variant CloudWiFiSetupRK::variantFromWiFiAccessPoint(const WiFiAccessPoint &src) {
    Variant result;

    result.set("ssid", src.ssid);
    
    result.set("bssid", stringFromBSSID(src.bssid));

    if (src.security != WLAN_SEC_NOT_SET) {
        result.set("security", stringFromWLanSecurityType(src.security));
    } 

    if (src.cipher != WLAN_CIPHER_NOT_SET) {
        result.set("cipher", stringFromSecurityCipher(src.cipher));
    }

    if (src.channel != 0) {
        result.set("channel", src.channel);
    }

    if (src.rssi != 0) {
        result.set("rssi", src.rssi);
    }

    if (src.maxDataRate != 0) {
        result.set("maxDataRate", src.maxDataRate);
    }

    return result;
}

// [static]
void CloudWiFiSetupRK::networkInterfaceConfigFromVariant(NetworkInterfaceConfig &dst, const Variant &src) {
    // TODO: Implement this for setting static IP support
}


os_thread_return_t CloudWiFiSetupRK::threadFunction(void) {
    while(true) {
        // Put your code to run in the worker thread here
        publishStateHandler(*this);
        
        // Monitor the state of Wi-Fi ready
        if (WiFi.ready()) {
            if (!lastWiFiReady) {
                lastWiFiReady = true;

                // Transitioned to ready
                _log.info("Transition to WiFi.ready");
                publishWiFiStatus();
            }
        }
        else {
            if (lastWiFiReady) {
                lastWiFiReady = false;

                // Transitioned to not ready
                _log.info("Transition to not WiFi.ready");
                publishWiFiStatus();
            }
        }

        networkOpStateHandler(*this);

        delay(1);
    }
}


void CloudWiFiSetupRK::publishWiFiStatus() {
    Variant obj;

    bool ready = WiFi.ready();
    obj.set("ready", ready);
    if (ready) {
        obj.set("SSID", WiFi.SSID());
        obj.set("localIP", WiFi.localIP().toString());

        uint8_t bssid[6];
        WiFi.BSSID(bssid);
        obj.set("BSSID", stringFromBSSID(bssid));

        const char *connectionInterface = "unknown";
        if (Particle.connectionInterface() == WiFi) {
            connectionInterface = "WiFi";
        } else if (Particle.connectionInterface() == Cellular) {
            connectionInterface = "Cellular";
        } else if (Particle.connectionInterface() == Ethernet) {
            connectionInterface = "Eternet";
        }
        obj.set("connectionInterface", connectionInterface);
    }

    queueToPublish("wifiStatus", obj);    
}

//
// state handlers
//
void CloudWiFiSetupRK::statePublishIdle() {
    if (!Particle.connected()) {
        return;
    }

    EventSuffixAndData eventSuffixAndData;

    WITH_LOCK(*this) {
        if (toPublish.isEmpty()) {
            // Nothing to publish
            return;
        }
        eventSuffixAndData = toPublish.first();
    }
    
    // Prepare CloudEvent for sending
    event.name(eventPrefix + eventSuffixAndData.eventNameSuffix);
    event.data(eventSuffixAndData.eventData);

    _log.trace("publishing %s", event.name());

    publishStateHandler = &CloudWiFiSetupRK::statePublishWaitReady;
}

void CloudWiFiSetupRK::statePublishWaitReady() {

    if (!Particle.connected()) {
        // Not cloud connected, wait until connected
        return;
    }
    if (!CloudEvent::canPublish(event.size())) {
        // Rate limited
        return;
    }
    if (!Particle.publish(event)) {
        // TODO: Possibly should discard queue element here instead
        _log.error("published failed immediately, wait and retry");
        publishStateHandler = &CloudWiFiSetupRK::statePublishWaitRetry;
        publishStateTime = millis();
        return;
    }

    publishStateHandler = &CloudWiFiSetupRK::statePublishWaitPublished;

}


void CloudWiFiSetupRK::statePublishWaitPublished() {

    if (event.isSent()) {
        _log.trace("publish succeeded");
        event.clear();

        WITH_LOCK(*this) {
            // Remove the event since it was published
            if (!toPublish.isEmpty()) {
                toPublish.takeFirst();
            }
        }

        publishStateHandler = &CloudWiFiSetupRK::statePublishIdle;
    }
    else 
    if (!event.isOk()) {
        _log.info("publish failed error=%d", event.error());
        event.clear();

        publishStateHandler = &CloudWiFiSetupRK::statePublishWaitRetry;
        publishStateTime = millis();
    }
}

void CloudWiFiSetupRK::statePublishWaitRetry() {
    if (millis() - publishStateTime >= 30000) {
        // Done waiting, start over from beginning
        publishStateHandler = &CloudWiFiSetupRK::statePublishIdle;
        return;
    }
}

// 
// network op state handlers
//
void CloudWiFiSetupRK::stateNetworkOpIdle() {
    if (networkOpQueue.isEmpty()) {
        return;
    }

    int op = networkOpQueue.takeFirst();
    switch(op) {
        case networkOpWiFiDisconnect:
            _log.info("networkOpWiFiDisconnect");
            WiFi.disconnect();
            networkOpStateHandler = &CloudWiFiSetupRK::stateNetworkOpWaitWiFiDisconnected;
            break;

        case networkOpWiFiConnect:
            _log.info("networkOpWiFiConnect");
            WiFi.connect();
            break;

        case networkOpCloudDisconnect:
            _log.info("networkOpCloudDisconnect");
            Particle.disconnect();
            networkOpStateHandler = &CloudWiFiSetupRK::stateNetworkOpWaitCloudDisconnected;
            break;

        case networkOpCloudConnect:
            _log.info("networkOpCloudConnect");
            Particle.connect();
            break;

        case networkOpWait2s:
            _log.info("networkOpWait2s");
            networkOpStateTime = millis();
            networkOpStateHandler = &CloudWiFiSetupRK::stateNetworkOpWait2s;
            break;

    }
}

void CloudWiFiSetupRK::stateNetworkOpWait2s() {
    if (millis() - networkOpStateTime < 2000) {
        return;
    }

    networkOpStateHandler = &CloudWiFiSetupRK::stateNetworkOpIdle;
}

void CloudWiFiSetupRK::stateNetworkOpWaitWiFiDisconnected() {
    if (WiFi.ready()) {
        return;
    }

    networkOpStateHandler = &CloudWiFiSetupRK::stateNetworkOpIdle;
}
void CloudWiFiSetupRK::stateNetworkOpWaitCloudDisconnected() {
    if (!Particle.disconnected()) {
        return;
    }

    networkOpStateHandler = &CloudWiFiSetupRK::stateNetworkOpIdle;
}



int CloudWiFiSetupRK::functionHandler(String cmd) {
    int result = SYSTEM_ERROR_NOT_SUPPORTED;
    Variant reqObj = Variant::fromJSON(cmd);
    if (!reqObj.isMap() || !reqObj.has("op")) {
        _log.trace("function call not JSON");
        return result;
    }

    String op = reqObj.get("op").toString();
    if (op == "wifiScan") { // Scan for networks
        static size_t MAX_AP = 30;

        WiFiAccessPoint *aps = new WiFiAccessPoint[MAX_AP];
        if (aps) {
            VariantArray array;

            int count = WiFi.scan(aps, MAX_AP);
            if (count > 0) {
                for(int ii = 0; ii < count; ii++) {
                    // Skip access points that don't have an SSID
                    if (aps[ii].ssid[0] != 0) {
                        array.append(variantFromWiFiAccessPoint(aps[ii]));
                    }
                }
            }
            queueToPublish("wifiScan", array);
            result = SYSTEM_ERROR_NONE; // 0

            delete[] aps;
        }
        else {
            result = SYSTEM_ERROR_NO_MEMORY;
        }
        _log.trace("wifiScan result=%d", result);
    }
    else
    if (op == "getCredentials") { // List current configurations
        static size_t MAX_AP = 10;

        WiFiAccessPoint *aps = new WiFiAccessPoint[MAX_AP];
        if (aps) {
            VariantArray array;

            int count = WiFi.getCredentials(aps, MAX_AP);
            if (count > 0) {
                for(int ii = 0; ii < count; ii++) {
                    array.append(variantFromWiFiAccessPoint(aps[ii]));
                }
            }
            queueToPublish("getCredentials", array);
            result = SYSTEM_ERROR_NONE; // 0

            delete[] aps;
        }
        else {
            result = SYSTEM_ERROR_NO_MEMORY;
        }
        _log.trace("getCredentials result=%d", result);
    }
    else
    if (op == "setCredentials") { // Add a network configuration
        const char *jsonKey = "credentials";
        
        if (reqObj.has(jsonKey)) {
            WiFiCredentials credStruct;
            Variant credVariant = reqObj.get(jsonKey);
            String ssid = credVariant.get("ssid").toString();
            _log.info("setCredentials ssid=%s", ssid.c_str());

            wiFiCredentialsFromVariant(credStruct, credVariant);
            bool bResult = WiFi.setCredentials(ssid, credStruct);
            if (bResult) {
                result = SYSTEM_ERROR_NONE; // 0

                networkOpQueue.append(networkOpWait2s);
                networkOpQueue.append(networkOpWiFiDisconnect);
                networkOpQueue.append(networkOpWiFiConnect);
            }
            else {
                result = SYSTEM_ERROR_UNKNOWN;
            }
        }
        else {
            result = SYSTEM_ERROR_INVALID_ARGUMENT;
        }
        _log.trace("setCredentials result=%d", result);
    }
    else
    if (op == "clearCredentials") { // Clear all network configurations
        result = WiFi.clearCredentials();
        _log.trace("clearCredentials result=%d", result);

        if (WiFi.ready()) {
            // Disconnect and reset ACM
            networkOpQueue.append(networkOpCloudDisconnect);
            networkOpQueue.append(networkOpWiFiDisconnect);
            networkOpQueue.append(networkOpCloudConnect);
        }

    }
    else
    if (op == "end") { // Stop publishing events (also happens automatically after time)
        result = SYSTEM_ERROR_NONE; // 0
        _log.trace("end result=%d", result);
    }
    else
    if (op == "wifiStatus") { // Publish current Wi-Fi status
        publishWiFiStatus();

        result = SYSTEM_ERROR_NONE; // 0
        _log.trace("wifiStatus result=%d", result);
    }
    else {
        _log.trace("unknown op=%s", op.c_str());            
    }


    return result;
}
