#ifndef __CLOUDWIFISETUPRK_H
#define __CLOUDWIFISETUPRK_H

#include "Particle.h"

// Repository: https://github.com/rickkas7/CloudWiFiSetupRK
// License: MIT

/**
 * This class is a singleton; you do not create one as a global, on the stack, or with new.
 * 
 * From global application setup you must call:
 * CloudWiFiSetupRK::instance().setup();
 */
class CloudWiFiSetupRK {
public:
    /**
     * @brief Structure for storing event data to be sent later
     */
    struct EventSuffixAndData {
        String eventNameSuffix; //!< Added to end of eventPrefix to form event name
        Variant eventData; //!< Event data payload
    };

    /**
     * @brief Gets the singleton instance of this class, allocating it if necessary
     * 
     * Use CloudWiFiSetupRK::instance() to instantiate the singleton.
     */
    static CloudWiFiSetupRK &instance();

    /**
     * @brief Sets the name of the function used to control setup. Default: "WiFiSetup".
     * 
     * @param s String to use. Must be a valid function name (length and character set restrictions).
     * @return CloudWiFiSetupRK& 
     * 
     * Must call this before setup!
     */
    CloudWiFiSetupRK &withFunctionName(const char *s) { functionName = s; return *this; };

    /**
     * @brief Perform setup operations; call this from global application setup()
     * 
     * You typically use CloudWiFiSetupRK::instance().setup();
     */
    void setup();

    /**
     * @brief Enqueue amd event to be published from the worker thread
     * 
     * @param eventNameSuffix 
     * @param eventData 
     * 
     * The dequeueing code takes care of waiting to be cloud connected, rate limiting, etc.
     * so you can just call this and forget about it. The queue is cleared on reset; it is
     * not persistent.
     */
    void queueToPublish(const char *eventNameSuffix, const Variant &eventData);

    /**
     * @brief Locks the mutex that protects shared resources
     * 
     * This is compatible with `WITH_LOCK(*this)`.
     */
    void lock() { os_mutex_recursive_lock(mutex); };

    /**
     * @brief Attempts to lock the mutex that protects shared resources
     * 
     * @return true if the mutex was locked or false if it was busy already.
     */
    bool tryLock()  { return os_mutex_recursive_trylock(mutex); };

    /**
     * @brief Unlocks the mutex that protects shared resources
     */
    void unlock()  { os_mutex_recursive_unlock(mutex); };

    /**
     * @brief Locks the mutex that protects shared resources (const)
     * 
     * This is compatible with `WITH_LOCK(*this)`.
     */
    void lock() const{ os_mutex_recursive_lock(mutex); };

    /**
     * @brief Attempts to lock the mutex that protects shared resources (const)
     * 
     * @return true if the mutex was locked or false if it was busy already.
     */
    bool tryLock() const { return os_mutex_recursive_trylock(mutex); };

    /**
     * @brief Unlocks the mutex that protects shared resources (const)
     */
    void unlock() const { os_mutex_recursive_unlock(mutex); };

    // int WiFiCredentialsFromVariant()

    /**
     * @brief Convert a string representation of a security type to a SecurityType
     * 
     * @param str A string like WPA2, see below.
     * @return SecurityType 
     * 
     * Strings are: UNSEC, WEP, WPA, WPA2, WPA_ENTERPRISE, WPA2_ENTERPRISE, WPA3.
     * Not all security types are supported on all device platforms.
     */
    static SecurityType securityTypeFromString(const char *str);

    /**
     * @brief Convert a SecurityType to a string
     * 
     * @param securityType 
     * @return const char* A string like WPA2, see below.
     * 
     * Strings are: UNSEC, WEP, WPA, WPA2, WPA_ENTERPRISE, WPA2_ENTERPRISE, WPA3.
     * Not all security types are supported on all device platforms.
     */
    static const char *stringFromSecurityType(SecurityType securityType);

    /**
     * @brief Convert a WLanSecurityType to a string
     * 
     * @param securityType 
     * @return const char* 
     * 
     * Strings are: UNSEC, WEP, WPA, WPA2, WPA_ENTERPRISE, WPA2_ENTERPRISE, WPA3.
     * Not all security types are supported on all device platforms.
     */
    static const char *stringFromWLanSecurityType(WLanSecurityType securityType);

    /**
     * @brief Converts a string to a WLanSecurityCipher value.
     * 
     * @param str 
     * @return WLanSecurityCipher 
     * 
     * The string mapping is:
     * 
     * | Constant             | String     |
     * | :------------------- | :--------- |
     * | WLAN_CIPHER_NOT_SET  | "NOT_SET"  |
     * | WLAN_CIPHER_AES      | "AES"      |
     * | WLAN_CIPHER_TKIP     | "TKIP"     |     
     * | WLAN_CIPHER_AES_TKIP | "AES_TKIP" |
     */
    static WLanSecurityCipher securityCipherFromString(const char *str);


    /**
     * @brief Convert a WLanSecurityCipher to a string
     * 
     * @param cipher 
     * @return const char* 
     * 
     * The string mapping is:
     * 
     * | Constant             | String     |
     * | :------------------- | :--------- |
     * | WLAN_CIPHER_NOT_SET  | "NOT_SET"  |
     * | WLAN_CIPHER_AES      | "AES"      |
     * | WLAN_CIPHER_TKIP     | "TKIP"     |     
     * | WLAN_CIPHER_AES_TKIP | "AES_TKIP" |
     */
    static const char *stringFromSecurityCipher(WLanSecurityCipher cipher);

    /**
     * @brief Converts a BSSID (6 unsigned bytes) to a String in hexadecimal notation
     * 
     * @param bssid Pointer to 6 unsigned bytes (MAC address)
     * @return String 
     */
    static String stringFromBSSID(const uint8_t *bssid);

    /**
     * @brief Fills in a WiFiCredentials object from values in a JSON object
     * 
     * @param dst Filled in with values
     * @param src The source of the values
     * 
     * Supported keys: ssid, cipher, password, channel, hidden, validate
     */
    static void wiFiCredentialsFromVariant(WiFiCredentials &dst, const Variant &src);


    /**
     * @brief Convert a WiFiAccessPoint object to JSON
     * 
     * @param src 
     * @return Variant 
     * 
     * The following keys are included if set: ssid, bssid, security, cipher, channel, rssi, maxDataRate
     * 
     */
    static Variant variantFromWiFiAccessPoint(const WiFiAccessPoint &src);

    /**
     * @brief Not currently implemented
     * 
     * @param dst 
     * @param src 
     */
    static void networkInterfaceConfigFromVariant(NetworkInterfaceConfig &dst, const Variant &src);

    /**
     * @brief Publish Wi-Fi status from the worker thread
     */
    void publishWiFiStatus();

    static const int networkOpWiFiDisconnect = 1; //!< Do WiFi.disconnect() and wait for completion
    static const int networkOpWiFiConnect = 2; //!< Do WiFi.connect()
    static const int networkOpCloudDisconnect = 3; //!< Do Particle.disconnect() and wait for completion
    static const int networkOpCloudConnect = 4; //!< Do Particle.connect()
    static const int networkOpWait2s = 5; //!< Wait 2 seconds before doing next operation


protected:
    /**
     * @brief The constructor is protected because the class is a singleton
     * 
     * Use CloudWiFiSetupRK::instance() to instantiate the singleton.
     */
    CloudWiFiSetupRK();

    /**
     * @brief The destructor is protected because the class is a singleton and cannot be deleted
     */
    virtual ~CloudWiFiSetupRK();

    /**
     * This class is a singleton and cannot be copied
     */
    CloudWiFiSetupRK(const CloudWiFiSetupRK&) = delete;

    /**
     * This class is a singleton and cannot be copied
     */
    CloudWiFiSetupRK& operator=(const CloudWiFiSetupRK&) = delete;


    /**
     * @brief State machine handler when idle
     */
    void statePublishIdle();

    /**
     * @brief Waits for rate limiting if necessary
     */
    void statePublishWaitReady();

    /**
     * @brief Wait until publish completes
     */
    void statePublishWaitPublished();

    /**
     * @brief Wait to retry a failed operation
     */
    void statePublishWaitRetry();


    /**
     * @brief Function call handler. Registered during setup() with name in functionName.
     * 
     * @param cmd 
     * @return int 
     */
    int functionHandler(String cmd);

    /**
     * @brief Worker thread function
     * 
     * This method is called to perform operations in the worker thread.
     * 
     * You generally will not return from this method.
     */
    os_thread_return_t threadFunction(void);

    /**
     * @brief Mutex to protect shared resources
     * 
     * This is initialized in setup() so make sure you call the setup() method from the global application setup.
     */
    mutable os_mutex_t mutex = 0;

    /**
     * @brief Queue of data to publish
     */
    Vector<EventSuffixAndData> toPublish;

    /**
     * @brief Queue of network operations like networkOpWiFiDisconnect to execute asynchronously
     */
    Vector<int> networkOpQueue;

    /**
     * @brief Worker thread instance class
     * 
     * This is initialized in setup() so make sure you call the setup() method from the global application setup.
     */
    Thread *thread = 0;

    /**
     * @brief This string is inserted at the beginning of the event name
     * 
     * It is initialized in setup to be if it is an empty string. You can override it by setting it prior to setup.
     * :DEVICE_ID/wifiSetup/
     */
    String eventPrefix;

    /**
     * @brief Event to publish
     * 
     */
    CloudEvent event;

    /**
     * @brief Last state of WiFi.ready(), used to detect transitions
     */
    bool lastWiFiReady = false;

    /**
     * @brief State handler function for publishing data, serviced from worker thread
     */
    std::function<void(CloudWiFiSetupRK&)> publishStateHandler = &CloudWiFiSetupRK::statePublishIdle;

    /**
     * @brief Used to time publishing functions, millis() value
     */
    unsigned long publishStateTime = 0;

    /**
     * @brief Wait until there's an operation in the network operations queue
     */
    void stateNetworkOpIdle();

    /**
     * @brief Wait 2 seconds before handling next network operations
     * 
     * This is used to allow the current status to be published before bringing down the network. It
     * prevents the function call result from being lost.
     */
    void stateNetworkOpWait2s();

    /**
     * @brief Wait until WiFi.ready() is false
     */
    void stateNetworkOpWaitWiFiDisconnected();

    /**
     * @brief Wait until Particle.disconnected() is true
     */
    void stateNetworkOpWaitCloudDisconnected();

    /**
     * @brief State handler for network operations
     */
    std::function<void(CloudWiFiSetupRK&)> networkOpStateHandler = &CloudWiFiSetupRK::stateNetworkOpIdle;

    /**
     * @brief Used to time network operations functions, millis() value
     */
    unsigned long networkOpStateTime = 0;

    /**
     * @brief Name of the function to use for control. Set using withFunctionName().
     */
    String functionName = "WiFiSetup";

    /**
     * @brief Singleton instance of this class
     * 
     * The object pointer to this class is stored here. It's NULL at system boot.
     */
    static CloudWiFiSetupRK *_instance;

};
#endif  /* __CLOUDWIFISETUPRK_H */
