/**
 * @file sm_device.cpp
 *
 * @brief
 *
 * @date 12/11/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#include <ares-iq/signal-hound/sm_device.hpp>

int SMDevice::getSerial() const { return serial; }

SmDeviceType SMDevice::getType() const { return type; }
