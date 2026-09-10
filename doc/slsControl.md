# How to Control an SLS detector

`SlsControl` is the base class to control one of
[PSI's detectors](https://www.psi.ch/en/detectors/projects).
Jungfrau and Gotthard-II are currently supported in Karabo.
You can set parameters, start and stop an acquisition.

The data receiver must be also running. It can be for example the
slsReceiver provided with the slsDetectorPackage, or an SlsReceiver
Karabo device.


## Mandatory Parameters

The mandatory parameters are described in the
[control device setup](setup.md#control-device-setup) section.


## Optional Parameters

The `SlsControl` class has several optional parameters; please be aware that:

* simple (i.e. `scalar`) reconfigurable parameters tagged as `sls` are sent 
  to all the modules;
* vector reconfigurable parameters tagged as `sls` must have zero, one, or as
  many elements as the number of modules. If the vector has only one element, 
  this value will be sent to all modules;


# How to Create a Control Device Based on `SlsControl`

If a detector is not covered by an already existing `SlsControl`-derived
class, it can easily added to the `slsControl` package.
You have to create the source and header files (see
[MyControl.hh File](#the-header-file) and
[MyControl.cc File](#the-source-file) sections)
and add them to the `src/CMakeLists.txt` file.

Do not forget to "git add" the new files.


## Expected Parameters

There are already several common detector parameters defined in the
base class (SlsControl). Check the SlsControl::expectedParameter()
function to see what they are.

In case you need to set more parameters, they must have the "sls" tag.
The alias has to contain the parameter name, as can be found in the
description of the
[command line interface](https://slsdetectorgroup.github.io/slsDetectorPackage/10.0.0/commandline.html).

Any Karabo type is allowed, also VECTOR types.


## The Header File

This is the minimal `MyControl.hh`:

```c++
#ifndef KARABO_MYCONTROL_HH
#define KARABO_MYCONTROL_HH


#include <karabo/karabo.hpp>

#include "../common/version.hh" // provides SLSDETECTORS_PACKAGE_VERSION
#include "SlsControl.hh"

/**
 * The main Karabo namespace
 */
namespace karabo {

    class MyControl : public karabo::SlsControl {
    public:

        KARABO_CLASSINFO(MyControl, "MyControl", PACKAGE_VERSION)

        explicit MyControl(const karabo::util::Hash& config);

        static void expectedParameters(karabo::util::Schema& expected);

    private:

        // Optional. Send the commands needed to power-up and initialize
        // the detector.
        void powerOn() override;

        // Optional. Send the commands needed to power-off the detector.
        void powerOff() override;

        // Optional. Place here the code needed to regularly poll detector
        // parameters, e.g. temperatures, and set them in the input Hash.
        void pollDetectorSpecific(karabo::util::Hash& h) override;

        // Optional. Place here the code needed to execute detector specific
        // actions, when a reconfiguration is received.
        void configureDetectorSpecific(const karabo::util::Hash& configHash) override;

    };

} /* namespace karabo */

#endif /* KARABO_MYCONTROL_HH */
```

You probably don't need anything more than that.


## The Source File

An example of `MyControl.cc` is the following. In the best case you will just
have to add detector specific expected parameters as described in the
[expected parameters](#expected-parameters) section.


```c++
#include "MyControl.hh"

 USING_KARABO_NAMESPACES

 namespace karabo {

	KARABO_REGISTER_FOR_CONFIGURATION(BaseDevice, Device<>, SlsControl,
         MyControl)

	MyControl::MyControl(const Hash& config) : SlsControl(config) {
	}

	void MyControl::expectedParameters(Schema& expected) {
         // Add here more detector specific expected parameters, for
         // example:

         VECTOR_INT32_ELEMENT(expected).key("tempAdc")
             .displayedName("ADC Temperature")
             .unit(Unit::DEGREE_CELSIUS)
             .readOnly()
             .commit();
	}

     void MyControl::powerOn() {
         // Send the commands needed to power-up and initialize the
         // detector, for example:
        m_SLS->setPowerChip(true, m_positions);
     }

     void MyControl::powerOff() {
         // Send the commands needed to power-off and initialize detector,
         // for example:
         if (m_SLS && !m_SLS->empty()) {
            m_SLS->setPowerChip(false, m_positions);
         }
     }

     void MyControl::pollDetectorSpecific(karabo::util::Hash& h) {
         // Poll detector specifica properties, for example temperatures:
         const std::vector<int> tempAdc = m_SLS->getTemperature(slsDetectorDefs::dacIndex::TEMPERATURE_ADC, m_positions);
         h.set("tempAdc", tempAdc);
     }

     void MyControl::configureDetectorSpecific(const karabo::util::Hash& configHash) {
         // Execute detector specific actions, when a reconfiguration is
         // received.
     }

 } /* namespace karabo */
```

## Simulation Mode

To compile slsControl in simulation mode, just run

```bash
make CONF=Simulation
```

This way the package will be linked against the simulation, instead of
`libSlsDetector.so` and `libSlsReceiver.so`.

For more details on how the simulation is implemented, see the
[slsDetectorSimulation](slsDetectorSimulation.md) section.

