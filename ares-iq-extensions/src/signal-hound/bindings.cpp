/**
 * @file bindings.cpp
 *
 * @brief
 *
 * @date 12/11/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

// ReSharper disable CppUnusedIncludeDirective
//#include <ares-iq/signal-hound/sm.hpp>
#include <ares-iq/signal-hound/sm_device.hpp>
#include <ares-iq/signal-hound/sm_exceptions.hpp>
#include <ares-iq/signal-hound/sm_logging.hpp>
#include <ares-iq/signal-hound/sm_utils.hpp>
#include <ares/logging/log.hpp>
#include <pybind11/functional.h>
#include <pybind11/native_enum.h>
#include <pybind11/numpy.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/warnings.h>

LOG_MODULE_REGISTER(sm_logger);

PYBIND11_MODULE(_sh_sm_series, m, py::mod_gil_not_used()) {
    py::native_enum<SmDeviceType>(m, "SmDeviceType", "enum.IntEnum")
        .value("SM200A", smDeviceTypeSM200A)
        .value("SM200B", smDeviceTypeSM200B)
        .value("SM200C", smDeviceTypeSM200C)
        .value("SM435B", smDeviceTypeSM435B)
        .value("SM435C", smDeviceTypeSM435C)
        .value("NOTSET", smDeviceTypeNotSet)
        .export_values()
        .finalize();

    py::native_enum<SmGPSPlatformModel>(m, "SmGpsPlatformModel", "enum.IntEnum")
        .value("PORTABLE", SmGPSPlatformModelPortable)
        .value("STATIONARY", SmGPSPlatformModelStationary)
        .value("PEDESTRIAN", SmGPSPlatformModelPedestrian)
        .value("AUTOMOTIVE", SmGPSPlatformModelAutomotive)
        .value("AT_SEA", SmGPSPlatformModelAtSea)
        .value("AIRBORNE_1G", SmGPSPlatformModelAirborne_1g)
        .value("AIRBORNE_2G", SmGPSPlatformModelAirborne_2g)
        .export_values()
        .finalize();

    py::native_enum<SmGPSState>(m, "SmGPSState", "enum.IntEnum")
        .value("NOT_PRESENT", smGPSStateNotPresent)
        .value("LOCKED", smGPSStateLocked)
        .value("DISCIPLINED", smGPSStateDisciplined)
        .export_values()
        .finalize();

    py::class_<SMConfigs>(m, "_SmConfigs", "SM device configs")
        .def(py::init<const py::kwargs &>())
        .def_readwrite("device", &SMConfigs::device, "The device type")
        .def_readwrite("serial", &SMConfigs::serial, "The device serial number")
        .def_readwrite("host", &SMConfigs::host,
                       "Host interface IP on which the networked device is "
                       "connected, provided as a string. Can be “0.0.0.0”. An "
                       "example parameter is “192.168.2.2”.")
        .def_readwrite("device_addr", &SMConfigs::device_addr,
                       "Target device IP provided as a string. If more than "
                       "one device with this IP is connected to the host "
                       "interface, the behavior is undefined.")
        .def_readwrite("port", &SMConfigs::port, "Target device port")
        .def_readwrite("gps_model", &SMConfigs::gps_model,
                       "The GPS model to use")
        .def_readwrite("decimation", &SMConfigs::decimation,
                       "The downsampling factor")
        .def_readwrite("software_filter", &SMConfigs::software_filter,
                       "Use software filtering")
        .def_readwrite("samples_per_capture", &SMConfigs::samples_per_capture,
                       "The number of samples to collect per a capture")
        .def("as_dict", &SMConfigs::as_dict, "Convert struct to dictionary");

    py::class_<SMDevice>(m, "_SmDevice",
                         "SM device metadata from device discovery")
        .def(py::init<>())
        .def_property_readonly("serial", &SMDevice::getSerial, "Serial number")
        .def_property_readonly("type", &SMDevice::getType, "Device type");

    // py::class_<SmDiagnostics>(m, "SmDiagnostics",
    //                           "Diagnostic information from the SM device")
    //     .def(py::init<>())
    //     .def_property_readonly("voltage", &SmDiagnostics::voltage,
    //                            "Device voltage")
    //     .def_property_readonly("current_input",
    //     &SmDiagnostics::current_input,
    //                            "Input current")
    //     .def_property_readonly("current_ocxo", &SmDiagnostics::current_ocxo,
    //                            "OCXO current")
    //     .def_property_readonly("temp_fpga_internal",
    //                            &SmDiagnostics::temp_fpga_internal,
    //                            "FPGA core/internal temp")
    //     .def_property_readonly("temp_fpga_near",
    //     &SmDiagnostics::temp_fpga_near,
    //                            "Temp near FPGA")
    //     .def_property_readonly("temp_ocxo", &SmDiagnostics::temp_ocxo,
    //                            "OCXO temperature")
    //     .def_property_readonly("temp_vco", &SmDiagnostics::temp_vco,
    //                            "VCO temperature")
    //     .def_property_readonly("temp_rf_board_lo",
    //                            &SmDiagnostics::temp_rf_board_lo,
    //                            "Temperature on RF board LO")
    //     .def_property_readonly("temp_power_supply",
    //                            &SmDiagnostics::temp_power_supply,
    //                            "Power supply temperature")
    //     .def("as_dict", &SmDiagnostics::as_dict,
    //          "Retrieve diagnostics as a dictionary");
    //
    // py::class_<SmSFPDiagnostics>(
    //     m, "_SmSFPDiagnostics",
    //     "Diagnostic information of the SFP+ port from the SM device")
    //     .def(py::init<>())
    //     .def_property_readonly("temp", &SmSFPDiagnostics::get_temp,
    //                            "SFP+ temperature in C")
    //     .def_property_readonly("voltage", &SmSFPDiagnostics::get_voltage,
    //                            "SFP+ voltage in V")
    //     .def_property_readonly("tx_power", &SmSFPDiagnostics::get_tx_power,
    //                            "Transmit power in mW")
    //     .def_property_readonly("rx_power", &SmSFPDiagnostics::get_rx_power,
    //                            "Receive power in mW")
    //     .def("as_dict", &SmSFPDiagnostics::as_dict,
    //          "Retrieve SFP diagnostics as a dictionary");

    py::class_<SmNetworkConfig>(m, "_SmNetworkConfig",
                                "Network configuration for/from the SM device")
        .def(py::init<const py::kwargs &>())
        .def_readonly("mac", &SmNetworkConfig::mac,
                      "The MAC address of the device")
        .def_readwrite("ipaddr", &SmNetworkConfig::ip,
                       "The IP address of the SM device")
        .def_readwrite("port", &SmNetworkConfig::port,
                       "The port of the SM device");

    // py::class_<SmGpsInfo>(m, "_SmGpsInfo", "GPS information from SM device")
    //     .def(py::init<>())
    //     .def_readonly(
    //         "sec_since_epoch", &SmGpsInfo::sec_since_epoch,
    //         "Number of seconds since epoch as reported by the GPS NMEA "
    //         "sentences. Last reported value by the GPS. If the GPS is not "
    //         "locked, this value will be set to zero.")
    //     .def_readonly("latitude", &SmGpsInfo::latitude,
    //                   "Latitude in decimal degrees. If the GPS is not "
    //                   "locked, this value will be set to zero.")
    //     .def_readonly("longitude", &SmGpsInfo::longitude,
    //                   "Longitude in decimal degrees. If the GPS is "
    //                   "not locked, this value will be set to zero.")
    //     .def_readonly("altitude", &SmGpsInfo::altitude,
    //                   "Altitude in meters. If the GPS is not locked, "
    //                   "this value will be set to zero.")
    //     .def_readonly(
    //         "updated", &SmGpsInfo::updated,
    //         "True if the NMEA data has been updated since the last user
    //         call.");
    //
    // PYBIND11_NUMPY_DTYPE(SmGpsInfo, sec_since_epoch, latitude, longitude,
    //                      altitude);
    //
    // py::class_<SM>(m, "_SM", "SM series device instance")
    //     .def(py::init<const SMConfigs &>())
    //     .def("capture_iq", &SM::capture_iq, "Capture IQ data")
    //     .def("firmware_version", &SM::firmware_version,
    //          "Retrieve the device firmware info")
    //     .def("diagnostic_info", &SM::diagnostic_info,
    //          "Retrieve device diagnostic information")
    //     .def("gps_sync", &SM::gps_sync, "Open and acquire a GPS lock")
    //     .def("network_speed_test", &SM::network_speed_test,
    //          "Test the speed of the network")
    //     .def("network_diagnostic_info", &SM::network_diagnostic_info,
    //          "Retrieve the diagnostic information for the SFP+ port")
    //     .def("open", &SM::open, "Open SM device")
    //     .def("close", &SM::close, "Close SM device")
    //     .def("stream_iq", &SM::stream_iq_data, "Stream IQ data to a file")
    //     .def("get_configs", &SM::get_configs, "Retrieve SM configurations")
    //     .def("get_gps_info", &SM::get_gps_info, py::arg("refresh"),
    //          "Retrieve current GPS info")
    //     .def("enable_gps_timestamping", &SM::enable_gps_timestamping,
    //          py::arg("enable"), py::arg("wait_disciplined"),
    //          py::arg("lock_timeout"), "Enable/Disable GPS timestamping")
    //     .def("abort_measurement", &SM::abort_measurements,
    //          "Stop SM measurements and transition the device back into IDLE "
    //          "mode")
    //     .def("register_log_callbacks", &SM::register_logger_callbacks,
    //          py::arg("dbg"), py::arg("info"), py::arg("warning"),
    //          py::arg("error"), py::arg("critical"), py::arg("get_level"),
    //          py::arg("set_level"))
    //     .def("set_log_level", &SM::set_logging_level, py::arg("level"))
    //     .def("get_log_level", &SM::get_log_level)
    //     .def("get_gps_module_info", &SM::get_gps_module_info)
    //     .def("get_reference_level", &SM::reference_level);

    m.def("sm_api_version", smGetAPIVersion, "Retrieve the SM API version");
    m.def("get_device_list", get_device_list,
          "Retrieve a list of connected SM series devices");
    m.def("get_device_list2", get_device_list2, py::arg("max_network_devices"),
          py::arg("usb"), py::arg("network"), py::arg("host") = SM200_ADDR_ANY,
          "Retrieve a list of connected SM series devices with device types");
    m.def("retrieve_networked_configurations",
          &retrieve_networked_configurations,
          "Retrieve network configurations from a certain SM device");
    m.def("configure_networked_device", &configure_networked_device,
          py::arg("serial"), py::arg("config"), py::arg("non_volatile") = false,
          "Configure the network settings for a certain SM device");
    m.def("broadcast_network_config", &broadcast_network_config,
          py::arg("config"), py::arg("hostaddr") = SM_ADDR_ANY,
          py::arg("non_volatile") = false,
          "Broadcast the network settings for SM devices on a certain host "
          "address");

    m.attr("HOST_ADDR_ANY") = SM_ADDR_ANY;
    m.attr("DEFAULT_DEV_ADDR") = SM_DEFAULT_ADDR;
    m.attr("DEFAULT_PORT") = SM_DEFAULT_PORT;
    m.attr("LOGGER_NAME") = LOG_MODULE_NAME;
    m.attr("SM_MAX_IQ_DECIMATION") = SM_MAX_IQ_DECIMATION;
    m.attr("SM_MAX_REF_LEVEL") = SM_MAX_REF_LEVEL;

    py::register_exception<SmException>(m, "_SmException");

    py::register_local_exception_translator([](std::exception_ptr p) {
        try {
            if (p) {
                std::rethrow_exception(p);
            }
        } catch (const TimeoutError &e) {
            py::set_error(PyExc_TimeoutError, e.what());
        }
    });
}
