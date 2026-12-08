/**
 * @file    CONFIG.h
 * @brief   Global configuration of the PDNode-Mini 1.0.0 firmware.
 *
 * This is the only file that holds project-wide configuration and macros.
 *
 * Layout
 * ------
 *  PART A - USER CONFIGURATION (top of the file). Defaults and behaviour that
 *           an integrator is expected to change. Most of the values in
 *           sections A2..A5 are only the factory defaults: at run time they
 *           are parameters that can be changed and stored through the web UI,
 *           USB-CDC, CAN and SNMP.
 *  PART B - FIRMWARE TUNING. RTOS tasks, buffers, polling periods. Change only
 *           with an understanding of the firmware.
 *  PART C - HARDWARE DESCRIPTION - DO NOT TOUCH. Mirrors the PDNode-Mini 1.0.0
 *           schematic and the component datasheets. A change here is only
 *           correct after a change of the board.
 *  PART D - DERIVED VALUES AND CONSISTENCY CHECKS - DO NOT TOUCH.
 *
 * What is NOT configured here
 * ---------------------------
 * Clock tree, pin multiplexing, peripheral set-up (I2C/SMBus timing, XSPI
 * prescaler, default FDCAN bit timing, ADC clock, interrupt priorities) and
 * middleware options (FreeRTOS, LwIP, USBX, FileX) belong to STM32CubeMX2
 * (PDnode-Mini.ioc2). The firmware uses the generated values and does not
 * duplicate them. One exception: when a CAN bit rate is stored in the
 * configuration (can.nominal_bitrate, can.data_bitrate), its bit timing is
 * calculated at the start from the kernel clock of the FDCAN and replaces
 * the generated timing; with the stored value 0 the generated timing stays.
 */

#ifndef CONFIG_H
#define CONFIG_H

/* ########################################################################## */
/* #                                                                        # */
/* #  PART A - USER CONFIGURATION                                           # */
/* #                                                                        # */
/* ########################################################################## */

/* ==========================================================================
 * A1. Device identity
 * ========================================================================== */
#define CFG_DEVICE_NAME                 "PDNode-Mini"       /**< Product name reported on all interfaces. */
#define CFG_DEVICE_VENDOR               "DMT-Hardware"      /**< Vendor name reported on all interfaces. */
#define CFG_HW_VERSION                  "1.0.0"             /**< Board revision this firmware is built for. */
/* Firmware version. Plain decimal numbers without suffix: the build
   takes them from here for the names of the output files
   (PDNMINI_Firmware_v<major><minor><patch>.hex and .bin). */
#define CFG_FW_VERSION_MAJOR            1                   /**< Firmware version, major. */
#define CFG_FW_VERSION_MINOR            0                   /**< Firmware version, minor. */
#define CFG_FW_VERSION_PATCH            0                   /**< Firmware version, patch. */
#define CFG_DEVICE_LABEL_DEFAULT        "PDNode-Mini"       /**< Default free-text label (location, rack, ...). */

/* ==========================================================================
 * A2. Power ports - factory defaults
 * ========================================================================== */
/** Number of USB-PD ports managed. 4 on the base board; up to 8 with a board
 *  on expansion connector J5 (TCA9548A channels 4..7, MCP23017 GPB4..7). */
#define CFG_PD_PORT_COUNT               4U
/** Default enable state of each USB-PD port after a factory reset (bit0 = port 1). */
#define CFG_PD_ENABLE_DEFAULT_MASK      0x0FU
/** Default enable state of the two rear USB-A power ports (bit0 = port 1).
 *  Both outputs are off after a factory reset. */
#define CFG_USBA_ENABLE_DEFAULT_MASK    0x00U
/** Default start-up behaviour of every USB-PD port and every rear USB-A port:
 *  0 = off after every start, 1 = on after every start, 2 = the state the port
 *  had when it was last switched (initially the masks above). */
#define CFG_PD_STARTUP_DEFAULT          2U
/** Current shown in the graph of a USB-PD port that is on (web UI; reported as pd.current_source):
 *  CFG_PD_CURRENT_TOTAL - the board cannot measure the current of each port (hardware 1.0.0): the graph shows
 *                         the logged supply input current of the whole unit as an extra line, and the current
 *                         value box of the port stays "--";
 *  CFG_PD_CURRENT_PORT  - the measured current of the port itself (pd.measured_current, logged per port), for a
 *                         board revision with a current measurement per port; no total current line. */
#define CFG_PD_CURRENT_SOURCE           CFG_PD_CURRENT_TOTAL
#define CFG_PD_CURRENT_TOTAL            0U                  /**< See CFG_PD_CURRENT_SOURCE. */
#define CFG_PD_CURRENT_PORT             1U                  /**< See CFG_PD_CURRENT_SOURCE. */
#define CFG_USBA_STARTUP_DEFAULT        2U
/** Default fault recovery of every USB-PD port and every rear USB-A port.
 *  A fault switches the output of the port off. 0 = manual: the output stays
 *  off until the fault is cleared; 1 = automatic: the output is switched on
 *  again after the retry delay, at most as often as the retry limit says
 *  (0 = no limit), then the fault is latched. */
#define CFG_FAULT_RECOVERY_DEFAULT      0U
#define CFG_FAULT_RETRY_LIMIT_DEFAULT   3U
#define CFG_FAULT_RETRY_DELAY_DEFAULT_S 5U
#define CFG_FAULT_RETRY_DELAY_MAX_S     3600U               /**< Largest retry delay that can be set. */
/** Default protection mode of every USB-PD port: 0 = the controller keeps the
 *  protection settings of its factory configuration; 1 = the stored settings
 *  are written to the controller. */
#define CFG_PD_PROTECTION_MODE_DEFAULT  0U
/** Default power profile mode of every USB-PD port: 0 = the controller keeps
 *  its factory (OTP) configuration, which is 45 W on the MPQ4242-0001;
 *  1 = the stored profile is written to the controller. */
#define CFG_PD_PROFILE_MODE_DEFAULT     0U
/** Stored profile of a port before the user changes it. It only takes effect
 *  when a port is switched to mode 1. Seven power data objects, each
 *  { type, voltage mV, minimum voltage mV, current mA } with type 0 = not
 *  advertised, 1 = fixed, 2 = PPS. The default is the 45 W set of the USB PD
 *  power rules: 5 V, 9 V and 15 V at 3 A, 20 V at 2.25 A. Object 1 is always
 *  fixed 5 V. */
#define CFG_PD_PROFILE_DEFAULT          { { 1U,  5000U, 0U, 3000U }, \
                                          { 1U,  9000U, 0U, 3000U }, \
                                          { 1U, 15000U, 0U, 3000U }, \
                                          { 1U, 20000U, 0U, 2250U }, \
                                          { 0U, 20000U, 0U, 2250U }, \
                                          { 0U, 20000U, 0U, 2250U }, \
                                          { 0U, 20000U, 0U, 2250U } }
/** Number of power profiles in the profile library. A library profile is
 *  edited once and can be assigned to any number of USB-PD ports
 *  (pd.profile_source). A profile without a name is not in use; at first
 *  start only the profile CFG_PD_LIBRARY_DEFAULT_NAME exists, with the
 *  content of CFG_PD_PROFILE_DEFAULT. */
#define CFG_PD_LIBRARY_COUNT            4U
/** Name of the library profile that exists at first start. */
#define CFG_PD_LIBRARY_DEFAULT_NAME     "Default"

/* Rear USB-A monitoring (PAC1720) - factory defaults. Sampling: the power-on
   configuration of the PAC1720. Warning limits: the USB 2.0 port the outputs
   supply, 5 V +/-10 % and up to 0.7 A. Register codes: see pac1720.h. */
#define CFG_USBA_ALERT_ENABLE_DEFAULT   0x03U               /**< bit0 voltage, bit1 current limits drive PAC_ALERT. */
#define CFG_USBA_CURRENT_SAMPLE_TIME_DEFAULT 5U             /**< 80 ms, sign + 11 bits. */
#define CFG_USBA_CURRENT_AVERAGING_DEFAULT 0U               /**< No averaging. */
#define CFG_USBA_CURRENT_RANGE_DEFAULT  3U                  /**< +/-80 mV across the shunt = +/-4 A. */
#define CFG_USBA_VOLTAGE_SAMPLE_TIME_DEFAULT 2U             /**< 10 ms, 10 bits. */
#define CFG_USBA_VOLTAGE_AVERAGING_DEFAULT 0U               /**< No averaging. */
#define CFG_USBA_VOLTAGE_HIGH_DEFAULT_MV 5500U              /**< Voltage high limit. */
#define CFG_USBA_VOLTAGE_LOW_DEFAULT_MV 4500U               /**< Voltage low limit. */
#define CFG_USBA_CURRENT_HIGH_DEFAULT_MA 700                /**< Current high limit. */
#define CFG_USBA_CURRENT_LOW_DEFAULT_MA 0                   /**< Current low limit. */
/** Time a rear USB-A port has to be on before its warning limits are
 *  checked; covers the rise of the output and the inrush current. */
#define CFG_USBA_LIMIT_SETTLE_MS        1000U

/** Nominal supply voltage of the unit in mV. The board is operated from 18 V. */
#define CFG_VIN_NOMINAL_MV              18000U
/** Input voltage below which the "input under-voltage" status flag is set. */
#define CFG_VIN_UNDERVOLTAGE_MV         16000U
/** Input voltage above which the "input over-voltage" status flag is set.
 *  The over-voltage protection of the MPQ4242-0001 trips at 21.4 V minimum. */
#define CFG_VIN_OVERVOLTAGE_MV          21000U

/* ==========================================================================
 * A3. Network - factory defaults
 * ========================================================================== */
#define CFG_NET_HOSTNAME_DEFAULT        "pdnode-mini"       /**< Hostname; also the mDNS name (<name>.local). */
#define CFG_NET_DHCP_DEFAULT            0U                  /**< 1 = obtain the address by DHCP, 0 = static (192.168.0.24). */
#define CFG_NET_STATIC_IP_DEFAULT       { 192U, 168U, 0U, 24U }  /**< Static IPv4 address. */
#define CFG_NET_STATIC_MASK_DEFAULT     { 255U, 255U, 255U, 0U }  /**< Static IPv4 netmask. */
#define CFG_NET_STATIC_GW_DEFAULT       { 192U, 168U, 0U, 1U }    /**< Static IPv4 gateway. */
#define CFG_NET_STATIC_DNS_DEFAULT      { 192U, 168U, 0U, 1U }    /**< Static DNS server. */

#define CFG_HTTP_PORT                   80U                 /**< TCP port of the web UI and JSON API. */
#define CFG_SNMP_PORT                   161U                /**< UDP port of the SNMP agent. */
#define CFG_SNMP_COMMUNITY_RO_DEFAULT   "public"            /**< SNMP read community. */
#define CFG_SNMP_COMMUNITY_RW_DEFAULT   "private"           /**< SNMP write community. */
/** IANA private enterprise number of the vendor; roots the device MIB under
 *  1.3.6.1.4.1. */
#define CFG_SNMP_ENTERPRISE_NUMBER      99999U
/** Number of this product below the enterprise number: the device MIB is the
 *  subtree 1.3.6.1.4.1.<CFG_SNMP_ENTERPRISE_NUMBER>.<CFG_SNMP_PRODUCT_ID>. */
#define CFG_SNMP_PRODUCT_ID             1U
#define CFG_SNMP_ENABLE_DEFAULT         1U                  /**< 1 = SNMP agent on. */
#define CFG_METRICS_ENABLE_DEFAULT      1U                  /**< 1 = Prometheus endpoint /metrics on. */
#define CFG_NET_MDNS_DEFAULT            1U                  /**< 1 = mDNS responder on. */

/* ==========================================================================
 * A4. CAN - factory defaults
 * ========================================================================== */
#define CFG_CAN_NODE_ID_DEFAULT         1U                  /**< Node address 1..127 of this unit. */
#define CFG_CAN_SUPPLY_DEFAULT          0U                  /**< 1 = switch the CAN connector supply on at start-up. */
#define CFG_CAN_TERMINATION_DEFAULT     1U                  /**< 1 = connect the 120 Ohm termination at start-up. */
/** Frame format used for transmitted frames: 0 = Classic CAN, 1 = CAN FD.
 *  Both formats are always accepted on reception. */
#define CFG_CAN_TX_FD_DEFAULT           0U
/** 1 = transmitted CAN FD frames switch to the data bit rate. */
#define CFG_CAN_TX_BRS_DEFAULT          1U
#define CFG_CAN_STATUS_PERIOD_MS_DEFAULT 1000U              /**< Period of the status broadcast, 0 = off. */
/** Nominal and data bit rate in bit/s. 0 = use the bit timing generated by
 *  STM32CubeMX2 (PDnode-Mini.ioc2) unchanged. */
#define CFG_CAN_NOMINAL_BITRATE_DEFAULT 0U
#define CFG_CAN_DATA_BITRATE_DEFAULT    0U
/** Largest nominal bit rate that can be selected: 1 Mbit/s, the limit of the
 *  arbitration phase in ISO 11898-1. */
#define CFG_CAN_NOMINAL_BITRATE_MAX     1000000U
/** Largest data bit rate that can be selected: 8 Mbit/s, the limit of the
 *  TCAN1044A transceiver. */
#define CFG_CAN_DATA_BITRATE_MAX        8000000U
#define CFG_CAN_ID_REQUEST_BASE         0x100U              /**< 11-bit ID of a request  = base + node ID. */
#define CFG_CAN_ID_RESPONSE_BASE        0x180U              /**< 11-bit ID of a response = base + node ID. */
#define CFG_CAN_ID_STATUS_BASE          0x200U              /**< 11-bit ID of the status broadcast = base + node ID. */

/* ==========================================================================
 * A5. Front USB port and firmware update
 * ========================================================================== */
/** File name searched in the root directory of a USB stick plugged into the
 *  front USB-A connector. '*' stands for the version digits, for example
 *  PDNMINI_Firmware_v100.bin; upper and lower case are not distinguished.
 *  The build names the update image after the same pattern. */
#define CFG_FWUP_USB_FILE_NAME          "PDNMINI_Firmware_v*.bin"
/** 1 = install an image found on a USB stick without further confirmation,
 *  0 = only copy it to the download slot and wait for an install command. */
#define CFG_FWUP_USB_AUTO_INSTALL       1U
/** 1 = keep a copy of the running firmware in the rollback slot before an
 *  installation overwrites the MCU flash. */
#define CFG_FWUP_KEEP_ROLLBACK_IMAGE    1U
/** Activation string of the hardware test firmware. The command
 *  "testmode <string> <password>" on the USB serial port starts the test
 *  firmware; the password of the web interface is required as well. */
#define CFG_TEST_MODE_MAGIC             "PDNM-HARDWARE-TEST"

/* ==========================================================================
 * A6. Indicators and supervision
 * ========================================================================== */
#define CFG_HEARTBEAT_ENABLE            1U                  /**< 1 = drive the heartbeat LED. */
#define CFG_HEARTBEAT_PERIOD_MS         2000U               /**< Duration of one heartbeat cycle in normal operation. */
#define CFG_HEARTBEAT_FAULT_PERIOD_MS   200U                /**< Duration of one cycle while a fault flag is set. */
/** Heartbeat style.
 *  0  = on/off blinking. TIM2 keeps the time base generated by STM32CubeMX2;
 *       only the compare value of channel 4 is switched between "always low"
 *       and "always high".
 *  >0 = "breathing" LED. The firmware then reprograms the TIM2 period at start
 *       so that channel 4 produces PWM with this frequency in Hz. */
#define CFG_HEARTBEAT_PWM_HZ            1000U
#define CFG_WATCHDOG_ENABLE             1U                  /**< 1 = start the independent watchdog (cannot be stopped again). */
/** The watchdog is only refreshed while every supervised task (power, CAN,
 *  USB, network) reported progress within this time. It must be longer than
 *  the longest step of a firmware installation and shorter than the
 *  watchdog period configured in STM32CubeMX2. */
#define CFG_WATCHDOG_TASK_TIMEOUT_MS    30000U

/* ==========================================================================
 * A7. Password protection of the web interface
 *     Protection is off and no password is set when the device is new. Both
 *     are changed on the web page (System) or on the USB command line.
 * ========================================================================== */
#define CFG_AUTH_PASSWORD_MIN           8U                  /**< Shortest password accepted, in characters. */
#define CFG_AUTH_PASSWORD_MAX           63U                 /**< Longest password accepted, in characters. */
#define CFG_AUTH_SESSION_IDLE_S         900U                /**< A login ends after this time without a request. */

/* ########################################################################## */
/* #                                                                        # */
/* #  PART B - FIRMWARE TUNING                                              # */
/* #                                                                        # */
/* ########################################################################## */

/* ==========================================================================
 * B1. RTOS tasks: priority (higher number = higher priority) and stack size
 *     in words. Reference points from the generated middleware configuration:
 *     LwIP TCP/IP thread and Ethernet workers run at priority 25.
 * ========================================================================== */
#define CFG_TASK_SUPERVISOR_PRIO        12U
#define CFG_TASK_SUPERVISOR_STACK       384U
#define CFG_TASK_POWER_PRIO             10U
#define CFG_TASK_POWER_STACK            640U
#define CFG_TASK_CAN_PRIO               9U
#define CFG_TASK_CAN_STACK              640U
#define CFG_TASK_USB_PRIO               8U
#define CFG_TASK_USB_STACK              1024U
#define CFG_TASK_NET_PRIO               7U
#define CFG_TASK_NET_STACK              768U
#define CFG_TASK_HTTP_PRIO              6U
#define CFG_TASK_HTTP_STACK             1536U
#define CFG_TASK_SNMP_PRIO              6U
#define CFG_TASK_SNMP_STACK             1024U
#define CFG_TASK_CLI_PRIO               5U
#define CFG_TASK_CLI_STACK              1024U
#define CFG_TASK_MEAS_PRIO              4U                  /**< Background flash writer, below communication tasks. */
#define CFG_TASK_MEAS_STACK             640U                /**< Words, allocated from the existing RTOS heap. */
#define CFG_TASK_TEST_PRIO              5U                  /**< Console task of the test firmware. */
#define CFG_TASK_TEST_STACK             1536U

/* ==========================================================================
 * B2. Polling periods and time-outs in ms
 * ========================================================================== */
#define CFG_SUPERVISOR_PERIOD_MS        20U                 /**< Heartbeat, watchdog and fast GPIO supervision. */
#define CFG_STACK_SCAN_PERIOD_MS        5000U               /**< Stack usage of all tasks is read again. */
#define CFG_FAULT_RETRY_RESET_MS        60000U              /**< Time without a fault after which the retry counter of a port starts again at 0. */
#define CFG_POWER_POLL_PERIOD_MS        250U                /**< One pass over PD ports, USB-A ports and analog inputs. */
#define CFG_USB_ROLE_DEBOUNCE_MS        200U                /**< Stable time of nUSB_MGMT_ATTACHED before the role changes. */
#define CFG_USB_POLL_PERIOD_MS          50U                 /**< Period of the USB task: role input and USB stick. */
#define CFG_USB_CDC_WRITE_TIMEOUT_MS    200U                /**< Longest wait for the PC to take console output. */
/* Endpoint buffers in the USB packet memory (device role). The buffer table
   of the 8 endpoints takes 0x00..0x3F; the generated code places endpoint 0 IN
   at 0x40 (64 bytes). */
#define CFG_USB_PMA_EP0_OUT             0x80U               /**< Endpoint 0 OUT, 64 bytes. */
#define CFG_USB_PMA_CDC_OUT             0xC0U               /**< CDC data OUT, 64 bytes. */
#define CFG_USB_PMA_CDC_IN              0x100U              /**< CDC data IN, 64 bytes. */
#define CFG_USB_PMA_CDC_NTF             0x140U              /**< CDC notification IN, 8 bytes. */
#define CFG_IO_COMP_READY_TIMEOUT_MS    50U                 /**< Longest wait for the I/O compensation cell to report ready. */
#define CFG_I2C_TIMEOUT_MS              25U                 /**< Time-out of one I2C1 transfer. */
#define CFG_SMBUS_TIMEOUT_MS            25U                 /**< Time-out of one I2C2/SMBus transfer. */
#define CFG_BUS_LOCK_TIMEOUT_MS         200U                /**< Maximum wait for a bus mutex. */
#define CFG_ADC_TIMEOUT_MS              20U                 /**< Time-out of one ADC conversion. */
#define CFG_ADC_OVERSAMPLE              16U                 /**< Conversions averaged per reading. */
/** Largest number of conversions of one reading; the sum of the 12-bit
 *  results must fit 32 bit. */
#define CFG_ADC_OVERSAMPLE_MAX          1024U
/** Conversions of each input when an INA190A1 output is read in turn with its
 *  reference (+1V25_REF) in one start of the ADC; kept in microvolts. One
 *  conversion takes about 15 us (25 MHz ADC clock, 289.5 + 12.5 cycles, plus
 *  the HAL calls), so with 1024 one current reading takes about 30 ms; every
 *  poll gives a new value. */
#define CFG_SENSE_OVERSAMPLE            1024U
#define CFG_ADC_SAMPLING_TIME           HAL_ADC_SAMPLING_TIME_289CYCLES  /**< Sampling time of every ADC3 channel. */
#define CFG_CAN_TX_TIMEOUT_MS           50U                 /**< Maximum wait for a free CAN transmit slot. */
/** A CAN device counts as detected while frames from the bus were received
 *  within this time (drives the indicator of the CAN connector). */
#define CFG_CAN_PEER_TIMEOUT_MS         3000U
#define CFG_CAN_INDICATOR_BLINK_MS      500U                /**< On and off time of the CAN connector indicator while blinking. */
#define CFG_CAN_FW_TIMEOUT_MS           10000U              /**< A firmware transfer over CAN is aborted after this pause. */
#define CFG_XSPI_TIMEOUT_MS             100U                /**< Time-out of one XSPI command or data phase. */
#define CFG_SETTINGS_SAVE_DELAY_MS      2000U               /**< Delay between a change and the write to the EEPROM. */
#define CFG_AUTH_FAIL_DELAY_MS          2000U               /**< Password attempts are refused for this time after a wrong one. */
#define CFG_RNG_TIMEOUT_MS              100U                /**< Time-out of one random number request. */
/** Time a USB-PD controller is given to answer after its enable input was
 *  driven high, before a missing answer is reported as a communication fault.
 *  The MPQ4242 starts 1 s after its enable input. */
#define CFG_PD_CONTROLLER_START_MS      1500U
/** Period of the read-back of the power data object registers of every
 *  controller. A difference to the stored profile (custom mode) makes the
 *  firmware write the profile again. */
#define CFG_PD_PROFILE_CHECK_MS         2000U
#define CFG_PD_PROFILE_RETRY_MS         5000U               /**< Pause between two attempts to write a profile. */
/** While a device is attached without a contract, the controller is made to
 *  send its source capabilities again every CFG_PD_CAPS_RESEND_PERIOD_MS (at
 *  most once per poll), from CFG_PD_CAPS_RESEND_START_MS after attachment
 *  until a contract exists or CFG_PD_CAPS_RESEND_WINDOW_MS after attachment.
 *  The MPQ4242 itself sends them for about 2.6 s only; USB PD allows 50
 *  messages 100 to 200 ms apart (5 to 10 s), and the Raspberry Pi 5 answers
 *  after about 5.2 s. A device that negotiates within the first 3 s is not
 *  affected. */
#define CFG_PD_CAPS_RESEND_START_MS     3000U
#define CFG_PD_CAPS_RESEND_PERIOD_MS    200U
#define CFG_PD_CAPS_RESEND_WINDOW_MS    20000U
/** A fault is classified as reported during attach or during a voltage change
 *  when the sink attached or the selected object changed less than this time
 *  before (pd.fault_phase). */
#define CFG_PD_FAULT_PHASE_MS           1000U
/** Polls in a row (CFG_POWER_POLL_PERIOD_MS apart) that have to read
 *  STATUS1.FAULT before the firmware switches the port off. 1 = at the first
 *  fault event. The controller protects itself (current limit with hard
 *  reset and hiccup, shutdown when hot); a larger value lets a single event
 *  pass and only switches off a fault that is read again in the next polls.
 *  Every event is logged and recorded in pd.fault_* in any case. */
#define CFG_PD_FAULT_CONFIRM_POLLS      10U
/** Low time of the enable input when a controller is restarted. Longer than
 *  the 650 ms USB PD allows a source to bring VBUS to 0 V (tSafe0V). */
#define CFG_PD_RESTART_OFF_MS           1000U
#define CFG_PD_HW_RETRY_MS              5000U               /**< Pause between attempts to bring back expander and I2C switch. */
#define CFG_PERIPH_CHECK_PERIOD_MS      10000U              /**< Period of the presence check of EEPROM and external flash. */
#define CFG_USBA_MONITOR_RETRY_MS       5000U               /**< Pause between attempts to contact or configure the PAC1720. */

/* ==========================================================================
 * B2a. Authentication and calibration limits
 * ========================================================================== */
#define CFG_AUTH_SESSION_COUNT          4U                  /**< Simultaneous logins. */
/** Iterations of PBKDF2-HMAC-SHA-256 for a new password hash. The count is
 *  stored with the hash, so changing it does not invalidate a password. More
 *  iterations make guessing slower and every login longer. */
#define CFG_AUTH_PBKDF2_ITERATIONS      5000U
#define CFG_CAL_GAIN_MIN_PPM            500000              /**< Smallest calibration gain accepted (0.5). */
#define CFG_CAL_GAIN_MAX_PPM            2000000             /**< Largest calibration gain accepted (2.0). */
#define CFG_CAL_OFFSET_MAX              100000              /**< Largest calibration offset accepted, in mV or mA. */

/* ==========================================================================
 * B3. Buffers
 * ========================================================================== */
#define CFG_CLI_LINE_MAX                160U                /**< Longest accepted command line. */
#define CFG_CLI_TX_BUFFER               1024U               /**< Stream buffer between writers and the CDC transmitter. */
#define CFG_SYSLOG_ENTRIES              32U                 /**< Messages kept in the event log. */
#define CFG_SYSLOG_TEXT_MAX             72U                 /**< Characters per log message. */
#define CFG_HTTP_RX_BUFFER              1460U               /**< Request and upload chunk buffer. */
#define CFG_HTTP_TX_BUFFER              1460U               /**< Response assembly buffer. */
#define CFG_HTTP_RECV_TIMEOUT_MS        5000U               /**< Idle time after which a connection is dropped. */
#define CFG_HTTP_IDLE_TIMEOUT_MS        1000U               /**< Time a new connection may stay silent before it is dropped; browsers open spare connections that would otherwise hold the server. */
#define CFG_HTTP_BACKLOG                4                   /**< Connections that wait while one is served. */
#define CFG_SNMP_PACKET_MAX             484U                /**< Largest SNMP message handled (RFC 1157 minimum). */
#define CFG_PARAM_STR_MAX               48U                 /**< Longest string parameter including terminator. */
#define CFG_CAN_RX_QUEUE_LEN            16U                 /**< Frames buffered between the interrupt and the CAN task. */
#define CFG_USBX_POOL_BYTES             (48U * 1024U)       /**< USBX memory pool (services/usb/usb_role.c). */
#define CFG_USB_FILE_BUFFER_BYTES       512U                /**< Buffer for reading a file from a USB stick. */
#define CFG_FWUP_USB_NAME_MAX           64U                 /**< Longest firmware file name considered, with terminator. */
#define CFG_FWUP_USB_FILES_MAX          4U                  /**< Firmware files compared on one USB stick. */

/* ==========================================================================
 * B4. Firmware image store on the W25Q128JV (see PART C for the device)
 * ========================================================================== */
#define CFG_FWSTORE_BASE_ADDR           0x000000UL          /**< First byte of the firmware store in the flash. */
#define CFG_FWSTORE_SIZE                0x400000UL          /**< 4 MB reserved for firmware images. */
#define CFG_FWSTORE_SLOT_SIZE           0x100000UL          /**< One slot: image header, image and the installation mark in the last sector. */
#define CFG_FWSTORE_SLOT_DOWNLOAD       0U                  /**< Slot receiving an image from web UI or USB stick. */
#define CFG_FWSTORE_SLOT_ROLLBACK       1U                  /**< Slot holding the copy of the previous firmware. */
#define CFG_FWSTORE_SLOT_FACTORY        2U                  /**< Slot for a known-good image written on request. */
#define CFG_FWUP_BUFFER_BYTES           1024U               /**< Work buffer for copying and checking images. */
#define CFG_CAN_FW_BLOCK_BYTES          256U                /**< Firmware data received over CAN is written in blocks of this size. */
#define CFG_FWSTORE_SLOT_SPARE          3U                  /**< Unassigned slot. */
#define CFG_XSPI_TEST_ADDR              0xFFF000UL          /**< Sector written by the test firmware (last sector). */
#define CFG_XSPI_TEST_SIZE              0x1000UL            /**< One sector. */
#define CFG_MEAS_BASE_ADDR              0x400000UL          /**< First byte after the unchanged 4 MiB update store. */
#define CFG_MEAS_CHANNEL_BYTES          0x100000UL          /**< 1 MiB per measurement channel. */
#define CFG_MEAS_QUEUE_DEPTH            64U                 /**< Seconds buffered; covers a 1 MiB update erase at maximum timings. */
#define CFG_MEAS_MAX_AGE_MS              2000U               /**< Reject stale cached port measurements. */

#if CFG_MEAS_BASE_ADDR < (CFG_FWSTORE_BASE_ADDR + CFG_FWSTORE_SIZE)
#error "Measurement history overlaps firmware storage"
#endif
#if (CFG_MEAS_BASE_ADDR + 7UL * CFG_MEAS_CHANNEL_BYTES) > CFG_XSPI_TEST_ADDR
#error "Measurement history overlaps the flash test sector"
#endif

/* ==========================================================================
 * B5. EEPROM memory map (AT24C256C, 32 KB)
 *
 *     | Address         | Size | Content                                     |
 *     |-----------------|-----:|---------------------------------------------|
 *     | 0x0000 - 0x003F |   64 | Memory map header (magic, map version, CRC) |
 *     | 0x0040 - 0x00BF |  128 | Factory information, copy A                 |
 *     | 0x00C0 - 0x013F |  128 | Factory information, copy B                 |
 *     | 0x0140 - 0x01BF |  128 | Factory calibration, copy A                 |
 *     | 0x01C0 - 0x023F |  128 | Factory calibration, copy B                 |
 *     | 0x0240 - 0x02BF |  128 | Authentication, copy A                      |
 *     | 0x02C0 - 0x033F |  128 | Authentication, copy B                      |
 *     | 0x0340 - 0x03FF |  192 | Reserved                                    |
 *     | 0x0400 - 0x07FF | 1024 | User configuration, copy A                  |
 *     | 0x0800 - 0x0BFF | 1024 | User configuration, copy B                  |
 *     | 0x0C00 - 0x7EFF |      | Reserved                                    |
 *     | 0x7F00 - 0x7FFF |  256 | Written by the test firmware                |
 *
 *     Record format and the two-copy scheme: services/settings/nvm_store.h.
 *     A factory reset rewrites the user configuration only.
 * ========================================================================== */
#define CFG_NVM_MAP_VERSION             1U                  /**< Version of this memory map. */
#define CFG_NVM_ADDR_HEADER             0x0000U             /**< Memory map header. */
#define CFG_NVM_ADDR_FACTORY_A          0x0040U             /**< Factory information, copy A. */
#define CFG_NVM_ADDR_FACTORY_B          0x00C0U             /**< Factory information, copy B. */
#define CFG_NVM_ADDR_FACTORY_CAL_A      0x0140U             /**< Factory calibration, copy A. */
#define CFG_NVM_ADDR_FACTORY_CAL_B      0x01C0U             /**< Factory calibration, copy B. */
#define CFG_NVM_ADDR_AUTH_A             0x0240U             /**< Authentication, copy A. */
#define CFG_NVM_ADDR_AUTH_B             0x02C0U             /**< Authentication, copy B. */
#define CFG_NVM_SMALL_AREA_SIZE         0x0080U             /**< Bytes reserved per copy of the three records above. */
#define CFG_SETTINGS_ADDR_COPY_A        0x0400U             /**< User configuration, copy A. */
#define CFG_SETTINGS_ADDR_COPY_B        0x0800U             /**< User configuration, copy B. */
#define CFG_SETTINGS_AREA_SIZE          0x0400U             /**< Bytes reserved per copy of the user configuration. */
#define CFG_NVM_ADDR_TEST               0x7F00U             /**< Region written by the test firmware. */
#define CFG_NVM_TEST_SIZE               0x0100U             /**< Size of that region. */
#define CFG_NVM_RECORD_MAX_BYTES        1024U               /**< Work buffer: largest record including header and CRC. */

/* ########################################################################## */
/* #                                                                        # */
/* #  PART C - HARDWARE DESCRIPTION - DO NOT TOUCH                          # */
/* #                                                                        # */
/* ########################################################################## */

/* ==========================================================================
 * C1. MCU
 * ========================================================================== */
#define CFG_MCU_FLASH_BASE              0x08000000UL        /**< Start of the MCU flash. */
#define CFG_MCU_FLASH_SIZE              0x00100000UL        /**< STM32C5A3VGT6: 1 MB. */
#define CFG_MCU_FLASH_BANK_SIZE         0x00080000UL        /**< The flash controller addresses a page by bank and page number: 2 banks of 512 KB. */
#define CFG_MCU_FLASH_PAGE_SIZE         0x2000U             /**< 8 KB erase unit. */
#define CFG_MCU_FLASH_PROGRAM_UNIT      16U                 /**< Quad-word programming. */
#define CFG_MCU_FLASH_PAGE_ERASE_MS     100U                /**< Time-out of one page erase. */
/** Partitions of the MCU flash, as offsets from CFG_MCU_FLASH_BASE. A
 *  firmware installation writes the application partition and nothing else. */
#define CFG_PART_BOOT_OFFSET            0x00000000UL        /**< Bootloader: pages 0..3. */
#define CFG_PART_BOOT_SIZE              0x00008000UL        /**< 32 KB. */
#define CFG_PART_APP_OFFSET             0x00008000UL        /**< Application: pages 4..107. */
#define CFG_PART_APP_SIZE               0x000D0000UL        /**< 832 KB. */
#define CFG_PART_TEST_OFFSET            0x000D8000UL        /**< Test firmware: pages 108..127. */
#define CFG_PART_TEST_SIZE              0x00028000UL        /**< 160 KB. */
#define CFG_PART_DESCRIPTOR_BYTES       64U                 /**< Image header in the last bytes of the application and of the test firmware partition. */
#define CFG_BOOT_INFO_OFFSET            0x00000040UL        /**< Bootloader information behind the vector table of the bootloader. */
#define CFG_BOOT_INFO_MAGIC             0x424E4450UL        /**< "PDNB". */
#define CFG_BOOT_VERSION_MAJOR          1U                  /**< Bootloader version. */
#define CFG_BOOT_VERSION_MINOR          0U
#define CFG_BOOT_VERSION_PATCH          0U
#define CFG_BOOT_INSTALL_ATTEMPTS       3U                  /**< Installation attempts of the bootloader after one reset. */
#define CFG_MCU_RAM_BASE                0x20000000UL        /**< Start of the RAM. */
#define CFG_MCU_RAM_SIZE                0x00040000UL        /**< 256 KB. */
/** Word at the end of the RAM that carries a request to the bootloader over
 *  a reset. The linker keeps CFG_BOOT_REQUEST_BYTES at the end of the RAM
 *  free in all three images. */
#define CFG_BOOT_REQUEST_BYTES          16U
#define CFG_BOOT_REQUEST_ADDR           (CFG_MCU_RAM_BASE + CFG_MCU_RAM_SIZE - CFG_BOOT_REQUEST_BYTES)
#define CFG_BOOT_REQUEST_TEST           0x54455354UL        /**< Start the test firmware once. */
#define CFG_ADC_FULL_SCALE              4095U               /**< ADC3 resolution 12 bit. */
#define CFG_ADC_VREF_MV                 3400U               /**< Voltage on VREF+ (+3V3 rail, TP1305). */

/* ==========================================================================
 * C2. I2C1 bus devices
 * ========================================================================== */
#define CFG_EEPROM_I2C_ADDR             0x50U               /**< AT24C256C. */
#define CFG_EEPROM_SIZE_BYTES           32768U              /**< 256 kbit. */
#define CFG_EEPROM_PAGE_BYTES           64U                 /**< Page write size. */
#define CFG_EEPROM_WRITE_CYCLE_MS       5U                  /**< Write cycle time, maximum. */
#define CFG_MCP23017_I2C_ADDR           0x20U               /**< MCP23017 port expander. */
#define CFG_TCA9548A_I2C_ADDR           0x70U               /**< TCA9548A I2C switch. */
#define CFG_MPQ4242_I2C_ADDR            0x61U               /**< Every MPQ4242, each behind its own TCA9548A channel. */
/** Current-sense shunt of every PD port: R93, R115, R137, R159 = 12 mOhm
 *  (Isabellenhuette SMS-R012-1.0, 4-terminal). */
#define CFG_PD_SHUNT_UOHM               12000U
/** Shunt the current settings of the MPQ4242 are scaled for (RSENS = 10 mOhm,
 *  set in OTP). With CFG_PD_SHUNT_UOHM above it, the converter limits at
 *  setting x CFG_MPQ4242_RSENS_UOHM / CFG_PD_SHUNT_UOHM. */
#define CFG_MPQ4242_RSENS_UOHM          10000U
/** Voltage of PDO1 written with a stored profile (CTL_SYS17.VBUS_VOLTAGE):
 *  0 = 5.00 V, 1 = 5.05 V, 2 = 5.10 V, 3 = 5.15 V. 3 is the value the
 *  MPQ4242-0001 starts with, so a stored profile behaves like the factory
 *  profile; 5.00 V was tested with the Raspberry Pi 5 and made no difference. */
#define CFG_PD_PDO1_VOLTAGE_CODE        3U
#define CFG_RESET_PULSE_MS              2U                  /**< Low time applied to MCP_RESET and TCA_RST. */
#define CFG_RESET_RECOVERY_MS           5U                  /**< Wait after releasing MCP_RESET and TCA_RST. */

/* ==========================================================================
 * C3. MCP23017 pin assignment
 * ========================================================================== */
#define CFG_MCP_GPB_PD_ENABLE_MASK      0xFFU               /**< GPB0..7 = ENABLE_PORT1..8, active high. */
#define CFG_MCP_GPA_MUX_S0_BIT          7U                  /**< GPA7 = CD74HC4067 S0. */
#define CFG_MCP_GPA_MUX_S1_BIT          6U                  /**< GPA6 = CD74HC4067 S1. */
#define CFG_MCP_GPA_MUX_S2_BIT          5U                  /**< GPA5 = CD74HC4067 S2. */
#define CFG_MCP_GPA_MUX_S3_BIT          4U                  /**< GPA4 = CD74HC4067 S3. */
#define CFG_MCP_GPA_MUX_NEN_BIT         3U                  /**< GPA3 = CD74HC4067 /E, low = enabled. */
#define CFG_MCP_GPA_OUTPUT_MASK         0xF8U               /**< GPA7..3 are outputs, GPA2..0 are not used. */

/* ==========================================================================
 * C4. Analog multiplexer CD74HC4067 -> LMP7701 buffer -> PDB_ADC
 * ========================================================================== */
/** Multiplexer input of the VBUS divider of PD ports 1..8. 0xFF = not wired. */
#define CFG_MUX_CH_PD_VBUS              { 7U, 6U, 5U, 4U, 0xFFU, 0xFFU, 0xFFU, 0xFFU }
#define CFG_MUX_CH_VIN                  12U                 /**< Multiplexer input of the supply voltage divider. */
#define CFG_MUX_DIVIDER_NUM             11U                 /**< 100k / 10k divider: Vin = Vadc * 11. */
#define CFG_MUX_DIVIDER_DEN             1U
#define CFG_MUX_SETTLE_MS               30U                 /**< Settling time after a channel change. */

/* ==========================================================================
 * C5. ADC3 channel assignment and scaling
 * ========================================================================== */
#define CFG_ADC_CH_REF_1V25             4U                  /**< PE8  ADC3_IN4:  +1V25_REF. */
#define CFG_ADC_CH_INPUT_CURRENT        5U                  /**< PE9  ADC3_IN5:  INA190A1 input current. */
#define CFG_ADC_CH_VBUS_MGMT            9U                  /**< PE13 ADC3_IN9:  management USB-C VBUS. */
#define CFG_ADC_CH_PDB                  10U                 /**< PE14 ADC3_IN10: analog multiplexer output. */
#define CFG_ADC_CH_CAN_CURRENT          11U                 /**< PE15 ADC3_IN11: INA190A1 CAN supply current. */
#define CFG_SENSE_AMP_GAIN              25U                 /**< INA190A1 gain in V/V. */
#define CFG_INPUT_SHUNT_UOHM            1000U               /**< R196 || R197 = 2 mOhm || 2 mOhm. */
#define CFG_CAN_SHUNT_UOHM              12000U              /**< R226 = 12 mOhm (SMS-R012-1.0). */
#define CFG_VBUS_MGMT_DIV_TOP_OHM       3300U               /**< Management VBUS divider, upper resistor. */
#define CFG_VBUS_MGMT_DIV_BOTTOM_OHM    5100U               /**< Management VBUS divider, lower resistor. */

/* ==========================================================================
 * C6. I2C2 / SMBus: PAC1720 on the rear USB-A ports
 * ========================================================================== */
#define CFG_PAC1720_SMBUS_ADDR          0x4DU               /**< ADDR_SEL = 100 Ohm to GND. */
#define CFG_PAC_SHUNT_UOHM              20000U              /**< R183 / R184 = 20 mOhm. */
/** The 100 Ohm series resistors R179..R182 in the sense lines shift the
 *  reading by about -0.5 A. Correction added to every current reading in mA. */
#define CFG_PAC_CURRENT_OFFSET_MA       500
#define CFG_USBA_PORT_COUNT             2U                  /**< Rear USB-A power ports with AP22653 switches. */

/* ==========================================================================
 * C7. Ethernet PHY KSZ8081RNACA
 * ========================================================================== */
#define CFG_ETH_PHY_ADDR                0U                  /**< PHYAD[2:0] strapped low. */
#define CFG_ETH_PHY_ID1                 0x0022U             /**< PHY identifier 1. */
#define CFG_ETH_PHY_ID2                 0x1560U             /**< PHY identifier 2 without revision. */
#define CFG_ETH_PHY_ID2_MASK            0xFFF0U             /**< Revision nibble ignored. */
#define CFG_ETH_RST_PULSE_MS            10U                 /**< High time on ETH_nRST_MCU (BSS138 pulls the reset line low). */
/** Wait after releasing the reset: STM6719 reset time-out plus PHY start-up. */
#define CFG_ETH_RST_RECOVERY_MS         350U

/* ==========================================================================
 * C8. External flash W25Q128JVPIQ on XSPI1
 * ========================================================================== */
#define CFG_W25Q_JEDEC_MANUFACTURER     0xEFU               /**< Winbond. */
#define CFG_W25Q_JEDEC_MEMORY_TYPE      0x40U               /**< W25Q..JV-IQ. */
#define CFG_W25Q_JEDEC_CAPACITY         0x18U               /**< 128 Mbit. */
#define CFG_W25Q_SIZE_BYTES             0x1000000UL         /**< 16 MB. */
#define CFG_W25Q_SECTOR_BYTES           4096U               /**< Smallest erase unit. */
#define CFG_W25Q_BLOCK_BYTES            65536U              /**< 64 KB block erase unit. */
#define CFG_W25Q_PAGE_BYTES             256U                /**< Page program unit. */
#define CFG_W25Q_SECTOR_ERASE_MS        400U                /**< 4 KB sector erase, maximum. */
#define CFG_W25Q_BLOCK_ERASE_MS         2000U               /**< 64 KB block erase, maximum. */
#define CFG_W25Q_PAGE_PROGRAM_MS        3U                  /**< Page program, maximum. */

#if (CFG_MEAS_CHANNEL_BYTES % CFG_W25Q_SECTOR_BYTES) || (CFG_MEAS_BASE_ADDR % CFG_W25Q_SECTOR_BYTES)
#error "Measurement regions must align to erase sectors"
#endif
#if CFG_W25Q_SECTOR_BYTES != 4096U
#error "Measurement format requires 4 KiB sectors"
#endif

/* ==========================================================================
 * C9. Signal polarity of the MCU GPIOs
 *     1 = the function is active when the MCU pin is high.
 * ========================================================================== */
#define CFG_POL_ETH_RESET               1U                  /**< PB0 high holds the PHY in reset. */
#define CFG_POL_PHY_LINK_LED            1U                  /**< PB1 high lights the link LED. */
#define CFG_POL_MCP_RESET               0U                  /**< PB4 low holds the MCP23017 in reset. */
#define CFG_POL_TCA_RESET               0U                  /**< PC13 low holds the TCA9548A in reset. */
#define CFG_POL_USBA_ENABLE             1U                  /**< PD0/PD1 high enables the AP22653. */
#define CFG_POL_USBA_FAULT              0U                  /**< PD6/PD7 low = AP22653 fault. */
#define CFG_POL_PAC_ALERT               0U                  /**< PD5 low = PAC1720 alert. */
#define CFG_POL_USB_MGMT_ATTACHED       0U                  /**< PD9 low = host attached to the management USB-C port. */
#define CFG_POL_FAULT_HOST              0U                  /**< PD10 low = front USB-A switch (IC6) fault. */
#define CFG_POL_CAN_SUPPLY              1U                  /**< PD13 high switches the CAN connector supply on. */
#define CFG_POL_CAN_TERMINATION         1U                  /**< PE5 high connects the termination. */
#define CFG_POL_PGOOD                   1U                  /**< PE3 high = 3.3 V and 5 V rails good. */
#define CFG_POL_CAN_LINKDET             1U                  /**< PD14 high lights the CAN connector indicator. */

/* ########################################################################## */
/* #                                                                        # */
/* #  PART D - DERIVED VALUES AND CONSISTENCY CHECKS - DO NOT TOUCH         # */
/* #                                                                        # */
/* ########################################################################## */

#define CFG_STR_(x)                     #x
#define CFG_STR(x)                      CFG_STR_(x)
/** Firmware version as text, for example "1.0.0". */
#define CFG_FW_VERSION_STRING           CFG_STR(CFG_FW_VERSION_MAJOR) "." \
                                        CFG_STR(CFG_FW_VERSION_MINOR) "." \
                                        CFG_STR(CFG_FW_VERSION_PATCH)
/** Firmware version packed as 0x00MMmmpp. */
#define CFG_FW_VERSION_U32              (((uint32_t)CFG_FW_VERSION_MAJOR << 16) | \
                                         ((uint32_t)CFG_FW_VERSION_MINOR << 8)  | \
                                          (uint32_t)CFG_FW_VERSION_PATCH)

#define CFG_PD_PORT_MAX                 8U                  /**< Ports addressable by TCA9548A and MCP23017 port B. */
#define CFG_FWSTORE_SLOT_COUNT          (CFG_FWSTORE_SIZE / CFG_FWSTORE_SLOT_SIZE)

#if (CFG_PD_PORT_COUNT < 1U) || (CFG_PD_PORT_COUNT > CFG_PD_PORT_MAX)
#error "CFG_PD_PORT_COUNT must be 1..8"
#endif
#if (CFG_PD_CURRENT_SOURCE != CFG_PD_CURRENT_TOTAL) && (CFG_PD_CURRENT_SOURCE != CFG_PD_CURRENT_PORT)
#error "CFG_PD_CURRENT_SOURCE must be CFG_PD_CURRENT_TOTAL or CFG_PD_CURRENT_PORT"
#endif
#if (CFG_ADC_OVERSAMPLE < 1U) || (CFG_ADC_OVERSAMPLE > CFG_ADC_OVERSAMPLE_MAX) || \
    (CFG_SENSE_OVERSAMPLE < 1U) || (CFG_SENSE_OVERSAMPLE > CFG_ADC_OVERSAMPLE_MAX)
#error "CFG_ADC_OVERSAMPLE and CFG_SENSE_OVERSAMPLE must be 1..CFG_ADC_OVERSAMPLE_MAX"
#endif
#if (CFG_FWSTORE_BASE_ADDR + CFG_FWSTORE_SIZE) > CFG_W25Q_SIZE_BYTES
#error "The firmware store does not fit into the W25Q128JV"
#endif
#if (CFG_FWSTORE_SLOT_SIZE % CFG_W25Q_BLOCK_BYTES) != 0U
#error "CFG_FWSTORE_SLOT_SIZE must be a multiple of the 64 KB erase block"
#endif
/** Largest firmware image (without the image header). */
#define CFG_FW_IMAGE_MAX_BYTES          (CFG_PART_APP_SIZE - CFG_PART_DESCRIPTOR_BYTES)
/** Address the application is linked for. */
#define CFG_FW_LOAD_ADDRESS             (CFG_MCU_FLASH_BASE + CFG_PART_APP_OFFSET)
#if (CFG_PART_BOOT_SIZE + CFG_PART_APP_SIZE + CFG_PART_TEST_SIZE) != CFG_MCU_FLASH_SIZE
#error "the partitions must fill the MCU flash"
#endif
#if (CFG_PART_APP_OFFSET != CFG_PART_BOOT_SIZE) || (CFG_PART_TEST_OFFSET != (CFG_PART_APP_OFFSET + CFG_PART_APP_SIZE))
#error "the partitions must follow each other"
#endif
#if CFG_FWSTORE_SLOT_SIZE < (CFG_PART_APP_SIZE + CFG_W25Q_SECTOR_BYTES)
#error "A firmware slot must hold a full image, its header and the installation mark"
#endif
#if (CFG_MCU_FLASH_BANK_SIZE * 2U) != CFG_MCU_FLASH_SIZE
#error "The MCU flash is expected to consist of two equal banks"
#endif
#if (CFG_CAN_NODE_ID_DEFAULT < 1U) || (CFG_CAN_NODE_ID_DEFAULT > 127U)
#error "CFG_CAN_NODE_ID_DEFAULT must be 1..127"
#endif
#if (CFG_SETTINGS_ADDR_COPY_B + CFG_SETTINGS_AREA_SIZE) > CFG_EEPROM_SIZE_BYTES
#error "The settings copies do not fit into the EEPROM"
#endif

#endif /* CONFIG_H */
