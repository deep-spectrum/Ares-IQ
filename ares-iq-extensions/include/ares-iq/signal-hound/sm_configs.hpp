/**
 * @file sm_configs.hpp
 *
 * @brief
 *
 * @date 12/11/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#ifndef ARES_SM_CONFIGS_HPP
#define ARES_SM_CONFIGS_HPP

#include <ares-iq/signal-hound/sm/sm_api.hpp>
#include <pybind11/pybind11.h>

namespace py = pybind11;

/**
 * @struct SMConfigs
 *
 * @brief Configuration parameters for SM series devices.
 */
struct SMConfigs {
    SMConfigs() = default;

    /**
     * .
     * @param[in] kwargs Key-word parameters from Python. Maps to the internal
     * attribute names.
     */
    explicit SMConfigs(const py::kwargs &kwargs);

    /**
     * The SM device type in the SM series.
     */
    SmDeviceType device = smDeviceTypeNotSet;
    /**
     * The serial number.
     */
    int serial = -1;

    /**
     * The host address for connecting to networked devices.
     */
    std::string host = SM_ADDR_ANY;
    /**
     * Device IP address for the networked device.
     */
    std::string device_addr = SM_DEFAULT_ADDR;
    /**
     * Port number for the networked device.
     */
    uint16_t port = SM_DEFAULT_PORT;

    /**
     * The GPS platform model to use.
     */
    SmGPSPlatformModel gps_model = SmGPSPlatformModelStationary;

    /**
     * The downsampling factor. Must be a power of 2.
     */
    uint16_t decimation = 1;

    /**
     * Enable the software filter.
     */
    bool software_filter = false;

    /**
     * The number of samples per a capture.
     */
    uint32_t samples_per_capture = 524288;

    /**
     * Seed for xxHash64 algorithm.
     */
    uint64_t hash_seed = 0;

    /**
     * Retrieve the dictionary representation of the configurations.
     * @return The dictionary representation.
     */
    py::dict as_dict();
};

/**
 * @struct SmNetworkConfig
 * Network configurations for SM devices.
 */
struct SmNetworkConfig {
    /**
     * .
     */
    SmNetworkConfig() = default;

    /**
     * .
     * @param[in] kwargs Key-word parameters from Python. Maps to the internal
     * attribute names.
     */
    explicit SmNetworkConfig(const py::kwargs &kwargs);

    /**
     * The MAC address of the device.
     */
    std::string mac;

    /**
     * The IP address of the networked device.
     */
    std::string ip;

    /**
     * The port of the networked device.
     */
    int port = 0;
};

#endif // ARES_SM_CONFIGS_HPP
