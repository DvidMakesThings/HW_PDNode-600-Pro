/**
 * @file    cli.h
 * @brief   Command line interface on the USB-CDC console of the management
 *          port.
 *
 * Commands (see "help" on the console):
 * | Command              | Function                                         |
 * |----------------------|--------------------------------------------------|
 * | help                 | list of commands                                 |
 * | status               | summary of the device state                      |
 * | list [prefix]        | all parameters, or those starting with a prefix  |
 * | get <name>           | read a parameter, for example "get pd.voltage.2" |
 * | set <name> <value>   | write a parameter, for example "set pd.enable.2 0" |
 * | log                  | event log                                        |
 * | save                 | store pending settings now                       |
 * | reboot               | restart the device                               |
 * | factory              | restore factory settings and restart             |
 * | pdreg <port> <reg>   | read a register of a USB-PD controller           |
 * | passwd <password>    | set the password of the web interface            |
 * | auth on|off|status   | password protection of the web interface         |
 * | mfg serial <s> [rev] | store serial number and hardware revision        |
 * | mfg calstore         | store the active calibration as factory calibration |
 *
 * All device access goes through the parameter registry (services/param).
 */

#ifndef CLI_H
#define CLI_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Task function of the command line interface. Never returns.
 * @param  argument  Not used.
 * @return None
 */
void cli_task(void *argument);

#ifdef __cplusplus
}
#endif

#endif /* CLI_H */
