/**
 * @file sm_logging.hpp
 *
 * @brief
 *
 * @date 12/15/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#ifndef ARES_SM_LOGGING_HPP
#define ARES_SM_LOGGING_HPP

#include <functional>
#include <string>

/**
 * Register logging redirects.
 *
 * @param[in] dbg Debug message callback.
 * @param[in] info Info message callback.
 * @param[in] warn Warning message callback.
 * @param[in] error Error message callback.
 * @param[in] crit Critical message callback.
 * @param[in] get_level Get level callback.
 * @param[in] set_level Set level callback.
 */
void register_logger_callbacks(
    const std::function<void(const std::string &)> &dbg,
    const std::function<void(const std::string &)> &info,
    const std::function<void(const std::string &)> &warn,
    const std::function<void(const std::string &)> &error,
    const std::function<void(const std::string &)> &crit,
    const std::function<long()> &get_level,
    const std::function<void(long)> &set_level);

/**
 * Set the logger level.
 * @param level New log level.
 */
void set_logging_level(long level);

/**
 * Retrieve the current logger level.
 * @return The current log level.
 */
long get_log_level();

#endif // ARES_SM_LOGGING_HPP
