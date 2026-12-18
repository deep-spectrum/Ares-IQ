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
#include <ares/synchronization/shared_flag.hpp>
#include <chrono>
#include <complex>
#include <pybind11/pybind11.h>
#include <xxhash.hpp>

namespace py = pybind11;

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
        std::chrono::milliseconds duration = 5s;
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

        uint64_t capture_size = 4000000000;
        bool silent = true;
    };

    inline static auto steady_now = std::chrono::steady_clock::now;
    inline static auto system_now = std::chrono::system_clock::now;
    inline static auto high_precision_now =
        std::chrono::high_resolution_clock::now;

  public:
    /**
     * Constructor.
     * @param configs The configurations for the SM device.
     */
    explicit SM(const SMConfigs &configs) : _configs(configs) {}

    /**
     * Destructor.
     */
    ~SM();

    /**
     * @defgroup setters
     * @{
     */

    /**
     * Set the center frequency for I/Q streaming.
     *
     * @param[in] cf The new center frequency in Hz.
     */
    void set_center_frequency(double cf) const;

    /**
     * Specify the bandwidth and the software filter for I/Q streaming.
     *
     * @param[in] bw The bandwidth in Hz.
     * @param[in] sw_filter Set to true to enable software filtering (USB
     * devices only). This value is ignored for 10GbE devices.
     */
    void set_bandwidth(double bw, bool sw_filter) const;

    /**
     * Set the sensitivity of the receiver.
     *
     * @param[in] ref_lvl The reference level of the receiver in dBm.
     */
    void set_reference_level(double ref_lvl) const;

    /**
     * Set sample rate for I/Q streaming.
     *
     * @param[in] decimation Decimation of the I/Q data as a power of 2.
     */
    void set_sample_rate(int decimation) const;

    /**
     * @}
     *
     * @defgroup getters
     * @{
     */

    /**
     * Get the I/Q streaming center frequency.
     * @return The center frequency in Hz.
     */
    [[nodiscard]] double get_center_frequency() const;

    /**
     * Get the bandwidth of the I/Q capture in Hz and the sample rate in Hz.
     *
     * @return tuple[bandwidth, sample_rate]
     */
    [[nodiscard]] std::tuple<double, double> get_bandwidth() const;

    /**
     * Retrieve the current device reference level.
     * @return reference level in dBm.
     */
    [[nodiscard]] double get_reference_level() const;

    /**
     * Get the SM configurations.
     * @return The SM configurations passed in through the constructor.
     */
    [[nodiscard]] SMConfigs get_configs() const;

    /**
     * Acquire the latest GPS information which includes a time stamp and
     * location information. The GPS info is updated once per second at the PPS
     * interval.
     *
     * @param[in] refresh When set to true and the device is not in a streaming
     * mode, the API will request the latest GPS information. Otherwise, the
     * last retrieved data is returned.
     * @return The most up-to-date GPS information.
     */
    [[nodiscard]] SmGpsInfo get_gps_info(bool refresh) const;

    /**
     * @}
     *
     * @defgroup diagnostics
     * @{
     */

    /**
     * Get the firmware version of the device.
     *
     * @return tuple[major, minor, revision]
     */
    std::tuple<int, int, int> firmware_version() const;

    /**
     * Returns operational information about a device.
     *
     * @return Device diagnostic information.
     */
    SmDiagnostics diagnostic_info() const;

    /**
     * This function is for networked (10GbE) devices only. Measure the network
     * throughput between the device and the PC. Useful for troubleshooting
     * network throughput issues.
     *
     * @param[in] duration The duration of the test specified in seconds.
     * Can be values between 16ms and 100s. Recommended value of 1 second
     * minimum to produce good averaging and reduce startup overhead.
     *
     * @return The measured bytes per second throughput between the device and
     * the PC.
     */
    double network_speed_test(double duration) const;

    /**
     * For networked (10GbE) devices only. Returns a number of diagnostic
     * information for the SFP+ transceiver attached to the device.
     *
     * @return The SFP+ transceiver diagnostic information.
     */
    SmSFPDiagnostics network_diagnostic_info() const;

    /**
     * @}
     *
     * @defgroup utilities
     * @{
     */

    /**
     * Open a connection to an SM device.
     */
    void open();

    /**
     * Close a connection to an SM device.
     */
    void close();

    /**
     * This function ends the current measurement mode and puts the device into
     * the idle state. Any current measurements are completed and discarded and
     * will not be accessible after this function returns.
     */
    void abort_measurements() const;

    /**
     * @}
     *
     * @defgroup GPS
     * @{
     */

    /**
     * Acquire the desired GPS state.
     *
     * @param[in] target_state The GPS state the device should be in after
     * successful execution.
     * @param[in] timeout_s The amount of time in seconds to wait for the GPS
     * state to be acquired.
     *
     * @return @p true if the desired GPS state was acquired, @p false
     * otherwise.
     */
    bool gps_sync(const SmGPSState &target_state, int64_t timeout_s);

    /**
     * Enable or disable GPS timestamping.
     *
     * @param[in] enable @p true to enable GPS timestamping. @p false otherwise.
     * @param[in] wait_disciplined If @p true, wait for the oscillator to be
     * disciplined by the GPS. This has no effect if enable is @p false.
     * @param[in] lock_timeout The amount of time to wait in seconds for a GPS
     * lock and to wait for the oscillator to get disciplined if
     * wait_disciplined is @p true.
     */
    void enable_gps_timestamping(bool enable, bool wait_disciplined,
                                 int64_t lock_timeout);

    /**
     * Retrieve the SM GPS module information.
     *
     * @param[in] timeout The maximum amount of time to wait for a response in
     * seconds.
     *
     * @return A dictionary of the module version information.
     */
    py::dict get_gps_module_info(const std::chrono::seconds &timeout) const;

    /**
     * @}
     *
     * @defgroup data_collection
     * @{
     */

    /**
     * Stream captured I/Q data directly to storage.
     *
     * @param[in] kwargs Python key-word arguments.
     *
     * @return Metadata from the IQ stream.
     */
    py::dict stream_iq_data(const py::kwargs &kwargs);

    /**
     * Capture I/Q data for later processing.
     *
     * @param[in] kwargs Python key-word arguments.
     *
     * @return tuple[np.array(dtype=np.complex64), np.array(dtype=np.float64),
     * np.array(dtype=GpsInfo)]
     */
    py::tuple capture_iq(const py::kwargs &kwargs) const;

    /**
     * @}
     */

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
