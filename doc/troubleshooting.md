# Troubleshooting

## The Control Device is in UNKNOWN State

This means that the Karabo device cannot connect to the detector.
You should check that

* the detector is connected to the network,
* and it is powered.

A possible way to verify that the detector is online is to login
to the control server and use the ``ping`` command [^1].

Detector power can often be controlled via a Beckhoff digital output
device, with the same domain name as the detector, but different type and
member.
For example to the detector `SA1_XTD9_HIREX/DET/GOTTHARD` correspond
the Beckhoff devices `SA1_XTD9_HIREX/DCTRL/GOTTHARD_MASTER_POWER` and
`SA1_XTD9_HIREX/DCTRL/GOTTHARD_SLAVE_POWER`, which can be used to power on
and off the Gotthard's master and slave.

If the detector is online but still in UNKNOWN state, it can be that the
server software on the detector is not running. In this you can can try to
reboot the detectors micro-controller as explained in the
[next](rebooting-the-detector) section.


## Rebooting the Detector

If a Jungfrau detector is om but not working properly, it can be restarted by
connecting to it. For example, if `192.168.194.82` is the IP of module to be
restarted:

```bash
telnet 192.168.194.82
```

and then execute:

```bash
reboot
```

This command will restart the micro-controller, without the need of a complete
power cycle of the detector.

For the Gotthard-II this is not possible and you will need to do a power
cycle.


## The Control Device is in ERROR State

The control device will go to ERROR state if the receiver device(s) is (are)
not running. This can happen because the instantiation sequence was not
correct, or because the receiver device(s) went down.

The correct starting sequence is

* start receiver device(s) first;
* then start the control device.

To recover for the ERROR, please make sure that the receiver device(s) are
online, then `reset` the control device.


## The Control Device is Stuck in INIT State

This usually means that the detector is online but cannot be configured.
Try to reboot is as described in [this](#rebooting-the-detector) section.


## The Receiver Device is in ERROR State

This usually means that the RX TCP port used by this Karabo device, is
already in use.


## The Control Device is ACQUIRING but Receiver's "Frame Rate In" is 0

If you are in external trigger mode (`Timing Mode` = `trigger`), it is
possible that the detector receives no trigger signal.
You can test it by setting the trigger mode to internal (`auto`).


## "Frame Rate Out" is not 0, but no Images are Visible in the GUI

First check that the flag `onlineDisplayEnable` on the receiver device is
enabled.

If the flag is set to `True`, then it could be that the GUI server is
malfunctioning.
In case there is a second GUI server available for the topic, try to switch
to that one.


## "Frame Rate Out" is not 0, but the DAQ does not save any data

Check that in the `DAQ Output` node the `hostname` is set to the
IP address of the 10 GbE interface dedicated to the DAQ.


## If nothing else helps...

In order to cleanly restart the system, follow these steps:

* shutdown the Karabo devices and the servers;
* power off the detector;
* optionally execute ``sls_detector_get free`` on the control server
  (this step should not be needed, as this "free" action is done
  by the Karabo control device);
* power up the detector;
* instantiate the receiver device(s);
* instantiate the control device.

[^1]: https://linux.die.net/man/8/ping
