/**
 * @file sm_exceptions.hpp
 *
 * @brief
 *
 * @date 12/11/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#ifndef ARES_SM_EXCEPTIONS_HPP
#define ARES_SM_EXCEPTIONS_HPP

#include <exception>
#include <string>

/**
 * @class SmException
 * Exception class for SM errors.
 */
class SmException : std::exception {
  public:
    enum SmExceptionType {
        /**
         * Device not open.
         */
        NOT_OPEN,

        /**
         * Device not idle.
         */
        NOT_IDLE,

        /**
         * No GPS lock.
         */
        NO_GPS_LOCK,

        /**
         * Unknown error/error thrown by the SM API.
         */
        UNKNOWN,
    };

    /**
     * Build an SmException from a standard exception.
     * @param type The standard exception type.
     */
    explicit SmException(SmExceptionType type);

    /**
     * Build an unknown SM exception with the given error message.
     * @param msg The error message.
     */
    explicit SmException(const char *msg);

    /**
     * What caused the exception.
     * @return The error message.
     */
    const char *what() const noexcept override;

  private:
    SmExceptionType _type;
    std::string _msg;
};

/**
 * @class TimeoutError
 * Timeout error.
 */
class TimeoutError : std::exception {
  public:
    /**
     * Constructor.
     * @param msg The timeout error message.
     */
    explicit TimeoutError(const char *msg) : _msg(msg) {}

    /**
     * What caused the timeout exception.
     * @return The error message.
     */
    const char *what() const noexcept override;

  private:
    std::string _msg;
};

#endif // ARES_SM_EXCEPTIONS_HPP
