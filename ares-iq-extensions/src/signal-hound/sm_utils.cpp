/**
 * @file sm_utils.cpp
 *
 * @brief
 *
 * @date 12/11/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#include <ares-iq/signal-hound/sm_device.hpp>
#include <ares-iq/signal-hound/sm_utils.hpp>
#include <ares/logging/log.hpp>
#include <ares/pyutil.hpp>

LOG_MODULE_REGISTER(sm_logger);

py::tuple get_device_list(int max_network_devs, bool usb, bool network) {
    std::vector<int> serials(SM_MAX_DEVICES), net_serials(max_network_devs);
    int count = 0, net_count = 0;

    SmStatus status;

    if (usb) {
        status = smGetDeviceList(serials.data(), &count);
        LOG_DBG("Fetched %d serial numbers from `smGetDeviceList`", count);

        if (status != smNoError) {
            throw std::runtime_error(smGetErrorString(status));
        }
    }

    if (network) {
        net_count = max_network_devs;
        status = smNetworkConfigGetDeviceList(net_serials.data(), &net_count);
        LOG_DBG("Fetched %d serial numbers from `smNetworkConfigGetDeviceList`",
                net_count);

        if (status != smNoError) {
            throw std::runtime_error(smGetErrorString(status));
        }
    }

    serials.resize(count);
    net_serials.resize(net_count);

    serials.insert(std::end(serials), std::begin(net_serials),
                   std::end(net_serials));

    return ares::array_to_tuple(serials.data(), serials.size());
}

static SmStatus
sm_series_internal_fetch_networked_attributes(const char *host, const char *ip,
                                              int port, int serial,
                                              SmDeviceType *type) {
    int handle = -1, serial_;
    SmDeviceType type_;
    SmStatus status = smOpenNetworkedDevice(&handle, host, ip, port);

    if (status != smNoError) {
        return status;
    }

    status = smGetDeviceInfo(handle, &type_, &serial_);

    if (status != smNoError) {
        goto close_device;
    }

    if (serial_ == serial) {
        *type = type_;
    } else {
        *type = smDeviceTypeNotSet;
    }

close_device:
    smCloseDevice(handle);

    return status;
}

static SmStatus
sm_series_internal_get_networked_device_list2(int *serials, SmDeviceType *types,
                                              int *count, const char *host) {
    assert(serials != nullptr);
    assert(types != nullptr);
    assert(count != nullptr);

    SmStatus status = smNetworkConfigGetDeviceList(serials, count);
    LOG_DBG("Fetched %d serial numbers from `smNetworkConfigGetDeviceList`",
            *count);

    if (status != smNoError) {
        return status;
    }

    for (size_t i = 0; i < *count && status == smNoError; i++) {
        int handle = -1;
        char ip[32];
        int port;

        status = smNetworkConfigOpenDevice(&handle, serials[i]);

        if (status != smNoError) {
            return status;
        }

        status = smNetworkConfigGetIP(handle, ip);
        if (status != smNoError) {
            goto close_config_device;
        }

        status = smNetworkConfigGetPort(handle, &port);

    close_config_device:
        (void)smNetworkConfigCloseDevice(handle);
        if (status != smNoError) {
            continue;
        }

        status = sm_series_internal_fetch_networked_attributes(
            host, ip, port, serials[i], &types[i]);
    }

    return status;
}

py::tuple get_device_list2(int max_network_devs, bool usb, bool network,
                           const std::string &host) {
    std::vector<int> serials(SM_MAX_DEVICES), net_serials(max_network_devs);
    std::vector<SmDeviceType> types(SM_MAX_DEVICES),
        net_types(max_network_devs);
    std::vector<SMDevice> devs;
    int count = 0, net_count = 0;
    SmStatus status;

    if (usb) {
        status = smGetDeviceList2(serials.data(), types.data(), &count);
        LOG_DBG("Fetched %d serial numbers from `smGetDeviceList2`", count);

        if (status != smNoError) {
            throw std::runtime_error(smGetErrorString(status));
        }
    }

    if (network) {
        net_count = max_network_devs;
        status = sm_series_internal_get_networked_device_list2(
            net_serials.data(), net_types.data(), &net_count, host.c_str());

        if (status != smNoError) {
            throw std::runtime_error(smGetErrorString(status));
        }
    }

    for (size_t i = 0; i < count; i++) {
        SMDevice dev;
        dev.serial = serials[i];
        dev.type = types[i];
        devs.emplace_back(dev);
    }

    for (size_t i = 0; i < net_count; i++) {
        SMDevice dev;
        dev.serial = net_serials[i];
        dev.type = net_types[i];
        devs.emplace_back(dev);
    }

    return ares::array_to_tuple(devs.data(), devs.size());
}

static SmStatus
sm_series_internal_retrieve_network_configs(int handle,
                                            SmNetworkConfig &config) {
    char mac[32], ip[32];
    int port;

    SmStatus status = smNetworkConfigGetMAC(handle, mac);
    if (status != smNoError) {
        LOG_ERR("smNetworkConfigGetMAC() failed");
        return status;
    }

    status = smNetworkConfigGetIP(handle, ip);
    if (status != smNoError) {
        LOG_ERR("smNetworkConfigGetIP() failed");
        return status;
    }

    status = smNetworkConfigGetPort(handle, &port);
    if (status != smNoError) {
        LOG_ERR("smNetworkConfigGetPort() failed");
        return status;
    }

    config.mac = mac;
    config.ip = ip;
    config.port = port;

    return status;
}

SmNetworkConfig retrieve_networked_configurations(int serial) {
    int handle;
    SmNetworkConfig config;

    SmStatus status = smNetworkConfigOpenDevice(&handle, serial);

    if (status != smNoError) {
        LOG_ERR("Failed to open device");
        throw std::runtime_error(smGetErrorString(status));
    }

    status = sm_series_internal_retrieve_network_configs(handle, config);
    (void)smNetworkConfigCloseDevice(handle);

    if (status != smNoError) {
        throw std::runtime_error(smGetErrorString(status));
    }

    return config;
}

static SmStatus sm_series_internal_network_device_config(
    int handle, const SmNetworkConfig &config, bool nvm) {
    SmBool _nvm = nvm ? smTrue : smFalse;
    SmStatus status = smNetworkConfigSetIP(handle, config.ip.c_str(), _nvm);
    if (status != smNoError) {
        LOG_ERR("smNetworkConfigSetIP() failed");
        return status;
    }

    status = smNetworkConfigSetPort(handle, config.port, _nvm);
    if (status != smNoError) {
        LOG_ERR("smNetworkConfigSetPort failed");
    }

    return status;
}

void configure_networked_device(int serial, const SmNetworkConfig &config,
                                bool non_volatile) {
    int handle;

    SmStatus status = smNetworkConfigOpenDevice(&handle, serial);
    if (status != smNoError) {
        LOG_ERR("smNetworkConfigOpenDevice");
        throw std::runtime_error(smGetErrorString(status));
    }

    status =
        sm_series_internal_network_device_config(handle, config, non_volatile);
    (void)smNetworkConfigCloseDevice(handle);

    if (status != smNoError) {
        throw std::runtime_error(smGetErrorString(status));
    }
}

void broadcast_network_config(const SmNetworkConfig &config,
                              const std::string &host, bool non_volatile) {
    SmBool nvm = (non_volatile) ? smTrue : smFalse;

    LOG_DBG("Broadcasting the following settings on host address %s: <ip "
            "address: %s> <port: %d>",
            host.c_str(), config.ip.c_str(), config.port);
    SmStatus status =
        smBroadcastNetworkConfig(host.c_str(), config.ip.c_str(),
                                 static_cast<uint16_t>(config.port), nvm);
    if (status != smNoError) {
        LOG_ERR("smBroadcastNetworkConfig() failed");
        throw std::runtime_error(smGetErrorString(status));
    }
}
