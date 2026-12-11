/**
 * @file sm_exceptions.cpp
 *
 * @brief
 *
 * @date 12/11/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#include <ares-iq/signal-hound/sm_exceptions.hpp>

SmException::SmException(SmExceptionType type) : _type(type) {
    switch (type) {
    case NOT_OPEN: {
        _msg = "Not open";
        break;
    }
    case NOT_IDLE: {
        _msg = "Device must be idle to perform operation";
        break;
    }
    case NO_GPS_LOCK: {
        _msg = "Unable to acquire GPS lock within the timeout";
        break;
    }
    default: {
        _msg = "Unknown";
        break;
    }
    }
}

SmException::SmException(const char *msg) : _type(UNKNOWN), _msg(msg) {}

const char *SmException::what() const noexcept { return _msg.c_str(); }

const char *TimeoutError::what() const noexcept { return _msg.c_str(); }
