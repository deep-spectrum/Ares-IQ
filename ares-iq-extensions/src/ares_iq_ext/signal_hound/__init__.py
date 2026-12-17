from __future__ import annotations
import ctypes.util

if not ctypes.util.find_library('usb-1.0'):
    raise OSError('Missing libusb-1.0-0. Please run `sudo apt install libusb-1.0-0`')

from ._sh_sm_series import SmDeviceType, \
    SmGpsPlatformModel, \
    SmGPSState, \
    _SmConfigs, \
    _SmDevice, \
    _SmDiagnostics, \
    _SmSFPDiagnostics, \
    _SmNetworkConfig, \
    _SmGpsInfo, \
    _SM, \
    register_logger_callbacks, \
    set_logging_level, \
    get_logging_level, \
    sm_api_version, \
    get_device_list, \
    get_device_list2, \
    retrieve_networked_configurations, \
    configure_networked_device, \
    broadcast_network_config, \
    HOST_ADDR_ANY, \
    DEFAULT_DEV_ADDR, \
    DEFAULT_PORT, \
    SM_MAX_IQ_DECIMATION, \
    SM_MAX_REF_LEVEL, \
    _SmException

from ._sh_sm_series import LOGGER_NAME as SM_LOGGER_NAME

__all__ = [
    # Enums
    "SmDeviceType",
    "SmGpsPlatformModel",
    "SmGPSState",

    # Classes
    "_SmConfigs",
    "_SmDevice",
    "_SmDiagnostics",
    "_SmSFPDiagnostics",
    "_SmNetworkConfig",
    "_SmGpsInfo",
    "_SM",

    # Exceptions
    "_SmException",

    # Functions
    "register_logger_callbacks",
    "set_logging_level",
    "get_logging_level",
    "sm_api_version",
    "get_device_list",
    "get_device_list2",
    "retrieve_networked_configurations",
    "configure_networked_device",
    "broadcast_network_config",

    # Attributes
    "HOST_ADDR_ANY",
    "DEFAULT_DEV_ADDR",
    "DEFAULT_PORT",
    "SM_LOGGER_NAME",
    "SM_MAX_IQ_DECIMATION",
    "SM_MAX_REF_LEVEL",
]
