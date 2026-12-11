/**
 * @file sm_configs.cpp
 *
 * @brief
 *
 * @date 12/11/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#include <ares-iq/signal-hound/sm_configs.hpp>
#include <ares/pyutil.hpp>
#include <pybind11/pybind11.h>

SMConfigs::SMConfigs(const py::kwargs &kwargs) {
    ares::from_kwargs(kwargs, SP(device), SP(serial), SP(host), SP(device_addr),
                      SP(port), SP(gps_model), SP(decimation),
                      SP(software_filter), SP(samples_per_capture),
                      SP(hash_seed));
}

py::dict SMConfigs::as_dict() {
    return ares::to_dict(NV(device), NV(serial), NV(host), NV(device_addr),
                         NV(port), NV(gps_model), NV(decimation),
                         NV(software_filter), NV(samples_per_capture),
                         NV(hash_seed));
}

SmNetworkConfig::SmNetworkConfig(const py::kwargs &kwargs) {
    ares::from_kwargs(kwargs, SP(ip), SP(port));
}
