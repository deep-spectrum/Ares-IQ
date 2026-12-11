/**
 * @file sm_diagnostics.cpp
 *
 * @brief
 *
 * @date 12/11/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#include <ares-iq/signal-hound/sm_diagnostics.hpp>
#include <ares/pyutil.hpp>
#include <pybind11/pybind11.h>

float SmDiagnostics::voltage() const { return diagnostics.voltage; }

float SmDiagnostics::current_input() const { return diagnostics.currentInput; }

float SmDiagnostics::current_ocxo() const { return diagnostics.currentOCXO; }

float SmDiagnostics::temp_fpga_internal() const {
    return diagnostics.tempFPGAInternal;
}

float SmDiagnostics::temp_fpga_near() const { return diagnostics.tempFPGANear; }

float SmDiagnostics::temp_ocxo() const { return diagnostics.tempOCXO; }

float SmDiagnostics::temp_vco() const { return diagnostics.tempVCO; }

float SmDiagnostics::temp_rf_board_lo() const {
    return diagnostics.tempRFBoardLO;
}

float SmDiagnostics::temp_power_supply() const {
    return diagnostics.tempPowerSupply;
}

py::dict SmDiagnostics::as_dict() {
    return ares::to_dict(
        [](auto v) { return static_cast<int64_t>(v) == INT64_C(240); },
        py::none(), NV_NO_CHECK(voltage, diagnostics),
        NV_NO_CHECK(currentInput, diagnostics),
        NV_NO_CHECK(currentOCXO, diagnostics),
        NV_NO_CHECK(tempFPGAInternal, diagnostics),
        NV(tempFPGANear, diagnostics), NV(tempOCXO, diagnostics),
        NV(tempVCO, diagnostics), NV_NO_CHECK(tempRFBoardLO, diagnostics),
        NV(tempPowerSupply, diagnostics));
}

float SmSFPDiagnostics::get_temp() const { return temp; }

float SmSFPDiagnostics::get_voltage() const { return voltage; }

float SmSFPDiagnostics::get_tx_power() const { return txPower; }

float SmSFPDiagnostics::get_rx_power() const { return rxPower; }

py::dict SmSFPDiagnostics::as_dict() {
    return ares::to_dict([](auto v) { return static_cast<int64_t>(v) == 0; },
                         py::none(), NV(temp), NV(voltage), NV(txPower),
                         NV(rxPower));
}
