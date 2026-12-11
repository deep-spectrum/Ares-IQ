/**
 * @file sm_utils.hpp
 *
 * @brief
 *
 * @date 12/11/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#ifndef ARES_SM_UTILS_HPP
#define ARES_SM_UTILS_HPP

#include <ares-iq/signal-hound/sm/sm_api.hpp>
#include <ares-iq/signal-hound/sm_configs.hpp>
#include <pybind11/pybind11.h>
#include <string>

namespace py = pybind11;

/**
 * Retrieve a list of SM device serial numbers.
 * @return SM device serial numbers.
 */
py::tuple get_device_list(int max_network_devs, bool usb, bool network);

/**
 * Retrieves a list of SM device serial numbers and types.
 * @return SM device serial numbers and device types.
 */
py::tuple get_device_list2(int max_network_devs, bool usb, bool network,
                           const std::string &host = SM_ADDR_ANY);

/**
 * Retrieve the network configurations for an sm device.
 * @param serial The serial number of the sm device.
 * @return The current network configurations of the SM device.
 */
SmNetworkConfig retrieve_networked_configurations(int serial);

/**
 * Configure the network-capable sm device.
 * @param serial The serial number of the sm device
 * @param config The network configuration of the sm device
 * @param non_volatile Make network configuration persist over power cycles
 */
void configure_networked_device(int serial, const SmNetworkConfig &config,
                                bool non_volatile = false);

/**
 * Broadcast a network configuration to each SM device on the network.
 * @param config The configuration to broadcast
 * @param host The host address to broadcast the configuration on
 * @param non_volatile Make the configuration persist over power cycles
 */
void broadcast_network_config(const SmNetworkConfig &config,
                              const std::string &host = SM_ADDR_ANY,
                              bool non_volatile = false);

#endif // ARES_SM_UTILS_HPP
