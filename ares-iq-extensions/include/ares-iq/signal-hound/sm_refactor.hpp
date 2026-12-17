/**
 * @file sm_refactor.hpp
 *
 * @brief
 *
 * @date 12/15/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#ifndef ARES_SM_HPP
#define ARES_SM_HPP

#include <ares-iq/signal-hound/sm/sm_api.hpp>
#include <ares-iq/signal-hound/sm_configs.hpp>
#include <ares-iq/signal-hound/sm_diagnostics.hpp>
#include <ares-iq/signal-hound/ubx_msg.hpp>
#include <ares/data-structures/queue.hpp>
#include <ares/smf/smf.hpp>
#include <ares/synchronization/shared_flag.hpp>
#include <chrono>
#include <complex>
#include <pybind11/pybind11.h>
#include <xxhash.hpp>

namespace py = pybind11;
namespace smf = ares::smf;

using namespace std::chrono_literals;

/**
 * The base type for the complex data.
 */
#define SH_COMPLEX_TEMPLATE_TYPE float

/**
 * @struct SmGpsInfo
 * GPS information from the SM device.
 */
struct SmGpsInfo {
    /**
     * .
     */
    SmGpsInfo() = default;

    /**
     * Number of seconds since epoch as reported by the GPS NMEA sentences. Last
     * reported value by the GPS. If the GPS is not locked, this value will be
     * set to zero.
     */
    int64_t sec_since_epoch = 0;

    /**
     * Latitude in decimal degrees. If the GPS is not locked, this value will be
     * set to zero.
     */
    double latitude = 0.0;

    /**
     * Longitude in decimal degrees. If the GPS is not locked, this value will
     * be set to zero.
     */
    double longitude = 0.0;

    /**
     * Altitude in meters. If the GPS is not locked, this value will be set to
     * zero.
     */
    double altitude = 0.0;

    /**
     * Flag indicating that the GPS data has been updated.
     */
    bool updated = false;

    /**
     * Chunk index the GPS entry is associated with.
     * @note This is for internal use with the stream API.
     */
    int64_t chunk = 0;

    /**
     * Capture index the GPS entry is associated with.
     * @note This is for internal use with the stream API.
     */
    size_t capture = 0;
};

/**
 * @struct StartTime
 * Timeval specification.
 */
struct StartTime {
    /**
     * Seconds since epoch.
     */
    int64_t seconds = 0;

    /**
     * Microseconds.
     */
    int64_t microseconds = 0;
};

class SM {
    using complex_t = std::complex<SH_COMPLEX_TEMPLATE_TYPE>;

    struct Capture {
        complex_t *buf;
        int64_t *timestamp;
        SmGpsInfo *gps_info;
    };

    struct RawCapture {
        std::vector<SH_COMPLEX_TEMPLATE_TYPE> buf;
        SmGpsInfo gps_info = {};
        int64_t timestamp = 0;
        int32_t chunk_id = 0;
    };

    using stream_q = ares::queue<std::unique_ptr<RawCapture>>;

    struct RecordingMetadata {
        std::chrono::steady_clock::duration write_duration;
        uint64_t total_captures = 0;
        ares::SharedFlag save_failed;
        ares::SharedFlag signal_received;
        std::vector<SmGpsInfo> gps_updates;
        std::vector<xxh::hash64_t> iq_hash;
        xxh::hash64_t ts_hash;
    };

    struct StreamDiagnostics {
        size_t padding_written = 0;
        size_t data_bytes_written = 0;
    };

    struct StreamResults {
        bool sample_loss = false;
        bool oom = false;
        RecordingMetadata metadata;
        StartTime start_time;
        uint64_t captures_per_chunk;
        StreamDiagnostics diagnostics;
    };

    struct StreamParameters {
        explicit StreamParameters(const py::kwargs &kwargs);

        uint64_t file_chunk_size = 4000000000;
        std::chrono::milliseconds duration = 0s;
        std::string save_directory;
        bool silent = true;
        bool verbose = false;
        bool stop_on_sample_loss = false;
        std::function<void()> done_cb = nullptr;
        uint64_t max_buffer_size = 0;
        std::function<void()> stream_cb = nullptr;
        int64_t start_time_sec = 0;
        int64_t start_time_usec = 0;

        py::dict as_dict() const;
    };

    struct CaptureParameters {
        explicit CaptureParameters(const py::kwargs &kwargs);

        uint64_t capture_size;
        bool silent;
    };

    inline static auto steady_now = std::chrono::steady_clock::now;
    inline static auto system_now = std::chrono::system_clock::now;
    inline static auto high_precision_now =
        std::chrono::high_resolution_clock::now;

  public:
    /**
     *
     * @param configs
     */
    explicit SM(const SMConfigs &configs) : _configs(configs) {}
    ~SM();

    // setters
    void set_center_frequency(double cf) const;
    void set_bandwidth(double bw, bool sw_filter) const;
    void set_reference_level(double ref_lvl) const;
    void set_sample_rate(int decimation) const;

    // getters
    [[nodiscard]] double get_center_frequency() const;
    [[nodiscard]] std::tuple<double, double> get_bandwidth() const;
    [[nodiscard]] double get_reference_level() const;
    [[nodiscard]] SMConfigs get_configs() const;
    [[nodiscard]] SmGpsInfo get_gps_info(bool refresh) const;

    // Diagnostics
    std::tuple<int, int, int> firmware_version() const;
    SmDiagnostics diagnostic_info() const;
    double network_speed_test(double duration) const;
    SmSFPDiagnostics network_diagnostic_info() const;

    // Link control
    void open();
    void close();

    // GPS stuff
    bool gps_sync(const SmGPSState &target_state, int64_t timeout_s);
    void enable_gps_timestamping(bool enable, bool wait_disciplined,
                                 int64_t lock_timeout);
    py::dict get_gps_module_info(const std::chrono::seconds &timeout) const;

    // SM utilities
    void abort_measurements() const;

    // IQ data collection
    py::dict stream_iq_data(const py::kwargs &kwargs);
    py::tuple capture_iq(const py::kwargs &kwargs);

  private:
    // attributes
    int _fd = -1;
    SMConfigs _configs;
    bool _open = false;
    bool _gps_configured = false;
    bool _gps_timestamps = false;
    std::exception_ptr _py_exception = nullptr;

    // private setters
    void _set_center_frequency_released(double cf) const;
    void _set_bandwidth_released(double bw, bool sw_filter) const;
    void _set_reference_level_released(double ref) const;
    void _set_sample_rate(int decimation) const;

    // private getters
    double _get_center_frequency_released() const;
    std::tuple<double, double> _get_bandwidth_released() const;
    double _get_reference_released() const;
    void _get_gps_info_released(bool refresh, SmGpsInfo &ret) const;

    // Private diagnostic stuff
    std::tuple<int, int, int> _firmware_version_released() const;
    void _diagnostic_info_released(SmDiagnostics &diagnostics) const;
    double _network_speed_test_released(double duration) const;
    void _network_diagnostics_released(SmSFPDiagnostics &info) const;

    // Private link control
    void _open_networked_device_released();
    void _open_serial_device_released();
    void _open_released();
    void _close_released();

    // Private GPS stuff
    bool _gps_sync_released(const SmGPSState &target_state, int64_t timeout_s);
    bool _acquire_gps_lock_target_state_released(const SmGPSState &target);
    void _enable_gps_timestamping_released(bool enable, bool wait_disciplined,
                                           int64_t lock_timeout);
    void _gps_sync_throw_released(const SmGPSState &target, int64_t timeout_s);
    static void _log_gps_state(SmGPSState state);
    void _get_gps_module_info(const std::chrono::seconds &timeout,
                              UbxMonVerPayload &payload) const;
    void
    _get_gps_module_info_released(UbxMsg &response,
                                  const std::chrono::seconds &timeout) const;
    bool
    _wait_for_ubx_response_released(UbxMsg &response, UbxMsgType type,
                                    const std::chrono::seconds &timeout) const;
    static bool _find_ubx_message_released(const std::vector<UbxMsg> &msg_list,
                                           UbxMsg &response, UbxMsgType type);
    void _gps_spin_until_epoch_released(SmGpsInfo &info, StartTime &start);

    // Private SM utilities
    void _abort_measurements_released() const;

    // Streaming Functions
    void _stream_configure_from_kwargs(const py::kwargs &kwargs,
                                       bool &silent) const;
    py::dict _stream_iq_data(const py::kwargs &kwargs,
                             const StreamParameters &params);
    void _build_stream_results(py::dict &ret, const StreamResults &results,
                               const StreamParameters &params);
    void _stream_iq_data_run(const StreamParameters &params,
                             StreamResults &results);
    void _stream_iq_data_run_released(const StreamParameters &params,
                                      StreamResults &results);
    bool _stream_iq_capture_chunk_released(uint64_t captures,
                                           stream_q &capture_q,
                                           int64_t chunk_id) const;
    void _stream_iq_save_data_no_gil(const StreamParameters &params,
                                     StreamResults &results,
                                     stream_q &capture_q) const;
    static int _stream_iq_open_fd_no_gil(int old_fd,
                                         const std::string &save_dir, bool iq,
                                         int32_t chunk, bool direct);

    static int _stream_iq_write_iq_data_no_gil(int iq_fd,
                                               std::vector<uint8_t> &data,
                                               bool direct,
                                               xxh::hash_state64_t &hash_stream,
                                               StreamDiagnostics &diagnostics);

    static void _stream_iq_flush_chunk_no_gil(int iq_fd,
                                              std::vector<uint8_t> &buffer,
                                              bool direct,
                                              xxh::hash_state64_t &hash_stream,
                                              StreamDiagnostics &diagnostics);
    void _stream_iq_save_hash_digest_no_gil(
        int iq_fd, xxh::hash_state64_t &hash_stream,
        std::vector<xxh::hash64_t> &save_vector) const;
    void _stream_iq_configure(const StreamParameters &params, SmGpsInfo &info,
                              StartTime &start);

    // IQ Capture Functions
    void _capture_iq_configure(const py::kwargs &kwargs) const;
    void _capture_iq_data(std::vector<Capture> &capture_data, uint64_t captures,
                          const CaptureParameters &params) const;
    void _capture_iq_data_released(std::vector<Capture> &capture_data,
                                   uint64_t captures,
                                   const CaptureParameters &params) const;

    // Private general utilities
    bool _is_networked() const;
    void _log_mode() const;
    bool _check_python_signals();

    // SM API error handlers
    static void _throw_api_exception(const std::stringstream &ss);
    static void _warn_api_usage(const std::stringstream &ss);
    template <typename... Args>
    void _check_sm_result(SmStatus code, const char *api,
                          Args &&...args) const {
        if (code == smNoError) {
            return;
        }

        std::stringstream ss;
        ss << api << "(";

        if constexpr (sizeof...(Args) > 0) {
            size_t i = 0;
            auto process = [&](auto &&item) {
                ss << item;
                if ((++i) < sizeof...(Args)) {
                    ss << ", ";
                }
            };

            (process(std::forward<Args>(args)), ...);
        }

        ss << "): " << smGetErrorString(code);

        if (code < smNoError) {
            _throw_api_exception(ss);
        } else {
            _warn_api_usage(ss);
        }
    }
};

#endif // ARES_SM_HPP
