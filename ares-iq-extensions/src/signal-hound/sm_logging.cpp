/**
 * @file sm_logging.cpp
 *
 * @brief
 *
 * @date 12/15/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#include <ares-iq/signal-hound/sm_logging.hpp>
#include <ares/logging/log.hpp>
#include <stdexcept>

LOG_MODULE_REGISTER(sm_logger);

void register_logger_callbacks(
    const std::function<void(const std::string &)> &dbg,
    const std::function<void(const std::string &)> &info,
    const std::function<void(const std::string &)> &warn,
    const std::function<void(const std::string &)> &error,
    const std::function<void(const std::string &)> &crit,
    const std::function<long()> &get_level,
    const std::function<void(long)> &set_level) {
    LOG_MODULE_REGISTER_CALLBACKS(dbg, info, warn, error, crit, set_level,
                                  get_level);
}

void set_logging_level(long level) {
    switch (level) {
    case 10: {
        SET_LOG_LEVEL(LOG_LEVEL_DBG);
        break;
    }
    case 20: {
        SET_LOG_LEVEL(LOG_LEVEL_INFO);
        break;
    }
    case 30: {
        SET_LOG_LEVEL(LOG_LEVEL_WARN);
        break;
    }
    case 40: {
        SET_LOG_LEVEL(LOG_LEVEL_ERROR);
        break;
    }
    case 50: {
        SET_LOG_LEVEL(LOG_LEVEL_CRITICAL);
        break;
    }
    case 60: {
        SET_LOG_LEVEL(LOG_LEVEL_OFF);
        break;
    }
    default: {
        throw std::invalid_argument("Invalid logging level");
    }
    }
}

long get_log_level() { return LOG_MODULE_CURRENT_LEVEL; }
