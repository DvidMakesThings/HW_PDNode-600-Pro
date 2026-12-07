# PDNode-Mini - SNMP MIB and OID assignment

Implementation: `firmware/interfaces/snmp/snmp_agent.c`, a dedicated agent on the LwIP socket API. UDP port 161 (`CFG_SNMP_PORT`).

## 1. Protocol

| Item | Support |
|---|---|
| Versions | SNMPv1 and SNMPv2c |
| Requests | Get, GetNext, Set; GetBulk in SNMPv2c |
| Not supported | SNMPv3, traps and informs |
| Largest message | 484 bytes (`CFG_SNMP_PACKET_MAX`); a larger response is answered with `tooBig` |
| Switch | `snmp.enable` (default 1). While 0 the agent answers no request; the parameter is changed on another interface to switch the agent on again |

### Communities and access

| Community | Parameter | Default | Rights |
|---|---|---|---|
| read | `snmp.community_ro` | `public` | read |
| write | `snmp.community_rw` | `private` | read and write |

A request with an unknown community, and a Set with the read community, are dropped without an answer. The communities can be changed on every interface but cannot be read through SNMP. SNMPv1/v2c communities are sent in clear text; the write community should be changed from its default.

The password protection of the web interface does not apply to SNMP.

## 2. OID tree

```
1.3.6.1.2.1.1                       system group (MIB-II)
  .1.0  sysDescr      "<vendor> <product>, firmware <version>"
  .2.0  sysObjectID   1.3.6.1.4.1.<enterprise>.<product>
  .3.0  sysUpTime     TimeTicks
  .5.0  sysName       host name (net.hostname)

1.3.6.1.4.1.<enterprise>.<product>  PDNode-Mini objects
  .<group>.<item>.<instance>
```

`<enterprise>` is `CFG_SNMP_ENTERPRISE_NUMBER` and `<product>` is `CFG_SNMP_PRODUCT_ID` (1) in `CONFIG.h`; this is the only place where the two numbers are defined. The sub-trees written as `.1.<group>` in this document start with the product number. The value 99999 is a placeholder. The application for a private enterprise number has been submitted to IANA; the placeholder stays until the number is assigned and is then replaced in `CONFIG.h`. Until then units should not be operated in a network that is not under the control of the vendor, because 99999 may be assigned to another organisation.

`<group>` and `<item>` are the two bytes of the parameter identifier of the application API. `<instance>` is 0 for single values and the port number (firmware slot number + 1 for `fw.slot_version`) for per-port values.

| Group | Sub-tree | Content |
|---:|---|---|
| 1 | `.1.1` | System: identification, label, uptime, health flags and their history, reset cause, heap, task list, bus error counters, restart required, save / restart / factory reset |
| 2 | `.1.2` | Supply input: voltage, current, power, power-good, reference |
| 3 | `.1.3` | USB-C PD ports: enable, start-up state, presence, attachment, measured VBUS voltage, values of the negotiated contract, objects the controller advertises, stored power profile, faults, names |
| 4 | `.1.4` | Rear USB-A ports: enable, start-up state, fault, measured voltage, current and power, monitoring limits and their state, settings of the monitor, names |
| 5 | `.1.5` | Management USB: role, attachment, VBUS, console, memory stick, fault, memory pool |
| 6 | `.1.6` | CAN: node address, supply, termination, frame format, bit rates, status period, current, power, bus state, counters, device detection |
| 7 | `.1.7` | Network: address settings and values in use, MAC, link, speed, duplex, mDNS and metrics switches |
| 8 | `.1.8` | SNMP communities (write only), agent switch |
| 9 | `.1.9` | Firmware update: state, progress, result, bootloader version, slot versions, install, capture |
| 11 | `.1.11` | Password protection: state |

Group 10 (calibration) is not part of the MIB.

The complete object list with OID, type, access and unit is section 2 of [parameter-reference.md](parameter-reference.md), generated from the parameter table.

## 3. Types

| Parameter type | SNMP type |
|---|---|
| bool | INTEGER (0 or 1) |
| i32 | INTEGER |
| u32 | Gauge32 |
| text | OCTET STRING |
| IPv4 address | IpAddress |

Values are integers in the unit of the parameter reference (mV, mA, mW, ms, s). The names tell measured values from values a controller reports: `pd.measured_voltage` is measured by the board, `pd.contract_voltage`, `pd.contract_current` and `pd.contract_power` describe the negotiated contract and are not measurements.

## 4. Access permissions

| Access in the object list | Get / GetNext / GetBulk | Set |
|---|---|---|
| read-only | value | `notWritable` (v1: `noSuchName`) |
| read-write | value | value is range-checked, then passed to the same service function as on every other interface |
| write-only (communities, actions) | not returned; skipped in a walk | as read-write. Actions: write 1, or the slot number + 1 for `fw.install` / `fw.capture` |

## 5. Error behaviour

| Situation | SNMPv2c | SNMPv1 |
|---|---|---|
| Unknown object | `noSuchObject` exception | `noSuchName` |
| Known object, instance out of range | `noSuchInstance` exception | `noSuchName` |
| End of a walk | `endOfMibView` exception | `noSuchName` |
| Object exists but has no value at present ("not available", for example a value of a PD controller that does not answer, or `pd.measured_current`) | Get: `noSuchInstance` exception. GetNext and GetBulk: the object is skipped | Get: `noSuchName`. GetNext: the object is skipped |
| Value cannot be read because the read function failed | `genErr` | `genErr` |
| Set: wrong ASN.1 type | `wrongType` | `badValue` |
| Set: value out of range | `wrongValue` | `badValue` |
| Set: object not writable | `notWritable` | `noSuchName` |
| Response does not fit into the message | `tooBig` | `tooBig` |
| Malformed message | dropped | dropped |

A value that is not available is never returned as 0. A management station therefore has to accept that an object of a port is missing from a walk while its source does not answer.

A Set request with several variables is applied variable by variable. It is not rolled back when a later variable is rejected; the error index names the rejected variable.

## 6. Why there is no SMIv2 module file

Per-port objects are addressed as `<group>.<item>.<port>`, without the table and entry levels that an SMIv2 conceptual table requires. The assignment is therefore documented as an OID list and not as a MIB module that a MIB compiler would accept. Management systems can use the numeric OIDs directly.

## 7. Examples (net-snmp)

```
snmpget  -v2c -c public  <ip> 1.3.6.1.4.1.99999.1.2.1.0          # in.voltage in mV
snmpwalk -v2c -c public  <ip> 1.3.6.1.4.1.99999.1.3               # all PD port objects
snmpset  -v2c -c private <ip> 1.3.6.1.4.1.99999.1.3.2.2 i 0       # pd.enable.2 = 0
snmpset  -v2c -c private <ip> 1.3.6.1.4.1.99999.1.1.5.0 s "Rack 3" # sys.label
```

These command lines have not been run against the hardware; the agent was tested on a PC with encoded requests (see Firmware verification).
