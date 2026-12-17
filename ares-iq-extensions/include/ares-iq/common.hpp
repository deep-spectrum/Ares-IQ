/**
 * @file common.hpp
 *
 * @brief
 *
 * @date 2/27/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#ifndef ARES_COMMON_HPP
#define ARES_COMMON_HPP

#include <chrono>
#include <cstdint>
#include <functional>
#include <pybind11/pybind11.h>
#include <string>
#include <tuple>

using namespace std::chrono_literals;
namespace py = pybind11;

/**
 * Milliseconds per second.
 */
constexpr int64_t ms_per_sec = 1000;

/**
 * Microseconds per second.
 */
constexpr int64_t us_per_ms = 1000;

/**
 * Convert a chrono milliseconds object to C-like timeval.
 * @param[in] ms Chrono milliseconds.
 * @return seconds, microseconds.
 */
inline std::tuple<int64_t, int64_t>
chrono_to_timeval(const std::chrono::milliseconds &ms) {
    return std::make_tuple(ms.count() / ms_per_sec,
                           (ms.count() % ms_per_sec) * us_per_ms);
}

/**
 * Convert C-like timeval to chrono milliseconds.
 * @param sec Seconds.
 * @param usec Microseconds.
 * @return chrono milliseconds.
 */
inline std::chrono::milliseconds timeval_to_chrono_ms(int64_t sec,
                                                      int64_t usec) {
    return std::chrono::milliseconds{(sec * ms_per_sec) + (usec / us_per_ms)};
}

/**
 * Convert C-like timeval to chrono timepoint.
 * @param sec Seconds.
 * @param usec Microseconds.
 * @return System time point.
 */
inline std::chrono::time_point<std::chrono::system_clock,
                               std::chrono::milliseconds>
timeval_to_timepoint(int64_t sec, int64_t usec) {
    using dest_timepoint_type =
        std::chrono::time_point<std::chrono::system_clock,
                                std::chrono::milliseconds>;
    return dest_timepoint_type{timeval_to_chrono_ms(sec, usec)};
}

/**
 * Get the current system time as a C-like timeval.
 * @return seconds, microseconds.
 */
inline std::tuple<int64_t, int64_t> time_now() {
    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch());
    return chrono_to_timeval(ms);
}

/**
 * Spin until a certain system time.
 * @param tv_sec Time value second.
 * @param tv_usec Time value microsecond.
 * @param operation An operation to perform while in the spin loop.
 */
inline void spin_until_released(int64_t tv_sec, int64_t tv_usec,
                                const std::function<void()> &operation) {
    std::function operation_ = [] { std::this_thread::sleep_for(1us); };
    auto now = std::chrono::system_clock::now;
    std::chrono::time_point<std::chrono::system_clock,
                            std::chrono::milliseconds>
        target = timeval_to_timepoint(tv_sec, tv_usec);

    if (operation != nullptr) {
        operation_ = operation;
    }

    while (now() < target) {
        operation_();
    }
}

#endif // ARES_COMMON_HPP
