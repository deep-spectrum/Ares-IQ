/**
 * @file sm_series.cpp
 *
 * @brief Implementation of the SM class, SMConfigs struct, and SMDevice struct
 * and their Python bindings.
 *
 * @date 11/5/2025
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#include <ares-iq/common.hpp>
#include <ares-iq/signal-hound/posix_utils.h>
#include <ares-iq/signal-hound/sm.hpp>
#include <ares-iq/signal-hound/sm/sm_api.hpp>
#include <ares-iq/signal-hound/sm_exceptions.hpp>
#include <ares/allocators/page_allocator.hpp>
#include <ares/assert.h>
#include <ares/logging/log.hpp>
#include <ares/mntpoint/mntpoint.hpp>
#include <ares/pyutil.hpp>
#include <ares/work-q/task.hpp>
#include <capture-progress/monitor.hpp>
#include <capture-progress/progress.hpp>
#include <cassert>
#include <cmath>
#include <complex>
#include <fcntl.h>
#include <iomanip>
#include <pybind11/chrono.h>
#include <pybind11/numpy.h>
#include <pybind11/pybind11.h>
#include <pybind11/warnings.h>
#include <source_location>
#include <stdexcept>
#include <thread>
#include <vector>
#include <bitset>

namespace py = pybind11;
using namespace std::chrono_literals;

#define SM_API_CALL(api_call, ...)                                             \
    _check_sm_result(api_call(__VA_ARGS__), STRINGIFY(api_call), __VA_ARGS__)

LOG_MODULE_REGISTER(sm_logger);

constexpr double ns_per_sec = 1e9;
constexpr const char *kw_cf = "center_frequency";
constexpr const char *kw_bw = "bandwidth";
constexpr const char *kw_chunk_sz = "chunk_size";
constexpr const char *kw_duration = "duration";
constexpr const char *kw_directory = "save_directory";
constexpr const char *kw_silent = "silent";
constexpr const char *kw_verbose = "verbose";
constexpr const char *kw_stop_sample_loss = "stop_on_sample_loss";
constexpr const char *kw_done_cb = "on_done";
constexpr const char *kw_q_size = "queue_size";
constexpr const char *kw_stream_cb = "on_stream_capture";
constexpr const char *kw_start_s = "start_time_sec";
constexpr const char *kw_start_us = "start_time_usec";
constexpr const char *kw_ref_lvl = "reference_level";
constexpr const char *kw_sw_filter = "software_filter";
constexpr const char *kw_decimation = "decimation";

namespace {
class VerboseOperation {
    // TODO: Refactor logging so this functionality is supported?
    bool _verbose = false;

  public:
    VerboseOperation() = delete;
    VerboseOperation(const VerboseOperation &) = delete;

    explicit VerboseOperation(const py::kwargs &kwargs) {
        if (kwargs.contains(kw_verbose) && kwargs[kw_verbose].cast<bool>()) {
            _verbose = true;
            SAVE_LOG_LEVEL_AND_OVERRIDE(LOG_LEVEL_INFO);
        }
    }

    explicit VerboseOperation(bool verbose) {
        if (verbose) {
            _verbose = true;
            SAVE_LOG_LEVEL_AND_OVERRIDE(LOG_LEVEL_INFO);
        }
    }

    ~VerboseOperation() {
        if (_verbose) {
            RESTORE_LOG_LEVEL();
        }
    }
};
} // namespace

SM::StreamParameters::StreamParameters(const py::kwargs &kwargs) {
    ares::from_kwargs(kwargs, SP(file_chunk_size), SP(duration),
                      SP(save_directory), SP(silent), SP(verbose),
                      SP(stop_on_sample_loss), SP(done_cb), SP(max_buffer_size),
                      SP(stream_cb), SP(start_time_sec), SP(start_time_usec));
}

py::dict SM::StreamParameters::as_dict() const {
    return ares::to_dict(NV(file_chunk_size), NV(duration), NV(save_directory),
                         NV(stop_on_sample_loss));
}

SM::CaptureParameters::CaptureParameters(const py::kwargs &kwargs) {
    ares::from_kwargs(kwargs, SP(capture_size), SP(silent));
}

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

void SM::set_sample_rate(int decimation) const {
    py::gil_scoped_release release;
    _set_sample_rate(decimation);
}

double SM::get_reference_level() const {
    py::gil_scoped_release release;
    return _get_reference_released();
}

SMConfigs SM::get_configs() const { return _configs; }

SmGpsInfo SM::get_gps_info(bool refresh) const {
    py::gil_scoped_release release;
    SmGpsInfo ret;
    _get_gps_info_released(refresh, ret);
    return ret;
}

std::tuple<int, int, int> SM::firmware_version() const {
    py::gil_scoped_release release;
    return _firmware_version_released();
}

SmDiagnostics SM::diagnostic_info() const {
    py::gil_scoped_release release;
    SmDiagnostics ret;
    _diagnostic_info_released(ret);
    return ret;
}

double SM::network_speed_test(double duration) const {
    py::gil_scoped_release release;
    return _network_speed_test_released(duration);
}

SmSFPDiagnostics SM::network_diagnostic_info() const {
    py::gil_scoped_release release;
    SmSFPDiagnostics ret;
    _network_diagnostics_released(ret);
    return ret;
}

void SM::open() {
    py::gil_scoped_release release;
    _open_released();
}

void SM::close() {
    py::gil_scoped_release release;
    _close_released();
}

void SM::abort_measurements() const {
    py::gil_scoped_release release;
    _abort_measurements_released();
}

bool SM::gps_sync(const SmGPSState &target_state, int64_t timeout_s) {
    py::gil_scoped_release release;
    return _gps_sync_released(target_state, timeout_s);
}

void SM::enable_gps_timestamping(bool enable, bool wait_disciplined,
                                 int64_t lock_timeout) {
    py::gil_scoped_release release;
    _enable_gps_timestamping_released(enable, wait_disciplined, lock_timeout);
}

py::dict SM::get_gps_module_info(const std::chrono::seconds &timeout) const {
    UbxMonVerPayload payload;

    _get_gps_module_info(timeout, payload);

    py::dict ret;
    ret["sw_version"] = payload.sw_version;
    ret["hw_version"] = payload.hw_version;
    ret["extensions"] = payload.extension;

    return ret;
}

py::dict SM::stream_iq_data(const py::kwargs &kwargs) {
    const StreamParameters params(kwargs);
    VerboseOperation operation(params.verbose);
    return _stream_iq_data(kwargs, params);
}

py::tuple SM::capture_iq(const py::kwargs &kwargs) const {
    VerboseOperation operation(kwargs);
    CaptureParameters params(kwargs);
    _capture_iq_configure(kwargs);

    uint64_t samples_per_capture = _configs.samples_per_capture;
    uint64_t bytes_per_capture =
        (samples_per_capture * 2 * sizeof(SH_COMPLEX_TEMPLATE_TYPE)) +
        sizeof(Capture::timestamp);
    uint64_t captures = params.capture_size / bytes_per_capture;

    std::vector<Capture> data(captures);

    py::array_t<complex_t> data_array({captures, samples_per_capture});
    py::buffer_info data_buf_info = data_array.request(true);

    py::array_t<int64_t> capture_times(static_cast<ssize_t>(captures));
    py::buffer_info time_buf_info = capture_times.request(true);

    py::array_t<SmGpsInfo> gps_array(static_cast<ssize_t>(captures));
    py::buffer_info gps_buf_info = gps_array.request(true);

    LOG_DBG("Collecting %lu captures", captures);
    LOG_DBG("Data size: %ld bytes", data_array.size() * data_array.itemsize());
    LOG_DBG("Timestamp data size: %ld bytes",
            capture_times.size() * capture_times.itemsize());
    LOG_DBG("Total size: %ld bytes",
            (data_array.size() * data_array.itemsize()) +
                (capture_times.size() * capture_times.itemsize()));

    for (size_t i = 0; i < captures; i++) {
        data[i].buf = static_cast<complex_t *>(data_buf_info.ptr) +
                      (i * samples_per_capture);
        data[i].timestamp = static_cast<int64_t *>(time_buf_info.ptr) + i;
        data[i].gps_info = static_cast<SmGpsInfo *>(gps_buf_info.ptr) + i;
    }

    _capture_iq_data(data, captures, params);

    return py::make_tuple(data_array, capture_times, gps_array);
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

void SM::_set_sample_rate(int decimation) const {
    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    std::bitset<sizeof(int) * CHAR_BIT> bits{static_cast<unsigned int>(decimation)};
    if (bits.count() != 1) {
        throw SmException("Decimation must be a power of 2");
    }

    SM_API_CALL(smSetIQSampleRate, _fd, decimation);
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

void SM::_get_gps_info_released(bool refresh, SmGpsInfo &ret) const {
    SmBool updated, refresh_ = refresh ? smTrue : smFalse;

    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    SM_API_CALL(smGetGPSInfo, _fd, refresh_, &updated, &ret.sec_since_epoch,
                &ret.latitude, &ret.longitude, &ret.altitude, nullptr, nullptr);
    ret.updated = updated == smTrue;
}

std::tuple<int, int, int> SM::_firmware_version_released() const {
    int major, minor, patch;

    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    SM_API_CALL(smGetFirmwareVersion, _fd, &major, &minor, &patch);

    return std::make_tuple(major, minor, patch);
}

void SM::_diagnostic_info_released(SmDiagnostics &diagnostics) const {
    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    SM_API_CALL(smGetFullDeviceDiagnostics, _fd, &diagnostics.diagnostics);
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

void SM::_network_diagnostics_released(SmSFPDiagnostics &info) const {
    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    if (!_is_networked()) {
        throw std::runtime_error("Device must be a networked device");
    }

    SM_API_CALL(smGetSFPDiagnostics, _fd, &info.temp, &info.voltage,
                &info.txPower, &info.rxPower);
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

    auto start_time = steady_now();
    do {
        locked = _acquire_gps_lock_target_state_released(target_state);
        if (!locked) {
            std::this_thread::sleep_for(1s);
        }
        time_elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                           steady_now() - start_time)
                           .count();
    } while (!locked && (!timeout || time_elapsed < timeout_s));

    return locked;
}

bool SM::_acquire_gps_lock_target_state_released(const SmGPSState &target) {
    SmGPSState state;

    SM_API_CALL(smGetGPSState, _fd, &state);

    if (_check_python_signals()) {
        LOG_INF("Python exception raised");
        std::rethrow_exception(_py_exception);
    }

    return state >= target;
}

void SM::_enable_gps_timestamping_released(bool enable, bool wait_disciplined,
                                           int64_t lock_timeout) {
    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    SmMode mode;
    SM_API_CALL(smGetCurrentMode, _fd, &mode);
    _log_mode();

    if (mode != smModeIdle) {
        LOG_ERR("Device must be idle");
        throw SmException(SmException::NOT_IDLE);
    }

    if (!enable) {
        LOG_INF("Disabling GPS timestamping");
        SM_API_CALL(smSetGPSTimebaseUpdate, _fd, smFalse);
        _gps_timestamps = false;
        return;
    }

    LOG_INF("Enabling GPS timestamping");
    SM_API_CALL(smSetGPSTimebaseUpdate, _fd, smFalse);
    _gps_timestamps = true;

    if (!_gps_configured) {
        LOG_INF("Waiting for GPS lock");
        _gps_sync_throw_released(smGPSStateLocked, lock_timeout);
        LOG_INF("Setting GPS Platform model");
        SM_API_CALL(smSetGPSPlatformModel, _fd, _configs.gps_model);
        _gps_configured = true;
    }

    if (wait_disciplined) {
        LOG_INF("Waiting for GPS disciplined timebase");
        _gps_sync_throw_released(smGPSStateDisciplined, lock_timeout);
    }
}

void SM::_gps_sync_throw_released(const SmGPSState &target, int64_t timeout_s) {
    auto start = steady_now();
    bool locked = _gps_sync_released(target, timeout_s);
    auto end = steady_now();

    if (!locked) {
        throw SmException(SmException::NO_GPS_LOCK);
    }

    int64_t time_elapsed =
        std::chrono::duration_cast<std::chrono::seconds>(end - start).count();
    LOG_INF("Time taken to %s: %ld seconds",
            target == smGPSStateLocked ? "acquire GPS lock"
                                       : "GPS discipline oscillator",
            time_elapsed);
}

void SM::_log_gps_state(SmGPSState state) {
    static SmGPSState prev_state = smGPSStateNotPresent;
    static int count = 0;

    if (state == prev_state && count != 0) {
        count = (count + 1) % 10;
        return;
    }

    switch (state) {
    case smGPSStateNotPresent:
        LOG_DBG("Current GPS state: Not Present");
        break;
    case smGPSStateLocked:
        LOG_DBG("Current GPS state: Locked");
        break;
    case smGPSStateDisciplined:
        LOG_DBG("Current GPS state: Disciplined");
        break;
    default:
        LOG_ERR("Invalid GPS state");
        break;
    }

    prev_state = state;
    count++;
}

void SM::_get_gps_module_info(const std::chrono::seconds &timeout,
                              UbxMonVerPayload &payload) const {
    py::gil_scoped_release release;
    UbxMsg response;

    _get_gps_module_info_released(response, timeout);
    parse_ubx_mon_ver(response, payload);
}

void SM::_get_gps_module_info_released(
    UbxMsg &response, const std::chrono::seconds &timeout) const {
    UbxMsg msg = {
        .type = MON_VER,
    };

    std::vector<uint8_t> ubx_msg;
    build_ubx_msg(msg, ubx_msg);

    LOG_DBG_HEXDUMP(ubx_msg, ubx_msg.size(), "Sending message");

    SM_API_CALL(smWriteToGPS, _fd, ubx_msg.data(), ubx_msg.size());

    if (!_wait_for_ubx_response_released(response, MON_VER, timeout)) {
        throw TimeoutError("Timed out waiting for UBX-MON-VER response");
    }

    LOG_DBG_HEXDUMP(response.payload, response.payload.size(),
                    "UBX-MON-VER Payload");
    LOG_DBG("CK_A: 0x%02X, CK_B: 0x%02X", response.ck_a, response.ck_b);
    LOG_DBG("Checksum bad: %s", response.bad_checksum ? "true" : "false");
}

bool SM::_wait_for_ubx_response_released(
    UbxMsg &response, UbxMsgType type,
    const std::chrono::seconds &timeout) const {
    constexpr size_t nmea_buffer_size = 1024;
    uint8_t nmea[nmea_buffer_size];
    int nmealen;

    auto timeout_time = steady_now() + timeout;
    while (steady_now() < timeout_time) {
        SmBool updated;
        std::vector<UbxMsg> msg_list;
        std::this_thread::sleep_for(100ms);
        nmealen = nmea_buffer_size;

        SM_API_CALL(smGetGPSInfo, _fd, smTrue, &updated, nullptr, nullptr,
                    nullptr, nullptr, reinterpret_cast<char *>(nmea), &nmealen);

        if (updated == smFalse) {
            continue;
        }

        std::vector dbg_buf(nmea, nmea + nmealen);
        LOG_DBG_HEXDUMP(dbg_buf, dbg_buf.size(), "Received data");
        parse_ubx_msg(nmea, nmealen, msg_list);
        LOG_DBG("Messages found: %d", msg_list.size());

        if (_find_ubx_message_released(msg_list, response, type)) {
            LOG_DBG("Message found");
            return true;
        }

        LOG_DBG("Message not found");
    }

    return false;
}

bool SM::_find_ubx_message_released(const std::vector<UbxMsg> &msg_list,
                                    UbxMsg &response, UbxMsgType type) {
    for (auto &m : msg_list) {
        if (m.type == type) {
            response = m;
            return true;
        }
    }

    return false;
}

void SM::_gps_spin_until_epoch_released(SmGpsInfo &info, StartTime &start) {
    ASSERT(_gps_timestamps,
           "GPS timestamping should be enabled to use this method");
    int64_t start_time = info.sec_since_epoch;

    LOG_INF("Waiting until %lld seconds since last epoch to start", start_time);

    do {
        (void)smGetGPSInfo(_fd, smTrue, nullptr, &info.sec_since_epoch,
                           &info.latitude, &info.longitude, &info.altitude,
                           nullptr, nullptr);
        std::this_thread::sleep_for(1ms);
        if (_check_python_signals()) {
            std::rethrow_exception(_py_exception);
        }
    } while (info.sec_since_epoch < start_time);

    start.seconds = info.sec_since_epoch;
}

void SM::_abort_measurements_released() const {
    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    LOG_DBG("Aborting measurements");
    _log_mode();

    SM_API_CALL(smAbort, _fd);
}

void SM::_stream_configure_from_kwargs(const py::kwargs &kwargs,
                                       bool &silent) const {
    ASSERT(_open, "Open check should have ran before calling this method");
    ASSERT(PyGILState_Check(), "The GIL must be held for this function");

    if (kwargs.contains(kw_cf)) {
        set_center_frequency(kwargs[kw_cf].cast<double>());
    }

    if (kwargs.contains(kw_decimation)) {
        set_sample_rate(kwargs[kw_decimation].cast<int>());
    }

    if (kwargs.contains(kw_bw)) {
        bool sw_filter = false;
        if (kwargs.contains(kw_sw_filter)) {
            sw_filter = kwargs[kw_sw_filter].cast<bool>();
        }

        set_bandwidth(kwargs[kw_bw].cast<double>(), sw_filter);
    }

    if (kwargs.contains(kw_ref_lvl)) {
        set_reference_level(kwargs[kw_ref_lvl].cast<double>());
    }

    if (kwargs.contains(kw_silent)) {
        silent = kwargs[kw_silent].cast<bool>();
    }
}

py::dict SM::_stream_iq_data(const py::kwargs &kwargs,
                             const StreamParameters &params) {
    if (!_open) {
        throw SmException(SmException::NOT_OPEN);
    }

    StreamResults results;
    bool silent = false;

    _stream_configure_from_kwargs(kwargs, silent);

    _stream_iq_data_run(params, results);

    py::dict ret;
    _build_stream_results(ret, results, params);
    return ret;
}

void SM::_build_stream_results(py::dict &ret, const StreamResults &results,
                               const StreamParameters &params) {
    py::dict diagnostics;
    py::dict start_time;
    py::list gps_data;
    py::dict hashes;

    diagnostics["save_duration"] = results.metadata.write_duration;
    diagnostics["resource_exhaustion"] = results.oom;
    ret["captures"] = results.metadata.total_captures;
    ret["samples_per_capture"] = _configs.samples_per_capture;
    ret["captures_per_chunk"] = results.captures_per_chunk;
    ret["diagnostics"] = diagnostics;
    ret["sample_loss"] = results.sample_loss;

    start_time["second"] = results.start_time.seconds;
    if (!_gps_timestamps) {
        start_time["microsecond"] = results.start_time.microseconds;
    } else {
        start_time["microsecond"] = py::none();
    }
    ret["start_time"] = start_time;

    for (const auto &gps_update : results.metadata.gps_updates) {
        py::dict gps;
        gps["sec_since_epoch"] = gps_update.sec_since_epoch;
        gps["latitude"] = gps_update.latitude;
        gps["longitude"] = gps_update.longitude;
        gps["altitude"] = gps_update.altitude;
        gps["chunk"] = gps_update.chunk;
        gps["capture"] = gps_update.capture;
        gps_data.append(gps);
    }

    ret["gps_data"] = gps_data;

    LOG_DBG("Saving hashes");
    for (size_t i = 0; i < results.metadata.iq_hash.size(); i++) {
        std::stringstream ss;
        ss << "iq" << i << ".c8";
        LOG_DBG("Hash for %s: 0x%llX", ss.str().c_str(),
                results.metadata.iq_hash[i]);
        hashes[ss.str().c_str()] = results.metadata.iq_hash[i];
    }

    LOG_DBG("Hash for ts.f8: 0x%llX", results.metadata.ts_hash);
    hashes["ts.f8"] = results.metadata.ts_hash;

    ret["hashes"] = hashes;
    ret["parameters"] = params.as_dict();
}

void SM::_stream_iq_data_run(const StreamParameters &params,
                             StreamResults &results) {
    py::gil_scoped_release release;
    _stream_iq_data_run_released(params, results);
}

void SM::_stream_iq_data_run_released(const StreamParameters &params,
                                      StreamResults &results) {
    uint64_t samples_per_capture = _configs.samples_per_capture;
    uint64_t bytes_per_capture =
        (samples_per_capture * 2 * sizeof(SH_COMPLEX_TEMPLATE_TYPE)) +
        sizeof(Capture::timestamp);
    results.captures_per_chunk = params.file_chunk_size / bytes_per_capture;

    LOG_DBG("Page size: %u", PAGE_SIZE);
    LOG_DBG("Queue size limit: %lu bytes", params.max_buffer_size);
    LOG_DBG("Stream duration: %ld s",
            std::chrono::duration_cast<std::chrono::seconds>(params.duration));

    stream_q capture_q;
    ares::Task<void(const StreamParameters &, StreamResults &, stream_q &)>
        consumer_task(std::bind_front(&SM::_stream_iq_save_data_no_gil, this));
    consumer_task.set_name("iq_data_consumer");
    consumer_task.start(std::cref(params), std::ref(results),
                        std::ref(capture_q));

    CaptureProgress::MemoryMonitor memory_monitor(
        bytes_per_capture, [&capture_q]() { return capture_q.size(); },
        params.max_buffer_size, params.silent);
    SmGpsInfo gps_start;
    gps_start.sec_since_epoch = params.start_time_sec;

    try {
        _stream_iq_configure(params, gps_start, results.start_time);
    } catch (...) {
        capture_q.put(static_cast<std::unique_ptr<RawCapture>>(nullptr));
        consumer_task.join();
        throw;
    }

    int64_t chunk = 0;
    memory_monitor.start();
    auto start = steady_now();
    for (; std::chrono::duration_cast<std::chrono::milliseconds>(
               steady_now() - start) < params.duration &&
           !results.metadata.save_failed && !memory_monitor.out_of_memory();
         chunk++) {
        results.sample_loss =
            _stream_iq_capture_chunk_released(results.captures_per_chunk,
                                              capture_q, chunk) ||
            results.sample_loss;

        if (_check_python_signals()) {
            LOG_INF("Python signal raised");
            memory_monitor.stop();
            capture_q.clear();
            capture_q.put(static_cast<std::unique_ptr<RawCapture>>(nullptr));
            consumer_task.join();
            std::rethrow_exception(_py_exception);
        }

        if (params.stop_on_sample_loss && results.sample_loss) {
            LOG_ERR("Stopping prematurely due to sample loss");
            break;
        }
    }

    auto duration = steady_now() - start;
    uint64_t total_bytes_collected =
        bytes_per_capture * results.captures_per_chunk * chunk;
    double duration_sec = std::chrono::duration<double>(duration).count();
    double bytes_per_second =
        ((static_cast<double>(total_bytes_collected) / duration_sec) / 1024.) /
        1e3;
    LOG_INF("Data collected");
    LOG_INF("%lu bytes captured in %f seconds", total_bytes_collected,
            duration_sec);
    LOG_INF("Capture speed: %f MB/s", bytes_per_second);

    memory_monitor.stop(true);

    capture_q.put(static_cast<std::unique_ptr<RawCapture>>(nullptr));
    consumer_task.join();

    if (results.metadata.save_failed) {
        throw std::runtime_error("Operation failed");
    }

    results.metadata.gps_updates.insert(results.metadata.gps_updates.begin(),
                                        gps_start);

    params.done_cb();

    results.oom = memory_monitor.out_of_memory();
}

bool SM::_stream_iq_capture_chunk_released(uint64_t captures,
                                           stream_q &capture_q,
                                           int64_t chunk_id) const {
    int sample_loss;
    bool sample_loss_ = false;
    uint32_t samples_per_capture = _configs.samples_per_capture;
    SmBool updated;

    for (uint64_t i = 0; i < captures; i++) {
        // TODO: Pre-allocate captures and capture vectors
        auto capture = std::make_unique<RawCapture>();
        capture->buf.resize(samples_per_capture * 2);

        // Results not checked for performance purposes. TODO: Need to profile
        // the difference between checks and no checks...
        (void)smGetGPSInfo(
            _fd, smFalse, &updated, &capture->gps_info.sec_since_epoch,
            &capture->gps_info.latitude, &capture->gps_info.longitude,
            &capture->gps_info.altitude, nullptr, nullptr);
        (void)smGetIQ(_fd, capture->buf.data(),
                      static_cast<int>(samples_per_capture), nullptr, 0,
                      &capture->timestamp, smFalse, &sample_loss, nullptr);

        capture->gps_info.updated =
            updated == smTrue && capture->gps_info.sec_since_epoch != 0;
        capture->gps_info.chunk = chunk_id;
        capture->gps_info.capture = i;
        capture->chunk_id = chunk_id;
        capture_q.put(std::move(capture));
        if (sample_loss == SM_TRUE) {
            LOG_WRN("SM API dropping samples");
            sample_loss_ = true;
        }
    }

    return sample_loss_;
}

void SM::_stream_iq_save_data_no_gil(const StreamParameters &params,
                                     StreamResults &results,
                                     stream_q &capture_q) const {
    uint64_t entries_written = 0;
    int32_t current_chunk = -1;
    std::vector<uint8_t> buffer;
    int iq_fd = -1, ts_fd = -1;
    xxh::hash_state64_t iq_hash_state(_configs.hash_seed);
    xxh::hash_state64_t ts_hash_state(_configs.hash_seed);
    bool iq_direct_access = ares::mount_device_nvme(params.save_directory);
    LOG_DBG("IQ direct access: %d", iq_direct_access);

    ts_fd = _stream_iq_open_fd_no_gil(ts_fd, params.save_directory, false, 0,
                                      false);
    if (ts_fd < 0) {
        results.metadata.save_failed = true;
        return;
    }

    buffer.reserve(_configs.samples_per_capture * 2 * 10);

    auto start = steady_now();
    while (true) {
        auto write_data = capture_q.get();

        if (write_data == nullptr) {
            _stream_iq_flush_chunk_no_gil(iq_fd, buffer, iq_direct_access,
                                          iq_hash_state, results.diagnostics);
            _stream_iq_save_hash_digest_no_gil(iq_fd, iq_hash_state,
                                               results.metadata.iq_hash);
            close_fd(iq_fd);
            break;
        }

        if (current_chunk != write_data->chunk_id) {
            _stream_iq_flush_chunk_no_gil(iq_fd, buffer, iq_direct_access,
                                          iq_hash_state, results.diagnostics);
            _stream_iq_save_hash_digest_no_gil(iq_fd, iq_hash_state,
                                               results.metadata.iq_hash);
            iq_fd = _stream_iq_open_fd_no_gil(iq_fd, params.save_directory,
                                              true, write_data->chunk_id,
                                              iq_direct_access);
            current_chunk = write_data->chunk_id;
            if (iq_fd < 0) {
                results.metadata.save_failed = true;
                break;
            }
        }

        const size_t num_bytes = write_data->buf.size() * sizeof(float);
        const uint8_t *data =
            reinterpret_cast<uint8_t *>(write_data->buf.data());
        buffer.insert(buffer.end(), data, data + num_bytes);
        double timestamp =
            static_cast<double>(write_data->timestamp) / ns_per_sec;
        int ret =
            _stream_iq_write_iq_data_no_gil(iq_fd, buffer, iq_direct_access,
                                            iq_hash_state, results.diagnostics);

        if (ret < 0) {
            continue;
        }

        ssize_t written = write(ts_fd, &timestamp, sizeof(timestamp));
        if (written < 0) {
            LOG_ERR("%s:%u write: %s",
                    std::source_location::current().file_name(),
                    std::source_location::current().line(), strerror(errno));
        }

        ts_hash_state.update(&timestamp, sizeof(timestamp));

        entries_written += 1;
        if (write_data->gps_info.updated) {
            results.metadata.gps_updates.emplace_back(write_data->gps_info);
        }
    }
    auto stop = steady_now();
    close_fd(ts_fd);
    results.metadata.ts_hash = ts_hash_state.digest();

    LOG_DBG("%lu bytes dropped", buffer.size());
    LOG_DBG("Entries written: %lu", entries_written);

    results.metadata.total_captures = entries_written;
    results.metadata.write_duration = stop - start;

    double speed =
        (static_cast<double>(results.diagnostics.data_bytes_written) /
         static_cast<double>(std::chrono::duration_cast<std::chrono::seconds>(
                                 results.metadata.write_duration)
                                 .count())) /
        1e6;
    LOG_DBG("Bytes captured: %lu bytes",
            results.diagnostics.data_bytes_written);
    LOG_DBG("Padding added: %lu bytes", results.diagnostics.padding_written);
    LOG_INF("Data saved at ~%f MB/s", speed);
}

int SM::_stream_iq_open_fd_no_gil(int old_fd, const std::string &save_dir,
                                  bool iq, int32_t chunk, bool direct) {
    std::stringstream ss;
    if (old_fd > 0) {
        close_fd(old_fd);
    }

    if (iq) {
        ss << save_dir << "/"
           << "iq" << std::setw(2) << std::setfill('0') << chunk << ".c8";
    }

    int new_fd = open_fd(ss.str().c_str(), direct);
    if (new_fd < 0) {
        LOG_ERR("open: %s", strerror(errno));
    }

    return new_fd;
}

int SM::_stream_iq_write_iq_data_no_gil(int iq_fd, std::vector<uint8_t> &data,
                                        bool direct,
                                        xxh::hash_state64_t &hash_stream,
                                        StreamDiagnostics &diagnostics) {
    int ret = 0;
    ssize_t bytes_written = 0;

    if (direct && data.size() >= PAGE_SIZE) {
        size_t size = (data.size() / PAGE_SIZE) * PAGE_SIZE;
        bytes_written = write(iq_fd, data.data(), size);
    } else if (!direct) {
        bytes_written = write(iq_fd, data.data(), data.size());
    }

    if (bytes_written < 0) {
        LOG_ERR("%s:%u write: %s", std::source_location::current().file_name(),
                std::source_location::current().line(), strerror(errno));
        ret = bytes_written;
    } else {
        hash_stream.update(data.data(), bytes_written);
        data.erase(data.begin(), data.begin() + bytes_written);
        diagnostics.data_bytes_written += bytes_written;
    }

    return ret;
}

void SM::_stream_iq_flush_chunk_no_gil(int iq_fd, std::vector<uint8_t> &buffer,
                                       bool direct,
                                       xxh::hash_state64_t &hash_stream,
                                       StreamDiagnostics &diagnostics) {
    ssize_t err = 0;
    size_t old_size = buffer.size();

    if (!buffer.empty() && direct) {
        ASSERT(iq_fd > 0, "The file descriptor should be positive");
        size_t new_size = (((old_size - 1) / PAGE_SIZE) + 1) * PAGE_SIZE;
        buffer.resize(new_size);
        err = write(iq_fd, buffer.data(), buffer.size());
    } else if (!buffer.empty()) {
        ASSERT(iq_fd > 0, "The file descriptor should be positive");
        err = write(iq_fd, buffer.data(), buffer.size());
    }

    if (err < 0) {
        LOG_ERR("%s:%u write: %s", std::source_location::current().file_name(),
                std::source_location::current().line(), strerror(errno));
    } else if (!buffer.empty()) {
        hash_stream.update(buffer.data(), err);
        buffer.erase(buffer.begin(), buffer.begin() + err);
        diagnostics.data_bytes_written += old_size;
        diagnostics.padding_written += (err - old_size);
    }
}

void SM::_stream_iq_save_hash_digest_no_gil(
    int iq_fd, xxh::hash_state64_t &hash_stream,
    std::vector<xxh::hash64_t> &save_vector) const {
    if (iq_fd < 0) {
        return;
    }
    save_vector.emplace_back(hash_stream.digest());
    hash_stream.reset(_configs.hash_seed);
}

void SM::_stream_iq_configure(const StreamParameters &params, SmGpsInfo &info,
                              StartTime &start) {
    ASSERT(_open, "Open check should have ran before calling this method");
    SM_API_CALL(smSetIQDataType, _fd, smDataType32fc);

    if (_gps_timestamps) {
        _gps_spin_until_epoch_released(info, start);
    } else {
        spin_until_released(params.start_time_sec, params.start_time_usec,
                            [this] {
                                if (_check_python_signals()) {
                                    std::rethrow_exception(_py_exception);
                                }
                            });
        auto [seconds, microseconds] = time_now();
        start.seconds = seconds;
        start.microseconds = microseconds;
    }

    SM_API_CALL(smConfigure, _fd, smModeIQStreaming);
}

void SM::_capture_iq_configure(const py::kwargs &kwargs) const {
    ASSERT(_open, "Open check should have ran before calling this method");
    ASSERT(PyGILState_Check(), "The GIL must be held for this function");

    if (kwargs.contains(kw_cf)) {
        set_center_frequency(kwargs[kw_cf].cast<double>());
    }

    if (kwargs.contains(kw_decimation)) {
        set_sample_rate(kwargs[kw_decimation].cast<double>());
    }

    if (kwargs.contains(kw_bw)) {
        bool sw_filter = false;
        if (kwargs.contains(kw_sw_filter)) {
            sw_filter = kwargs[kw_sw_filter].cast<bool>();
        }

        set_bandwidth(kwargs[kw_bw].cast<double>(), sw_filter);
    }

    if (kwargs.contains(kw_ref_lvl)) {
        set_reference_level(kwargs[kw_ref_lvl].cast<double>());
    }
}

void SM::_capture_iq_data(std::vector<Capture> &capture_data, uint64_t captures,
                          const CaptureParameters &params) const {
    py::gil_scoped_release release;
    _capture_iq_data_released(capture_data, captures, params);
}

void SM::_capture_iq_data_released(std::vector<Capture> &capture_data,
                                   uint64_t captures,
                                   const CaptureParameters &params) const {
    ASSERT(_open, "The device must be open to call this method");
    CaptureProgress::Progress progress(captures, _configs.samples_per_capture,
                                       params.silent);

    LOG_INF("Starting data capture");
    progress.start();
    for (auto &[buf, timestamp, gps_info] : capture_data) {
        (void)smGetIQ(_fd, buf, static_cast<int>(_configs.samples_per_capture),
                      nullptr, 0, timestamp, smFalse, nullptr, nullptr);
        smGetGPSInfo(_fd, smFalse, nullptr, &gps_info->sec_since_epoch,
                     &gps_info->latitude, &gps_info->longitude,
                     &gps_info->altitude, nullptr, nullptr);
        progress.update();
    }
    progress.update();
    LOG_DBG("Data collection duration: %ld ms", progress.duration_ms());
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
