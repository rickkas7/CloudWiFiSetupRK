#include "LogRecorder.h"

LogRecorder *LogRecorder::_instance = 0;

LogRecorder &LogRecorder::instance() {
    if (!_instance) {
        _instance = new LogRecorder();
    }
    return *_instance;
}

LogRecorder::LogRecorder() {

}

LogRecorder::~LogRecorder() {
    // This class is a singleton so it will never be deleted
}

void LogRecorder::setup() {
    os_mutex_recursive_create(&mutex);

    buffer = new char[bufSize];

    logHandler = new StreamLogHandler(*this, level, filters);

    LogManager::instance()->addHandler(logHandler);
}

void LogRecorder::clear() {
    WITH_LOCK(*this) {
        bufWriteOffset = 0;
    }
}

size_t LogRecorder::write(uint8_t c) {
    if (!enabled || !buffer) {
        return 1;
    }

    if (c == '\r') {
        // Skip CRs so lines are only LF terminated
        return 1;
    }

    WITH_LOCK(*this) {
        if (bufWriteOffset < bufSize) {
            buffer[bufWriteOffset++] = (char)c;
        }
        if (bufStartMs == 0) {
            bufStartMs = millis();
        }
    }
    return 1;
}

bool LogRecorder::readLogData(Variant &dst, size_t maxSize) {
    bool bResult = false;

    WITH_LOCK(*this) {
        if (bufWriteOffset > 0) {
            // There is data in the buffer

            int lastEolOffset = -1;
            for(int ii = (int)bufWriteOffset - 1; ii >= 0; ii--) {
                if (buffer[ii] == '\n') {
                    lastEolOffset = ii;
                }
            }
            if (bufWriteOffset >= bufSize) {
                // Special case of buffer full without EOL
                lastEolOffset = (int)bufWriteOffset;
            }

            if (lastEolOffset > 0) {

                if ((bufWriteOffset >= maxSize) || ((millis() - bufStartMs) >= maxLogAgeToBufferMs)) {
                    // There is enough to fill the Variant, or the data is old enough to send
                    int lineStart = 0;

                    while(lineStart < lastEolOffset) {
                        
                        bool hasLine = false;
                        int lineEnd;
                        for(lineEnd = lineStart; lineEnd < lastEolOffset && lineEnd < maxSize; lineEnd++) {
                            if (buffer[lineEnd] == '\n') {
                                hasLine = true;
                                break;
                            }
                        }

                        if (!hasLine) {
                            break;
                        }
                        // Remove the LF, replace with null terminator
                        buffer[lineEnd] = 0;
                        dst.append(Variant(&buffer[lineStart]));

                        lineStart = lineEnd + 1;
                    }

                    // Remove consumed data
                    int dataLeft = (int)bufWriteOffset - lineStart;
                    if (dataLeft > 0) {
                        memmove(buffer, &buffer[lineStart], dataLeft);
                    }
                    bufWriteOffset = (size_t)dataLeft;

                    bResult = true;
                }
            }
        }
    }

    return bResult;
}

