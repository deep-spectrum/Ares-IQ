/**
 * @file sm_refactor.cpp
 *
 * @brief
 *
 * @date 12/15/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#include <ares-iq/signal-hound/sm/sm_api.hpp>
#include <ares-iq/signal-hound/sm_exceptions.hpp>
#include <ares-iq/signal-hound/sm_refactor.hpp>
#include <ares/allocators/page_allocator.hpp>
#include <ares/logging/log.hpp>
#include <ares/mntpoint/mntpoint.hpp>
#include <capture-progress/monitor.hpp>
#include <capture-progress/progress.hpp>
#include <cassert>
#include <cmath>
#include <complex>
#include <fcntl.h>
#include <pybind11/chrono.h>
#include <pybind11/numpy.h>
#include <pybind11/pybind11.h>
#include <pybind11/warnings.h>
#include <source_location>
#include <stdexcept>
#include <thread>
#include <vector>

namespace py = pybind11;
using namespace std::chrono_literals;

#define SM_API_CALL(api_call, ...)                                             \
    _check_sm_result(api_call(__VA_ARGS__), STRINGIFY(api_call), __VA_ARGS__)

LOG_MODULE_REGISTER(sm_logger);

constexpr double ns_per_sec = 1e9;

SM::~SM() { _close_released(); }

void SM::set_center_frequency(double cf) const {
    py::gil_scoped_release release;
    _set_center_frequency_released(cf);
}

double SM::get_center_frequency() const {
    py::gil_scoped_release release;
    return _get_center_frequency_released();
}

void SM::set_bandwidth(double bw, bool sw_filter) const {
    py::gil_scoped_release release;
    _set_bandwidth_released(bw, sw_filter);
}

std::tuple<double, double> SM::get_bandwidth() const {
    py::gil_scoped_release release;
    return _get_bandwidth_released();
}

void SM::set_reference_level(double ref_lvl) const {
    py::gil_scoped_release release;
    _set_reference_level_released(ref_lvl);
}

double SM::get_reference_level() const {
    py::gil_scoped_release release;
    return _get_reference_released();
}

SMConfigs SM::get_configs() const { return _configs; }

SmGpsInfo SM::get_gps_info(bool refresh) const {
    py::gil_scoped_release release;
    return _get_gps_info_released(refresh);
}

std::tuple<int, int, int> SM::firmware_version() const {
    py::gil_scoped_release release;
    return _firmware_version_released();
}

SmDiagnostics SM::diagnostic_info() const {
    py::gil_scoped_release release;
    return _diagnostic_info_released();
}

double SM::network_speed_test(double duration) const {
    py::gil_scoped_release release;
    return _network_speed_test_released(duration);
}

SmSFPDiagnostics SM::network_diagnostic_info() const {
    py::gil_scoped_release release;
    return _network_diagnostics_released();
}

void SM::open() {
    py::gil_scoped_release release;
    _open_released();
}

void SM::close() {
    py::gil_scoped_release release;
    _close_released();
}

bool SM::gps_sync(const SmGPSState &target_state, int64_t timeout_s) {
    py::gil_scoped_release release;
    return _gps_sync_released(target_state, timeout_s);
}

// End of public API

void SM::_set_center_frequency_released(double cf) const {
    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    if (std::isnan(cf)) {
        throw std::invalid_argument("Center frequency is NaN");
    }

    SM_API_CALL(smSetIQCenterFreq, _fd, cf);
}

void SM::_set_bandwidth_released(double bw, bool sw_filter) const {
    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    if (std::isnan(bw)) {
        throw std::invalid_argument("Bandwidth is NaN");
    }

    SmBool filter = sw_filter ? smTrue : smFalse;

    SM_API_CALL(smSetIQBandwidth, _fd, filter, bw);
}

void SM::_set_reference_level_released(double ref) const {
    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    if (std::isnan(ref)) {
        throw std::invalid_argument("Reference level is NaN");
    }

    SM_API_CALL(smSetRefLevel, _fd, ref);
}

double SM::_get_center_frequency_released() const {
    double ret;

    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    SM_API_CALL(smGetIQCenterFreq, _fd, &ret);

    return ret;
}

std::tuple<double, double> SM::_get_bandwidth_released() const {
    double sample_rate, bw;

    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    SM_API_CALL(smGetIQParameters, _fd, &sample_rate, &bw);

    return std::make_tuple(bw, sample_rate);
}

double SM::_get_reference_released() const {
    double ret;

    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    SM_API_CALL(smGetRefLevel, _fd, &ret);

    return ret;
}

SmGpsInfo SM::_get_gps_info_released(bool refresh) const {
    // TODO: Update API so return structs are passed in as a parameter (less
    // invocations of the copy constructor)
    SmGpsInfo ret;
    SmBool updated, refresh_ = refresh ? smTrue : smFalse;

    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    SM_API_CALL(smGetGPSInfo, _fd, refresh_, &updated, &ret.sec_since_epoch,
                &ret.latitude, &ret.longitude, &ret.altitude, nullptr, nullptr);
    ret.updated = updated == smTrue;

    return ret;
}

std::tuple<int, int, int> SM::_firmware_version_released() const {
    int major, minor, patch;

    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    SM_API_CALL(smGetFirmwareVersion, _fd, &major, &minor, &patch);

    return std::make_tuple(major, minor, patch);
}

SmDiagnostics SM::_diagnostic_info_released() const {
    // TODO: Update API so return structs are passed in as a parameter (less
    // invocations of the copy constructor)
    SmDiagnostics diagnostics;

    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    SM_API_CALL(smGetFullDeviceDiagnostics, _fd, &diagnostics.diagnostics);

    return diagnostics;
}

double SM::_network_speed_test_released(double duration) const {
    double bytes_per_sec;

    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    if (!_is_networked()) {
        throw std::runtime_error("Device must be a networked device");
    }

    SM_API_CALL(smNetworkedSpeedTest, _fd, duration, &bytes_per_sec);

    return bytes_per_sec;
}

SmSFPDiagnostics SM::_network_diagnostics_released() const {
    // TODO: Update API so return structs are passed in as a parameter (less
    // invocations of the copy constructor)
    SmSFPDiagnostics info{};

    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    if (!_is_networked()) {
        throw std::runtime_error("Device must be a networked device");
    }

    SM_API_CALL(smGetSFPDiagnostics, _fd, &info.temp, &info.voltage,
                &info.txPower, &info.rxPower);

    return info;
}

void SM::_open_networked_device_released() {
    LOG_INF("Attempting to open networked device");
    SM_API_CALL(smOpenNetworkedDevice, &_fd, _configs.host.c_str(),
                _configs.device_addr.c_str(), _configs.port);
}

void SM::_open_serial_device_released() {
    if (_configs.serial >= 0) {
        LOG_INF("Attempting to open serial device with the given serial "
                "number: 0x%X",
                _configs.serial);
        SM_API_CALL(smOpenDeviceBySerial, &_fd, _configs.serial);
    } else {
        LOG_INF("Attempting to open serial device");
        SM_API_CALL(smOpenDevice, &_fd);
    }
}

void SM::_open_released() {
    if (_open) {
        LOG_DBG("Device was open. Closing current connection.");
        _close_released();
    }

    LOG_DBG("Attempting to open device");

    switch (_configs.device) {
    case smDeviceTypeSM200A:
    case smDeviceTypeSM200B:
    case smDeviceTypeSM435B: {
        _open_serial_device_released();
        break;
    }
    case smDeviceTypeSM200C:
    case smDeviceTypeSM435C: {
        _open_networked_device_released();
        break;
    }
    default: {
        LOG_ERR("Invalid SM device type");
        throw std::invalid_argument("Invalid SM device");
    }
    }

    _open = true;

    _log_mode();
}

void SM::_close_released() {
    if (_open) {
        SM_API_CALL(smCloseDevice, _fd);
        _open = false;
        _fd = -1;
    }
}

bool SM::_gps_sync_released(const SmGPSState &target_state, int64_t timeout_s) {
    bool locked, timeout = timeout_s < INT64_C(0);
    int64_t time_elapsed;

    if (target_state == smGPSStateNotPresent) {
        throw std::invalid_argument(
            "NOT_PRESENT is an invalid state to sync to.");
    }

    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    auto now = std::chrono::steady_clock::now;
    auto start_time = now();
    do {
        locked = _acquire_gps_lock_target_state_released(target_state);
        if (!locked) {
            std::this_thread::sleep_for(1s);
        }
        time_elapsed =
            std::chrono::duration_cast<std::chrono::seconds>(now() - start_time)
                .count();
    } while (!locked && (!timeout || time_elapsed < timeout_s));

    return locked;
}

bool SM::_acquire_gps_lock_target_state_released(
    const SmGPSState &target_state) {
    SmGPSState state;

    SM_API_CALL(smGetGPSState, _fd, &state);

    if (_check_python_signals()) {
        LOG_INF("Python exception raised");
        std::rethrow_exception(_py_exception);
    }

    return state >= target_state;
}

void SM::_abort_measurements_released() const {
    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    LOG_DBG("Aborting measurements");
    _log_mode();

    SM_API_CALL(smAbort, _fd);
}

bool SM::_is_networked() const {
    bool ret;

    // Switch statement is easier to maintain for new devices...
    switch (_configs.device) {
    case smDeviceTypeSM200A:
    case smDeviceTypeSM200B:
    case smDeviceTypeSM435B:
        ret = false;
        break;
    case smDeviceTypeSM200C:
    case smDeviceTypeSM435C:
        ret = true;
        break;
    default:
        throw py::value_error("Invalid device type");
    }

    return ret;
}

void SM::_log_mode() const {
    SmMode mode;
    SM_API_CALL(smGetCurrentMode, _fd, &mode);

    switch (mode) {
    case smModeIdle: {
        LOG_INF("Current Mode: Idle");
        break;
    }
    case smModeSweeping: {
        LOG_INF("Current Mode: Sweeping");
        break;
    }
    case smModeRealTime: {
        LOG_INF("Current Mode: Realtime");
        break;
    }
    case smModeIQStreaming: {
        LOG_INF("Current Mode: IQ Streaming");
        break;
    }
    case smModeIQSegmentedCapture: {
        LOG_INF("Current Mode: IQ Segment Capture");
        break;
    }
    case smModeIQSweepList: {
        LOG_INF("Current Mode: IQ sweep list");
        break;
    }
    case smModeAudio: {
        LOG_INF("Current Mode: Audio");
        break;
    }
    default: {
        LOG_ERR("Unknown mode");
        break;
    }
    }
}

bool SM::_check_python_signals() {
    py::gil_scoped_acquire acquire;
    bool ret = false;

    if (PyErr_CheckSignals() != 0) {
        _py_exception = std::make_exception_ptr(py::error_already_set());
        ret = true;
    }

    return ret;
}

void SM::_throw_api_exception(const std::stringstream &ss) {
    LOG_ERR(ss.str().c_str());
    throw SmException(ss.str().c_str());
}

void SM::_warn_api_usage(const std::stringstream &ss) {
    py::gil_scoped_acquire acquire;
    LOG_WRN(ss.str().c_str());
    py::warnings::warn(ss.str().c_str(), PyExc_Warning);
}
