/**
 * @file sm_diagnostics.hpp
 *
 * @brief
 *
 * @date 12/11/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#ifndef ARES_SM_DIAGNOSTICS_HPP
#define ARES_SM_DIAGNOSTICS_HPP

#include <ares-iq/signal-hound/sm/sm_api.hpp>
#include <pybind11/pybind11.h>

namespace py = pybind11;

/**
 * @class SmDiagnostics
 * Wrapper struct for SmDeviceDiagnostics struct.
 *
 * @note The reason why this exists is because pybind11 `def_property_readonly`
 * requires getters. If using C++ API, the values can be fetched directly from
 * the diagnostics member, thus not needing the getters.
 */
struct SmDiagnostics {
    /**
     * .
     */
    SmDiagnostics() = default;

    /**
     * Sm device diagnostic information.
     */
    SmDeviceDiagnostics diagnostics = {};

    /**
     * .
     * @return Device voltage
     */
    [[nodiscard]] float voltage() const;

    /**
     * .
     * @return Input current
     */
    [[nodiscard]] float current_input() const;

    /**
     * .
     * @return OCXO current
     */
    [[nodiscard]] float current_ocxo() const;

    /**
     * .
     * @return FPGA core/internal temp
     */
    [[nodiscard]] float temp_fpga_internal() const;

    /**
     * .
     * @return Temp near FPGA
     */
    [[nodiscard]] float temp_fpga_near() const;

    /**
     * .
     * @return OCXO temperature
     */
    [[nodiscard]] float temp_ocxo() const;

    /**
     * .
     * @return VCO temperature
     */
    [[nodiscard]] float temp_vco() const;

    /**
     * .
     * @return Temperature on RF board LO
     */
    [[nodiscard]] float temp_rf_board_lo() const;

    /**
     * .
     * @return Power supply temperature
     */
    [[nodiscard]] float temp_power_supply() const;

    py::dict as_dict();
};

/**
 * @struct SmSFPDiagnostics
 * Struct for SM200C/SM435C SFP+ port diagnostics
 */
struct SmSFPDiagnostics {
    /**
     * .
     */
    SmSFPDiagnostics() = default;

    /**
     * Reported SFP+ temperature in C.
     */
    float temp;

    /**
     * Reported SFP+ voltage in V.
     */
    float voltage;

    /**
     * Reported transmit power in mW.
     */
    float txPower;

    /**
     * Reported receive power in mW.
     */
    float rxPower;

    /**
     * .
     * @return SFP+ temperature in C.
     */
    [[nodiscard]] float get_temp() const;

    /**
     * .
     * @return SFP+ voltage in V.
     */
    [[nodiscard]] float get_voltage() const;

    /**
     * .
     * @return Transmit power in mW.
     */
    [[nodiscard]] float get_tx_power() const;

    /**
     * .
     * @return Receive power in mW.
     */
    [[nodiscard]] float get_rx_power() const;

    py::dict as_dict();
};

#endif // ARES_SM_DIAGNOSTICS_HPP
