/**
 * @file sm.hpp
 *
 * @brief Class declaration of the SM platform and its metadata.
 *
 * @date 11/5/2025
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */
#ifndef VERSION_SM_HPP
#define VERSION_SM_HPP

#include <ares-iq/common.hpp>
#include <ares-iq/signal-hound/sm/sm_api.hpp>
#include <ares-iq/signal-hound/sm_configs.hpp>
#include <ares-iq/signal-hound/sm_diagnostics.hpp>
#include <ares-iq/signal-hound/ubx_msg.hpp>
#include <ares/data-structures/queue.hpp>
#include <ares/smf/smf.hpp>
#include <complex>
#include <functional>
#include <pybind11/pybind11.h>
#include <xxhash.hpp>

namespace py = pybind11;
namespace smf = ares::smf;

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

/**
 * @class SM
 * The base class for SM devices. This should be wrapped with Python.
 */
class SMOld {
  public:
    /**
     * Constructor.
     * @param configs The configurations for the SM device.
     */
    explicit SM(const SMConfigs &configs)
        : _configs(configs), _stream_sm(_build_stream_state_machine()) {}

    /**
     * Destructor.
     */
    ~SM();

    /**
     * Set the center frequency.
     *
     * @param[in] cf The new center frequency in Hz.
     *
     * @throws todo
     */
    void set_center_frequency(double cf) const;

    [[nodiscard]] double get_center_frequency() const;
    void set_bandwidth(double bw, bool sw_filter) const;
    [[nodiscard]] double get_bandwidth() const;
    void set_reference_level(double ref_lvl) const;
    [[nodiscard]] double get_reference_level() const;

    /**
     * Capture IQ data.
     * @param[in] center The center frequency in Hz.
     * @param[in] bw The bandwidth in Hz.
     * @param[in] capture_size The amount of data to capture in bytes.
     * @param[in] silent Hide the progress bar.
     * @param[in] verbose Show the logging messages.
     * @return The captured complex data in a numpy array and the capture
     * timestamps.
     */
    py::tuple capture_iq(double center, double bw, uint64_t capture_size,
                         bool silent, bool verbose);

    /**
     * Retrieve the firmware version.
     * @return A tuple representing the major, minor, and revision number of the
     * firmware version.
     */
    std::tuple<int, int, int> firmware_version() const;

    /**
     * Retrieve diagnostic information from the Sm device. This requires the
     * device to be open first (@ref capture_iq() opens a device and leaves it
     * open).
     * @return Device diagnostic information.
     */
    SmDiagnostics diagnostic_info() const;

    /**
     * Acquire a GPS lock before collecting any data.
     *
     * @param[in] target_state The target state for acquiring a GPS lock.
     * @param[in] timeout_s The timeout for acquiring a GPS lock in seconds.
     * @return `true` if a GPS lock was acquired. `false` otherwise.
     *
     * @note If a connection to the device is not already open, then
     * this will open the device.
     */
    bool gps_sync(const SmGPSState &target_state, int64_t timeout_s);

    /**
     * Run a network speed test.
     *
     * @param[in] duration The amount of time in seconds to run the test for.
     * @return The bytes per a second.
     *
     * @note If a connection to the device is not already open, then
     * this will open the device.
     */
    double network_speed_test(double duration) const;

    /**
     * Retrieve the diagnostic information for the SFP+ port.
     * @return SFP+ port diagnostics.
     * @note This only works for networked devices.
     */
    SmSFPDiagnostics network_diagnostic_info() const;

    /**
     * Open a connection to an SM device.
     */
    void open();

    /**
     * Close a connection to  an SM device.
     */
    void close();

    /**
     * Stream captured I/Q data directly to storage.
     *
     * @param[in] params The stream parameters.
     * @return Stream capture metadata.
     */
    py::dict stream_iq_data(const StreamParameters &params);

    /**
     * Retrieve the configurations for the SM device.
     * @return The SM device configurations passed in upon initialization.
     */
    SMConfigs get_configs() const;

    /**
     * Retrieve the current GPS information from the SM device.
     * @param[in] refresh Force the GPS information to refresh.
     * @return The current GPS information.
     */
    SmGpsInfo get_gps_info(bool refresh) const;

    /**
     * Enable or disable GPS timestamping.
     *
     * @param[in] enable Flag to enable or disable GPS timestamping.
     * @param[in] wait_disciplined Wait for the oscillator to be disciplined by
     * the GPS. This has no effect when the @p enable flag is set to @p false.
     * @param[in] lock_timeout The amount of seconds to wait for a lock and to
     * wait for the oscillator to get disciplined when @p wait_disciplined gets
     * set to @p true. Set to @p 0 to wait indefinitely.
     */
    void enable_gps_timestamping(bool enable, bool wait_disciplined,
                                 int64_t lock_timeout);

    /**
     * Abort the current measurement mode.
     */
    void abort_measurements() const;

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

    /**
     * Retrieve the SM GPS module information.
     *
     * @param[in] timeout The maximum amount of time to wait for a response.
     *
     * @return A dictionary with the software version string, hardware version
     * string, and a list of all the version extension strings.
     */
    py::dict get_gps_module_info(const std::chrono::seconds &timeout) const;

    /**
     * Retrieve the configured reference level.
     *
     * @return The configured reference level in dBm.
     *
     * @note The reference level is set in the stream parameters.
     */
    double reference_level() const;

  private:
    typedef std::complex<SH_COMPLEX_TEMPLATE_TYPE> complex_t;

    int fd = -1;
    SMConfigs _configs;
    bool _open = false;
    bool _gps_configured = false;
    bool _gps_timestamps = false;
    std::exception_ptr py_exception = nullptr;

    enum StreamStates : size_t {
        CONFIGURATION = 0,
        WAIT_UNTIL_TIME = 1,
        COLLECT = 2,
        DONE = 3,

        INVALID_STATE
    };

    using StreamState = smf::state<StreamStates, int, INVALID_STATE>;
    using StreamStateMachine =
        smf::state_machine<StreamStates, int, INVALID_STATE>;
    using StreamStateArray = std::array<const StreamState, INVALID_STATE>;

    static StreamStateMachine _build_stream_state_machine();

    static void configuration_entry(StreamStateMachine &o);
    static smf::state_result configuration_run(StreamStateMachine &o);
    static void configuration_exit(StreamStateMachine &o);

    static void wait_until_time_entry(StreamStateMachine &o);
    static smf::state_result wait_until_time_run(StreamStateMachine &o);
    static void wait_until_time_exit(StreamStateMachine &o);

    static void collect_entry(StreamStateMachine &o);
    static smf::state_result collect_run(StreamStateMachine &o);
    static void collect_exit(StreamStateMachine &o);

    static void done_entry(StreamStateMachine &o);
    static smf::state_result done_run(StreamStateMachine &o);
    static void done_exit(StreamStateMachine &o);

    StreamStateMachine _stream_sm;

    std::tuple<int, int, int> firmware_version_released() const;
    SmDiagnostics diagnostic_info_released() const;
    double network_speed_test_released(double duration) const;
    SmSFPDiagnostics network_diagnostic_info_released() const;

    void log_mode() const;
    bool check_python_signals();
    bool is_networked() const;

    SmStatus open_networked_device_released();
    SmStatus open_serial_device_released();
    void open_released();

    void close_released();

    SmGpsInfo get_gps_info_released(bool refresh) const;

    static void log_gps_state(SmGPSState state);
    bool acquire_gps_lock_target_state_released(SmGPSState target_state);
    bool gps_sync_released(const SmGPSState &target_state, int64_t timeout);
    void gps_sync_released_throw_no_lock(const SmGPSState &target_state,
                                         int64_t timeout);
    void enable_gps_timestamping_released(bool enable, bool wait_disciplined,
                                          int64_t lock_timeout);

    void abort_measurements_released() const;

    struct Capture {
        complex_t *buf;
        int64_t *timestamp;
        SmGpsInfo *gps_info;
    };

    void wait_until_gps_epoch_released(SmGpsInfo &info, StartTime &start);
    void capture_iq_configure_released(const StreamParameters &params,
                                       SmGpsInfo &info, StartTime &start);
    void capture_iq_configure(const StreamParameters &params, SmGpsInfo &info,
                              StartTime &start);
    void capture_iq_internal_released(std::vector<Capture> &data,
                                      uint64_t captures,
                                      uint64_t samples_per_capture,
                                      bool silent) const;
    void capture_iq_internal(std::vector<Capture> &data, uint64_t captures,
                             uint64_t samples_per_capture, bool silent) const;
    py::tuple capture_iq_internal(double center, double bw,
                                  uint64_t capture_size, bool silent);

    struct RawCapture {
        std::vector<SH_COMPLEX_TEMPLATE_TYPE> buf;
        SmGpsInfo gps_info = {};
        int64_t timestamp;
        int32_t chunk_id;
    };

    struct RecordingMetadata {
        std::chrono::steady_clock::duration write_duration;
        uint64_t total_captures = 0;
        volatile bool save_failed = false;
        volatile bool signal_received = false;
        std::vector<SmGpsInfo> gps_updates;
        std::vector<xxh::hash64_t> iq_hash;
        xxh::hash64_t ts_hash;
    };

    struct StreamDiagnostics {
        size_t padding_written = 0;
        size_t data_bytes_written = 0;
    };
    StreamDiagnostics _stream_diagnostics;

    bool stream_iq_data_capture_released(
        uint64_t captures, ares::queue<std::unique_ptr<RawCapture>> &queue,
        int32_t chunk) const;
    void stream_iq_data_capture_released(const StreamParameters &params,
                                         uint64_t &captures_per_chunk,
                                         RecordingMetadata &metadata, bool &oom,
                                         bool &sample_loss,
                                         StartTime &start_time);
    void stream_iq_data_capture(const StreamParameters &params,
                                uint64_t &captures_per_chunk,
                                RecordingMetadata &metadata, bool &oom,
                                bool &sample_loss, StartTime &start_time);

    py::dict stream_iq_data_internal(const StreamParameters &params);
    void
    stream_iq_data_to_disk(const StreamParameters &params,
                           RecordingMetadata &metadata,
                           ares::queue<std::unique_ptr<RawCapture>> &queue);
    int stream_iq_write_iq_data(int iq_fd, std::vector<uint8_t> &data,
                                bool direct, xxh::hash_state64_t &hash_stream);
    void stream_iq_flush_chunk(int iq_fd, std::vector<uint8_t> &buffer,
                               bool direct, xxh::hash_state64_t &hash_stream);
    void save_hash_digest(int iq_fd, xxh::hash_state64_t &hash_stream,
                          std::vector<xxh::hash64_t> &save_vector) const;
    static int stream_iq_open_fd(int old_fd, const std::string &save_dir,
                                 bool iq, int32_t chunk, bool direct);

    void
    get_gps_module_info_released(UbxMsg &response,
                                 const std::chrono::seconds &timeout) const;
    bool
    wait_for_ubx_response_released(UbxMsg &response, UbxMsgType type,
                                   const std::chrono::seconds &timeout) const;
    static bool find_ubx_message_released(const std::vector<UbxMsg> &msg_list,
                                          UbxMsg &response, UbxMsgType type);

    static void warn_python(const std::stringstream &ss);
};

#endif // VERSION_SM_HPP