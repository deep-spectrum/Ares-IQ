/**
 * @file core.cpp
 *
 * @brief Core utilities of the ares-iq extension package.
 *
 * @date 9/29/25
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#include <ares-iq/common.hpp>
#include <ares/pyutil.hpp>
#include <ares/util.h>
#include <pybind11/chrono.h>
#include <pybind11/functional.h>
#include <pybind11/pybind11.h>

namespace py = pybind11;

/**
 * Add a time delta to a source time.
 * @param src_sec Source seconds.
 * @param src_usec Source microseconds.
 * @param add_sec The amount of seconds to add.
 * @param add_usec The amount of microseconds to add.
 * @return resulting seconds, microseconds representation.
 */
static std::tuple<int64_t, int64_t> add_time(int64_t src_sec, int64_t src_usec,
                                             int64_t add_sec, int64_t add_usec) {
    std::chrono::time_point<std::chrono::system_clock,
                            std::chrono::milliseconds>
        src = timeval_to_timepoint(src_sec, src_usec);
    std::chrono::time_point<std::chrono::system_clock,
                            std::chrono::milliseconds>
        result = src + timeval_to_chrono_ms(add_sec, add_usec);
    return chrono_to_timeval(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            result.time_since_epoch()));
}

/**
 * Spin until a specified time, releasing the GIL without any way to break the
 * loop.
 * @param tv_sec The seconds to spin until.
 * @param tv_usec The microsecond to spin until.
 */
static void spin_until(int64_t tv_sec, int64_t tv_usec) {
    py::gil_scoped_release release;
    spin_until_released(tv_sec, tv_usec, nullptr);
}

PYBIND11_MODULE(_core, m, py::mod_gil_not_used()) {
#if defined(VERSION_INFO)
    m.attr("__version__") = MACRO_STRINGIFY(VERSION_INFO);
#else
    m.attr("__version__") = "dev";
#endif // defined(VERSION_INFO)

    m.def("time_now", &time_now);
    m.def("add_time", &add_time, py::arg("src_sec"), py::arg("src_usec"),
          py::arg("add_sec"), py::arg("add_usec"));
    m.def("spin_until", &spin_until, py::arg("sec"), py::arg("usec"));
    m.def("datetime_from_timeval", &timeval_to_timepoint, py::arg("sec"),
          py::arg("usec"));
}
