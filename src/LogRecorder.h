#pragma once

#include "Particle.h"

class LogRecorder : public Print {
public:
    static LogRecorder &instance();

    LogRecorder &withBufSize(size_t bufSize) { this->bufSize = bufSize; return *this; };

    LogRecorder &withLogLevel(LogLevel level) { this->level = level; return *this; };

    LogRecorder &withLogCategoryFilters(LogCategoryFilters filters) { this->filters = filters; return *this; };

    /**
     * @brief Must be called at setup() to initialize the log
     */
    void setup();

    virtual size_t write(uint8_t c);

    /**
     * @brief Remove saved log entries
     */
    void clear();

    LogRecorder &setEnabled(bool enabled) { this->enabled = enabled; return *this; };

    /**
     * @brief 
     * 
     * @param dst 
     * @param maxSize 
     * @return true 
     * @return false 
     */
    bool readLogData(Variant &dst, size_t maxSize);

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

protected:
    /**
     * @brief The constructor is protected because the class is a singleton
     * 
     * Use LogRecorder::instance() to instantiate the singleton.
     */
    LogRecorder();

    /**
     * @brief The destructor is protected because the class is a singleton and cannot be deleted
     */
    virtual ~LogRecorder();
    
    /**
     * This class is a singleton and cannot be copied
     */
    LogRecorder(const LogRecorder&) = delete;

    /**
     * This class is a singleton and cannot be copied
     */
    LogRecorder& operator=(const LogRecorder&) = delete;
    
    char *buffer = nullptr;
    size_t bufSize = 8192;
    size_t bufWriteOffset = 0;
    unsigned long bufStartMs = 0;
    unsigned long maxLogAgeToBufferMs = 2000;
    bool enabled = false;

    LogLevel level = LOG_LEVEL_TRACE;
    LogCategoryFilters filters = {};
    StreamLogHandler *logHandler;

    /**
     * @brief Mutex to protect shared resources
     * 
     * This is initialized in setup() so make sure you call the setup() method from the global application setup.
     */
    mutable os_mutex_t mutex = 0;

    static LogRecorder *_instance;
};


