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

    Particle.function(functionName, &CloudWiFiSetupRK::functionHandler, this);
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
void CloudWiFiSetupRK::WiFiCredentialsFromVariant(WiFiCredentials &dst, const Variant &json) {
    if (json.has("security")) {
        dst.setSecurity(securityTypeFromString(json.get("security").toString()));
    }
    if (json.has("ssid")) {
        dst.setSsid(json.get("ssid").toString());
    }
    if (json.has("cipher")) {
        dst.setCipher(securityCipherFromString(json.get("cipher").toString()));
    }
    if (json.has("password")) {
        dst.setSsid(json.get("password").toString());
    }
    if (json.has("channel")) {
        dst.setChannel(json.get("password").toInt());
    }
    if (json.has("hidden")) {
        dst.setHidden(json.get("hidden").toBool());
    }
    if (json.has("validate")) {
        dst.setValidate(json.get("validate").toBool());
    }
    

    // There are a bunch of Enterprise Wi-Fi options that aren't included here since they're not supported on any current devices
    // but could be added in the future if desired.
}

// [static]
Variant CloudWiFiSetupRK::variantFromWiFiAccessPoint(const WiFiAccessPoint &src) {
    Variant result;

    result.set("ssid", src.ssid);
    
    char bssid[16];
    snprintf(bssid, sizeof(bssid) - 1, "%02x:%02x:%02x:%02x:%02x:%02x", src.bssid[0], src.bssid[1], src.bssid[2], src.bssid[3], src.bssid[4], src.bssid[5]);
    result.set("bssid", bssid);

    result.set("security", stringFromWLanSecurityType(src.security));

    result.set("cipher", stringFromSecurityCipher(src.cipher));

    result.set("channel", src.channel);

    result.set("rssi", src.rssi);

    if (src.maxDataRate != 0) {
        result.set("maxDataRate", src.maxDataRate);
    }

    return result;
}


os_thread_return_t CloudWiFiSetupRK::threadFunction(void) {
    while(true) {
        // Put your code to run in the worker thread here
        delay(1);
    }
}

int CloudWiFiSetupRK::functionHandler(String cmd) {
    Variant reqObj = Variant::fromJSON(cmd);

    String op = reqObj.get("op").toString();
    if (op == "scan") { // Scan for networks

    }
    else
    if (op == "list") { // List current configurations
    }
    else
    if (op == "add") { // Add a network configuration
    }
    else
    if (op == "remove") { // Remove a network configuration
    }
    else
    if (op == "clear") { // Clear all network configurations
    }


    return 0;
}
