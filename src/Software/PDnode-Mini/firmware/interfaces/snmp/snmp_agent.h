/**
 * @file    snmp_agent.h
 * @brief   SNMP agent (SNMPv1 and SNMPv2c: Get, GetNext, GetBulk, Set).
 *
 * MIB
 * ---
 *  - 1.3.6.1.2.1.1.{1,2,3,5}.0  sysDescr, sysObjectID, sysUpTime, sysName
 *  - 1.3.6.1.4.1.<CFG_SNMP_ENTERPRISE_NUMBER>.<CFG_SNMP_PRODUCT_ID>.<group>.<item>.<instance>
 *    Every readable parameter of the registry (services/param). Group and
 *    item are the two bytes of the parameter identifier; the instance is 0
 *    for single values and the port number for per-port values.
 *
 * | Parameter type | SNMP type    |
 * |----------------|--------------|
 * | bool, i32      | INTEGER      |
 * | u32            | Gauge32      |
 * | string         | OCTET STRING |
 * | IPv4 address   | IpAddress    |
 *
 * Reading needs the read or the write community, writing the write
 * community (snmp.community_ro / snmp.community_rw). Parameters marked
 * secret - the communities themselves - cannot be read through SNMP.
 * A Set request with several variables is applied variable by variable;
 * it is not rolled back when a later variable is rejected.
 */

#ifndef SNMP_AGENT_H
#define SNMP_AGENT_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief  Task function of the SNMP agent. Never returns.
 * @param  argument  Not used.
 * @return None
 */
void snmp_agent_task(void *argument);

#ifdef __cplusplus
}
#endif

#endif /* SNMP_AGENT_H */
