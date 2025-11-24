#include "Particle.h"

#include "CloudWiFiSetupRK.h"

SerialLogHandler logHandler(LOG_LEVEL_TRACE);

SYSTEM_MODE(SEMI_AUTOMATIC);

#ifndef SYSTEM_VERSION_v620
SYSTEM_THREAD(ENABLED); // System thread defaults to on in 6.2.0 and later and this line is not required
#endif

void setup() {
    WiFi.on();
    
    CloudWiFiSetupRK::instance().setup();

    Particle.connect();
}

void loop() {
    
}
