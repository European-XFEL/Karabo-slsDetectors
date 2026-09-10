# How to Receive Data from an SLS Detector

The `SlsReceiver` class allows you to receive data from a Jungfrau, or
another [Detector](https://www.psi.ch/en/detectors/projects) supported by
PSI's slsDetectorPackage.

The detector configuration, and the acquisition command, must be executed
somewhere else, for example by the
[command line interface](https://slsdetectorgroup.github.io/slsDetectorPackage/10.0.0/commandline.html)
provided by PSI, or by a `SlsControl`-based Karabo device.


# How to Create a Receiver Device Based on `SlsReceiver`

If a detector is not covered by an already existing SlsReceiver derived class,
it can easily added to the slsReceiver package.
You have to create the source and header files (see the
[MyReceiver.hh file](#the-header-file) and
[MyReceiver.cc file](#the-source-file) sections)
and add them to the `src/CMakeLists.txt` file.

Do not forget to "git add" the new files.


## Expected Parameters

The receiver TCP port number (rx_tcpport) is already one of the
expected parameters of the base class (SlsReceiver):

```c++
        UINT16_ELEMENT(expected)
              .key("rxTcpPort")
              .tags("sls")
              .displayedName("rxTcpPort")
              .description("Receiver TCP Port")
              .assignmentOptional()
              .defaultValue(1954)
              .init()
              .commit();

```

If you need to pass more options to the `slsReceiverUsers` object when
it is instantiated in Karabo, you can do it by adding more expected
parameters to your MyReceiver class.
They must have the "sls" tag, and their alias has to contain the parameter
name, as can be found in the description of the
[command line interface](https://slsdetectorgroup.github.io/slsDetectorPackage/10.0.0/commandline.html).


## The Header File

This is the minimal MyReceiver.hh:

```c++
#ifndef KARABO_MYRECEIVER_HH
#define KARABO_MYRECEIVER_HH

#include <karabo/karabo.hpp>

#include "../common/version.hh" // provides SLSDETECTORS_PACKAGE_VERSION
#include "SlsReceiver.hh"

/**
 * The main Karabo namespace
 */
namespace karabo {

	class MyReceiver : public karabo::SlsReceiver {

	public:

	    KARABO_CLASSINFO(MyReceiver, "MyReceiver", "PACKAGE_VERSION")
	    static void expectedParameters(karabo::util::Schema& expected);

	    explicit MyReceiver(const karabo::util::Hash& config);

	private: // Raw data unpacking

        size_t getDetectorSize() override;
        std::vector<unsigned long long> getDisplayShape() override;
        std::vector<unsigned long long> getDaqShape(unsigned short framesperTrain) override;
        void unpackRawData(const char* data, size_t idx, unsigned short* adc, unsigned char* gain) override;

	};

} /* namespace karabo */

#endif /* KARABO_MYRECEIVER_HH */
```

You probably don't need anything more than that.

Some functions are pure virtual in `SlsReceiver` and must be defined in
the derived class:

* getDetectorSize
* getDisplayShape
* getDaqShape
* unpackRawData


## The Source File

The pure virtual functions which must be defined in the derived class
are:

- `size_t getDetectorSize()`

  returns the size of the detector (i.e. the number of channels, or pixels).

- `std::vector<unsigned long long> getDisplayShape()`

  returns the shape of one frame (can be 1- or 2-d).

- `std::vector<unsigned long long> getDaqShape(unsigned short framesPerTrain)`

  returns the shape of the data as needed by the DAQ (frames are grouped per
  train before being sent to the DAQ, therefore it is 2- or 3-d;
  moreover the DAQ wants the first dimension to be the fastest changing,
  the last dimension the slowest).

- `void unpackRawData(const char* data, size_t idx, unsigned short* adc, unsigned short* gain)`

  fill-up the <adc> and <gain> buffers with the ADC and gain values
  contained in <data> for the packet <idx>.


An example of MyReceiver.cc is the following. In the best case you
will just have to change the constants (here for the Gotthard) to
match the raw data format of the detector:

```c++
#include "MyReceiver.hh"

 USING_KARABO_NAMESPACES

 // e.g. Gotthard2 channels
 #define MY_CHANNELS 1280

 // e.g. Gotthard2 raw data: unpacking adc/gain bytes
 #define MY_ADC_MASK       0x0FFF
 #define MY_GAIN_MASK      0x3000
 #define MY_GAIN_OFFSET        12

 namespace karabo {

	KARABO_REGISTER_FOR_CONFIGURATION(BaseDevice, Device<>, SlsReceiver,
         MyReceiver)

	void MyReceiver::expectedParameters(Schema& expected) {
         Schema displayData;

         // This is the schema for data display in the GUI,
         // in this example for 1-d data
         NODE_ELEMENT(displayData).key("data")
                 .displayedName("Data")
                 .commit();

         VECTOR_UINT16_ELEMENT(displayData).key("data.adc")
                 .displayedName("ADC")
                 .description("The ADC counts.")
                 .readOnly()
                 .commit();

         VECTOR_UINT8_ELEMENT(displayData).key("data.gain")
                 .displayedName("Gain")
                 .description("The ADC gain.")
                 .readOnly()
                 .commit();

         OUTPUT_CHANNEL(expected).key("display")
                 .displayedName("Display")
                 .dataSchema(displayData)
                 .commit();
	}

	MyReceiver::MyReceiver(const karabo::util::Hash& config) :
             SlsReceiver(config) {
	}

	unsigned short MyReceiver::getDetectorSize() {
	    return MY_CHANNELS;
	}

     std::vector<unsigned long long> MyReceiver::getDisplayShape() {
         return {this->getDetectorSize()};
     }

     std::vector<unsigned long long> MyReceiver::getDaqShape(unsigned short framesPerTrain) {
        return {framesPerTrain, this->getDetectorSize()};
     }

     void MyReceiver::unpackRawData(const char* data, size_t idx, unsigned short* adc, unsigned char* gain) {
         // e.g. For Gotthard:
         const size_t frameSize = this->getDetectorSize();
         size_t offset = sizeof(unsigned short) * idx * frameSize;
         const char* ptr = data + offset; // Base address of the <idx> frame

         for (size_t i = 0; i < frameSize; ++i) {
             adc[i] = (reinterpret_cast<const unsigned short*> (ptr))[i] & MY_ADC_MASK;
             gain[i] = ((reinterpret_cast<const unsigned short*> (ptr))[i] & MY_GAIN_MASK) >> MY_GAIN_OFFSET;
         }
     }

 } /* namespace karabo */
```

## Simulation Mode

To compile the slsReceiver in simulation mode, just run

```bash
make CONF=Simulation
```

This way the package will be linked against the simulation, instead of
`libSlsDetector.so` and `libSlsReceiver.so`.

For more details on how the simulation is implemented, see
[slsDetectorSimulation](slsDetectorSimulation.md) section.

