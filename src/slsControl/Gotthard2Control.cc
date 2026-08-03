/*
 *
 * Author: <andrea.parenti@xfel.eu>
 *
 * Created on Januar 12, 2021, 11:40 AM
 *
 * Copyright (c) European XFEL GmbH Schenefeld. All rights reserved.
 */

#ifdef SLS_SIMULATION
#include "../slsDetectorsSimulation/sls_simulation_defs.h"
#endif

#include "Gotthard2Control.hh"

USING_KARABO_NAMESPACES

namespace karabo {
    static const std::vector<unsigned int> HIGH_VOLTAGE_DEFAULT = {0u};

    KARABO_REGISTER_FOR_CONFIGURATION(Device, SlsControl, Gotthard2Control)

    Gotthard2Control::Gotthard2Control(const Hash& config) : SlsControl(config) {
        KARABO_SLOT(enableCurrentSource);
        KARABO_SLOT(disableCurrentSource);
        KARABO_SLOT(mlvdsReset);

#ifdef SLS_SIMULATION
        m_detectorType = slsDetectorDefs::detectorType::GOTTHARD2;
#endif
    }

    void Gotthard2Control::expectedParameters(Schema& expected) {
        OVERWRITE_ELEMENT(expected)
              .key("settings")
              .setNewDefaultValue("dynamicgain")
              .setNewOptions({"dynamicgain", "fixgain1", "fixgain2"})
              .commit();

        OVERWRITE_ELEMENT(expected)
              .key("highVoltage")
              .setNewDescription(
                    "High voltage to the sensor. "
                    "Options: 0|90|110|120|150|180|200 V.")
              .setNewDefaultValue(HIGH_VOLTAGE_DEFAULT)
              .commit();

        OVERWRITE_ELEMENT(expected)
              .key("exposureTime")
              .setNewDisplayedName("Additional Exposure Time")
              .setNewDescription(
                    "The additional exposure time. Setting it to 0, will result in "
                    "an effective exposure time of ~110 ns.")
              .setNewDefaultValue(0.)
              .commit();

        OVERWRITE_ELEMENT(expected)
              .key("exposurePeriod")
              .setNewDisplayedName("Additional Exposure Period")
              .setNewDescription(
                    "The additional period between frames. Setting it to 0, will "
                    "result in an effective frame period of 222 ns.")
              .setNewDefaultValue(0.)
              .commit();

        const std::vector<std::string> timingOptions = {"auto", "trigger"};
        OVERWRITE_ELEMENT(expected).key("timing").setNewOptions(timingOptions).commit();

        std::vector<std::string> timingSourceOptions = {"internal", "external"};
        STRING_ELEMENT(expected)
              .key("timingSource")
              .alias("timingsource")
              .tags("sls")
              .displayedName("Timing Source")
              .description(
                    "The timing source. Internal is crystal and "
                    "external is system timing.")
              .assignmentOptional()
              .defaultValue("external")
              .options(timingSourceOptions)
              .reconfigurable()
              .allowedStates(State::ON)
              .commit();

        const std::vector<std::string> burstModeOptions = {"burst_internal", "cw_external"};
        STRING_ELEMENT(expected)
              .key("burstMode")
              .alias("burstmode")
              .tags("sls")
              .displayedName("Burst Mode")
              .assignmentOptional()
              .defaultValue("burst_internal")
              .options(burstModeOptions)
              .reconfigurable()
              .allowedStates(State::ON)
              .commit();

        FLOAT_ELEMENT(expected)
              .key("burstPeriod")
              .alias("burstperiod")
              .tags("sls")
              .displayedName("Burst Period")
              .description(
                    "Period between 2 bursts. Only in burst mode and "
                    "auto timing mode.")
              .assignmentOptional()
              .defaultValue(0.)
              .minInc(0.)
              .unit(Unit::SECOND)
              .reconfigurable()
              .allowedStates(State::ON)
              .commit();

        OVERWRITE_ELEMENT(expected).key("numberOfFrames").setNewDefaultValue(2720).commit();

        INT64_ELEMENT(expected)
              .key("numberOfBursts")
              .alias("bursts")
              .tags("sls")
              .displayedName("Number of Bursts")
              .description(
                    "Number of bursts per aquisition. Only in auto "
                    "timing mode and burst mode.")
              .assignmentOptional()
              .defaultValue(1)
              .minInc(1)
              .reconfigurable()
              .allowedStates(State::ON)
              .commit();

        STRING_ELEMENT(expected)
              .key("badChannels")
              .alias("badchannels")
              .tags("sls")
              .displayedName("Bad Channels")
              .description(
                    "Sets the bad channels (from file of bad channel numbers) to be "
                    "masked out. Use 'none' or '0' to unset all the bad channels.")
              .assignmentOptional()
              .defaultValue("0")
              .reconfigurable()
              .allowedStates(State::ON)
              .commit();

        BOOL_ELEMENT(expected)
              .key("singlePhoton")
              .displayedName("Optimize for Single-Photon")
              .description(
                    "Optimize the detector for single-photon operation; this will "
                    "increase the amplification of the CDS stage, and change the Vref of the analog "
                    "storage cells to make better use of the range of the ADC where it is most "
                    "linear.")
              .assignmentOptional()
              .defaultValue(false)
              .reconfigurable()
              .allowedStates(State::ON)
              .commit();

        const std::vector<std::string> acquisitionRateOptions = {"1.1", "2.25", "4.5"};
        STRING_ELEMENT(expected)
              .key("acquisitionRate")
              .displayedName("Acquisition Rate")
              .description(
                    "Switch between the 4.5 MHz operation mode (default), and a slower "
                    "sampling and readout rate that allows operation at 1.1 MHz.")
              .assignmentOptional()
              .defaultValue("4.5")
              .options(acquisitionRateOptions)
              .unit(Unit::HERTZ)
              .metricPrefix(MetricPrefix::MEGA)
              .reconfigurable()
              .allowedStates(State::ON)
              .commit();

        // 7.2.2024: Changed to read-only as it must always be `true`.
        // The property is still needed as validated by the calibration code.
        BOOL_ELEMENT(expected)
              .key("reverseSlaveReadOutMode")
              .displayedName("Reverse Slave Read-Out Mode")
              .description("Reverse the readout order for the slave module.")
              .readOnly()
              .defaultValue(true)
              .commit();

        VECTOR_INT32_ELEMENT(expected)
              .key("tempFpga")
              .displayedName("FPGA Temperature")
              .unit(Unit::DEGREE_CELSIUS)
              .readOnly()
              .commit();

        BOOL_ELEMENT(expected)
              .key("currentSourceEnabled")
              .displayedName("Current Source Enabled")
              .readOnly()
              .expertAccess()
              .defaultValue(false)
              .commit();

        SLOT_ELEMENT(expected)
              .key("enableCurrentSource")
              .displayedName("Enable Current Source")
              .expertAccess()
              .allowedStates(State::ON)
              .commit();

        SLOT_ELEMENT(expected)
              .key("disableCurrentSource")
              .displayedName("Disable Current Source")
              .expertAccess()
              .allowedStates(State::ON)
              .commit();

        NODE_ELEMENT(expected).key("mlvdsStatus").displayedName("MLVDS Status").expertAccess().commit();

        VECTOR_UINT8_ELEMENT(expected)
              .key("mlvdsStatus.crcErrorCounter")
              .displayedName("CRC Error Counter")
              .description("Current status of the P_O_CRC_ERR_CNT signal.")
              .readOnly()
              .expertAccess()
              .defaultValue({})
              .commit();

        VECTOR_BOOL_ELEMENT(expected)
              .key("mlvdsStatus.crcError")
              .displayedName("CRC Error")
              .description("Current status of the P_O_CRC_ERROR signal.")
              .readOnly()
              .expertAccess()
              .defaultValue({})
              .commit();

        VECTOR_BOOL_ELEMENT(expected)
              .key("mlvdsStatus.mts")
              .displayedName("MLVDS Timing Synch (MTS)")
              .description("Current status of the P_O_TIMING_SYNCH signal.")
              .readOnly()
              .expertAccess()
              .defaultValue({})
              .commit();

        SLOT_ELEMENT(expected)
              .key("mlvdsReset")
              .displayedName("MLVDS Core Synchronous Reset")
              .description("Activate the MLVDS core synchronous reset for 10 ms.")
              .expertAccess()
              .allowedStates(State::ON)
              .commit();
    }

    void Gotthard2Control::enableCurrentSource() {
        const slsDetectorDefs::currentSrcParameters par(true);
        if (m_SLS && !m_SLS->empty()) {
            m_SLS->setCurrentSource(par, m_positions); // Enable current source
            this->set("currentSourceEnabled", true);
        }
    }

    void Gotthard2Control::disableCurrentSource() {
        const slsDetectorDefs::currentSrcParameters par;
        if (m_SLS && !m_SLS->empty()) {
            m_SLS->setCurrentSource(par, m_positions); // Disable current source
            this->set("currentSourceEnabled", false);
        }
    }

    void Gotthard2Control::mlvdsReset() {
        // Activate MLVDS core synchronous reset for 10 ms
        const unsigned int value = 1 << 31;
        m_SLS->writeRegister(0x40, value, false, m_positions);

        std::this_thread::sleep_for(std::chrono::milliseconds(10));

        // Release reset
        m_SLS->writeRegister(0x40, 0x00, false, m_positions);
    }

    void Gotthard2Control::powerOn() {
        this->disableCurrentSource();
    }

    void Gotthard2Control::powerOff() {
        if (m_SLS && !m_SLS->empty()) {
            m_SLS->setHighVoltage(0, m_positions); // HV off
        }
    }

    void Gotthard2Control::configureDetectorSpecific(const karabo::data::Hash& configHash) {
        if (configHash.has("singlePhoton")) {
            const bool& singlePhoton = configHash.get<bool>("singlePhoton");
            if (singlePhoton) {
                // Change to 'single photon' settings
                this->sendConfiguration("cdsgain", "1"); // increase the CDS gain
                this->sendConfiguration("filterresistor", "2");
            } else {                                     // Restore default conditions
                this->sendConfiguration("cdsgain", "0"); // lower the CDS gain
                this->sendConfiguration("filterresistor", "0");
            }
        }

        if (configHash.has("acquisitionRate")) {
            const std::string& acquisitionRate = configHash.get<std::string>("acquisitionRate");
            if (acquisitionRate == "1.1") { // Change the frame rate to 1.1 MHz
                // Reduce by a factor 4 the running clock
                this->sendConfiguration("clkdiv", "2 20");
                this->sendConfiguration("clkdiv", "3 40");
                this->sendConfiguration("clkdiv", "4 20");
                // Reduce the data output sampling
                this->sendConfiguration("reg", "0x120 0x00000000");
                this->sendConfiguration("clkdiv", "0 16");
                this->sendConfiguration("clkdiv", "1 16");
                this->sendConfiguration("clkphase", "1 270 deg");

            } else if (acquisitionRate == "2.25") { // 2.25 MHz
                // Reduce by a factor 2 the running clock
                this->sendConfiguration("clkdiv", "2 10");
                this->sendConfiguration("clkdiv", "3 20");
                this->sendConfiguration("clkdiv", "4 10");
                // Reduce the data output sampling
                this->sendConfiguration("reg", "0x120 0x00000000");
                this->sendConfiguration("clkdiv", "0 16");
                this->sendConfiguration("clkdiv", "1 16");
                this->sendConfiguration("clkphase", "1 240 deg");

            } else { // Restore the 4.5 MHz default
                // Increase the running clock settings
                this->sendConfiguration("clkdiv", "2 5");
                this->sendConfiguration("clkdiv", "3 10");
                this->sendConfiguration("clkdiv", "4 5");
                // Restore the readout clock speed
                this->sendConfiguration("readoutspeed", "108");
            }
        }

        if (configHash.has("reverseSlaveReadOutMode")) {
            const bool& reverseSlaveReadOutMode = configHash.get<bool>("reverseSlaveReadOutMode");
            std::stringstream ss;
            if (reverseSlaveReadOutMode) {
                for (size_t i = 1; i < m_numberOfModules; ++i) {
                    // 1. Module 0 is the master by default
                    // 2. Reverse slave read-out mode is the default
                    ss.str(std::string());
                    ss << i << ":clearbit";
                    this->sendConfiguration(ss.str(), "0x20 20");
                }
            } else {
                for (size_t i = 1; i < m_numberOfModules; ++i) {
                    ss.str(std::string());
                    ss << i << ":setbit";
                    this->sendConfiguration(ss.str(), "0x20 20");
                }
            }
        }
    }

    void Gotthard2Control::pollDetectorSpecific(karabo::data::Hash& h) {
        const std::vector<int> tempFpga =
              m_SLS->getTemperature(slsDetectorDefs::dacIndex::TEMPERATURE_FPGA, m_positions);
        h.set("tempFpga", tempFpga);

        const std::vector<unsigned int> mlvdsStatus = m_SLS->readRegister(0x40, m_positions);
        std::vector<unsigned char> crcErrorCounter(mlvdsStatus.size(), 0);
        std::vector<bool> crcError(mlvdsStatus.size(), false);
        std::vector<bool> mts(mlvdsStatus.size(), false);

        for (unsigned int idx = 0; idx < mlvdsStatus.size(); ++idx) {
            const unsigned int& status = mlvdsStatus[idx];
            crcErrorCounter[idx] = status & 0xFF; // Bits 0-7
            crcError[idx] = (status >> 8) & 0x1;  // Bit 8
            mts[idx] = (status >> 9) & 0x1;       // Bit 9
        }

        h.set("mlvdsStatus.crcErrorCounter", crcErrorCounter);
        h.set("mlvdsStatus.crcError", crcError);
        h.set("mlvdsStatus.mts", mts);
    }

} /* namespace karabo */
