#!/usr/bin/env python3
"""!
@file    snmp_client.py
@brief   PDNode-Mini - checks of the SNMP agent in the PC-side tests.

run_tests.py starts this script with the path of the compiled test program
test_snmp.c. The script starts that program, writes SNMP requests to its
standard input, one per line as hexadecimal text, and reads the response as
one line of hexadecimal text from its standard output. An empty line means
that the agent dropped the request. Requests are encoded and responses are
decoded here (BER, SNMPv1 and SNMPv2c); no SNMP library is used.

The device objects are addressed below 1.3.6.1.4.1.<enterprise>.<product>.
Both numbers are read from firmware/CONFIG.h (CFG_SNMP_ENTERPRISE_NUMBER and
CFG_SNMP_PRODUCT_ID).

Every check prints one line "PASS <name>" or "FAIL <name>"; a failed check
also prints the data it looked at. The last line is "failures: <count>".

Usage:
    python snmp_client.py <test program>
"""

import re
import subprocess
import sys
from pathlib import Path

CONFIG = Path(__file__).resolve().parent.parent.parent / "CONFIG.h"

# Object identifier of the system group (sysDescr, sysObjectID, sysUpTime, sysName).
SYSTEM = (1, 3, 6, 1, 2, 1, 1)

# PDU types.
PDU_GET = 0xA0
PDU_GETNEXT = 0xA1
PDU_RESPONSE = 0xA2
PDU_SET = 0xA3
PDU_GETBULK = 0xA5


def config_number(name: str) -> int:
    """!
    @brief  Read a numeric definition from CONFIG.h.
    @param  name  Name of the definition, for example CFG_SNMP_ENTERPRISE_NUMBER.
    @return Value of the definition. The script ends with an error message
            when the definition is not found.
    """
    text = CONFIG.read_text(encoding="utf-8", errors="replace")
    match = re.search(r"^[ \t]*#[ \t]*define[ \t]+" + name + r"[ \t]+\(?[ \t]*(0[xX][0-9a-fA-F]+|\d+)",
                      text, re.MULTILINE)
    if match is None:
        raise SystemExit(f"error: {name} not found in {CONFIG}")
    return int(match.group(1), 0)


def encode_length(length: int) -> bytes:
    """!
    @brief  Encode a BER length field: one byte below 128, otherwise 0x81 or
            0x82 followed by one or two length bytes.
    @param  length  Number of content bytes, 0..65535.
    @return Encoded length field.
    """
    if length < 128:
        return bytes([length])
    if length < 256:
        return bytes([0x81, length])
    return bytes([0x82, length >> 8, length & 255])


def tlv(tag: int, content: bytes) -> bytes:
    """!
    @brief  Build a BER element from tag, length and content.
    @param  tag      Tag byte.
    @param  content  Content bytes.
    @return Encoded element.
    """
    return bytes([tag]) + encode_length(len(content)) + content


def encode_integer(value: int, tag: int = 2) -> bytes:
    """!
    @brief  Encode a signed integer in the shortest two's complement form.
    @param  value  Value to encode.
    @param  tag    Tag byte, INTEGER when left out.
    @return Encoded element.
    """
    if value >= 0:
        size = max(1, (value.bit_length() + 8) // 8)
    else:
        size = max(1, ((~value).bit_length() + 8) // 8)
    return tlv(tag, value.to_bytes(size, "big", signed=True))


def encode_oid(oid: tuple) -> bytes:
    """!
    @brief  Encode an object identifier. The first two numbers share one byte;
            every further number is written in groups of 7 bits, the most
            significant group first, with bit 7 set in all groups but the last.
    @param  oid  Object identifier as a sequence of at least two numbers.
    @return Encoded element.
    """
    content = bytes([oid[0] * 40 + oid[1]])
    for number in oid[2:]:
        groups = [number & 127]
        number >>= 7
        while number:
            groups.append((number & 127) | 128)
            number >>= 7
        content += bytes(reversed(groups))
    return tlv(6, content)


def request(version: int, community: str, pdu: int, request_id: int, varbinds: list,
            field1: int = 0, field2: int = 0) -> bytes:
    """!
    @brief  Build an SNMP request message.
    @param  version     0 = SNMPv1, 1 = SNMPv2c.
    @param  community   Community string.
    @param  pdu         PDU type, one of the PDU_x constants.
    @param  request_id  Request identifier.
    @param  varbinds    List of (object identifier, encoded value); None as
                        value gives a NULL value.
    @param  field1      Second PDU field: error status, or non-repeaters in a
                        GetBulk request.
    @param  field2      Third PDU field: error index, or max-repetitions in a
                        GetBulk request.
    @return Encoded message.
    """
    variables = b"".join(tlv(0x30, encode_oid(oid) + (value if value is not None else tlv(5, b"")))
                         for oid, value in varbinds)
    body = tlv(pdu, encode_integer(request_id) + encode_integer(field1) + encode_integer(field2) +
               tlv(0x30, variables))
    return tlv(0x30, encode_integer(version) + tlv(4, community.encode()) + body)


def decode_tlv(data: bytes, index: int = 0) -> tuple:
    """!
    @brief  Decode the BER element that starts at an index.
    @param  data   Encoded data.
    @param  index  Index of the tag byte.
    @return Tuple (tag, content bytes, index of the byte behind the element).
    """
    tag = data[index]
    length = data[index + 1]
    index += 2
    if length & 128:
        count = length & 127
        length = int.from_bytes(data[index:index + count], "big")
        index += count
    return tag, data[index:index + length], index + length


def decode_all(data: bytes) -> list:
    """!
    @brief  Decode a series of BER elements.
    @param  data  Encoded elements, one behind the other.
    @return List of (tag, content bytes).
    """
    elements = []
    index = 0
    while index < len(data):
        tag, content, index = decode_tlv(data, index)
        elements.append((tag, content))
    return elements


def decode_oid(content: bytes) -> tuple:
    """!
    @brief  Decode the content of an object identifier element.
    @param  content  Content bytes.
    @return Object identifier as a tuple of numbers.
    """
    oid = [content[0] // 40, content[0] % 40]
    number = 0
    for byte in content[1:]:
        number = (number << 7) | (byte & 127)
        if not byte & 128:
            oid.append(number)
            number = 0
    return tuple(oid)


def decode_value(tag: int, content: bytes):
    """!
    @brief  Convert the value of a variable binding into a Python value.
    @param  tag      Tag byte of the value.
    @param  content  Content bytes of the value.
    @return int for INTEGER, Counter32, Gauge32 and TimeTicks; str for OCTET
            STRING and, in dotted form, for IpAddress; tuple for an object
            identifier; None for NULL; "noSuchObject", "noSuchInstance" or
            "endOfMibView" for the SNMPv2c exceptions; (tag, content) for
            any other tag.
    """
    if tag == 2:
        return int.from_bytes(content, "big", signed=True)
    if tag in (0x41, 0x42, 0x43):
        return int.from_bytes(content, "big")
    if tag == 4:
        return content.decode()
    if tag == 6:
        return decode_oid(content)
    if tag == 0x40:
        return ".".join(map(str, content))
    return {0x80: "noSuchObject", 0x81: "noSuchInstance", 0x82: "endOfMibView", 5: None}.get(tag, (tag, content))


def ask(agent: subprocess.Popen, message: bytes):
    """!
    @brief  Send a message to the agent and decode the response. A response
            that is not a well-formed SNMP response message ends the script
            with an AssertionError.
    @param  agent    Running test program.
    @param  message  Encoded request.
    @return None when the agent dropped the request, otherwise a dictionary:
            "ver" version, "rid" request identifier, "err" error status,
            "idx" error index, "vbs" list of (object identifier, value tag,
            value), "size" length of the response in bytes.
    """
    agent.stdin.write(message.hex() + "\n")
    agent.stdin.flush()
    line = agent.stdout.readline().strip()
    if not line:
        return None
    data = bytes.fromhex(line)
    tag, body, end = decode_tlv(data)
    assert tag == 0x30 and end == len(data), "outer"
    (_, version), (_, _community), (pdu_type, pdu) = decode_all(body)
    assert pdu_type == PDU_RESPONSE, "pdu type"
    (_, request_id), (_, error_status), (_, error_index), (_, variables) = decode_all(pdu)
    varbinds = []
    for _, varbind in decode_all(variables):
        (_, oid_content), (value_tag, value_content) = decode_all(varbind)
        varbinds.append((decode_oid(oid_content), value_tag, decode_value(value_tag, value_content)))
    return {
        "ver": int.from_bytes(version, "big"),
        "rid": int.from_bytes(request_id, "big", signed=True),
        "err": int.from_bytes(error_status, "big"),
        "idx": int.from_bytes(error_index, "big"),
        "vbs": varbinds,
        "size": len(data),
    }


def check(name: str, condition, info="") -> int:
    """!
    @brief  Print the result line of a check.
    @param  name       Name of the check.
    @param  condition  Result of the check; true = passed.
    @param  info       Data printed behind the name when the check failed.
    @return 0 when the check passed, 1 when it failed.
    """
    print(("PASS " if condition else "FAIL ") + name + ("" if condition else "  " + repr(info)))
    return 0 if condition else 1


def main() -> int:
    """!
    @brief  Entry point: start the test program named on the command line and
            run the checks: Get of the system group and of every value type,
            SNMPv2c exceptions and SNMPv1 errors, community handling, a walk
            with GetNext, GetBulk, Set with its error codes, malformed
            messages, the size limit of a response, values that are not
            available and the switch of the agent.
    @param  None
    @return Process exit code 0; failed checks are reported in the output.
    """
    device = (1, 3, 6, 1, 4, 1, config_number("CFG_SNMP_ENTERPRISE_NUMBER"), config_number("CFG_SNMP_PRODUCT_ID"))
    agent = subprocess.Popen([sys.argv[1]], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
    failures = 0

    r = ask(agent, request(1, "public", PDU_GET, 0x12345678,
                           [(SYSTEM + (1, 0), None), (SYSTEM + (3, 0), None), (SYSTEM + (2, 0), None),
                            (SYSTEM + (5, 0), None)]))
    failures += check("system group",
                      r["rid"] == 0x12345678 and r["err"] == 0 and
                      r["vbs"][0][2].startswith("DMT-Hardware PDNode-Mini") and r["vbs"][1][1:] == (0x43, 123400) and
                      r["vbs"][2][2] == device and r["vbs"][3][2] == "pdnode-mini", r)

    r = ask(agent, request(1, "public", PDU_GET, -5,
                           [(device + (1, 1, 0), None), (device + (2, 2, 0), None), (device + (3, 5, 4), None),
                            (device + (7, 2, 0), None), (device + (3, 2, 2), None)]))
    failures += check("typed values",
                      r["rid"] == -5 and [v[1:] for v in r["vbs"]] == [
                          (4, "PDNode-Mini"), (2, -300), (0x42, 3000000000), (0x40, "192.168.0.100"), (2, 1)], r)

    r = ask(agent, request(1, "public", PDU_GET, 1,
                           [(device + (9, 9, 0), None), (device + (3, 2, 9), None), (device + (8, 1, 0), None),
                            (SYSTEM + (1, 1), None)]))
    failures += check("v2c exceptions",
                      r["err"] == 0 and [v[2] for v in r["vbs"]] == [
                          "noSuchObject", "noSuchInstance", "noSuchObject", "noSuchInstance"], r)

    r = ask(agent, request(0, "public", PDU_GET, 1, [(device + (1, 1, 0), None), (device + (9, 9, 0), None)]))
    failures += check("v1 noSuchName", r["ver"] == 0 and r["err"] == 2 and r["idx"] == 2 and len(r["vbs"]) == 2, r)

    failures += check("wrong community dropped",
                      ask(agent, request(1, "nope", PDU_GET, 1, [(device + (1, 1, 0), None)])) is None)
    failures += check("set with read community dropped",
                      ask(agent, request(1, "public", PDU_SET, 1, [(device + (6, 1, 0), encode_integer(5))])) is None)

    # Walk through the whole MIB with GetNext.
    oid = (1, 3)
    walk = []
    for _ in range(60):
        r = ask(agent, request(1, "public", PDU_GETNEXT, 7, [(oid, None)]))
        next_oid, _, value = r["vbs"][0]
        if value == "endOfMibView":
            break
        walk.append(next_oid)
        oid = next_oid
    expected = [SYSTEM + (item, 0) for item in (1, 2, 3, 5)] + [device + suffix for suffix in [
        (1, 1, 0), (1, 5, 0), (2, 2, 0), (3, 2, 1), (3, 2, 2), (3, 2, 3), (3, 2, 4), (3, 5, 1), (3, 5, 2), (3, 5, 3),
        (3, 5, 4), (6, 1, 0), (7, 2, 0), (8, 3, 0)]]
    failures += check("walk order and content", walk == expected, walk)

    r = ask(agent, request(0, "public", PDU_GETNEXT, 7, [(device + (8, 3, 0), None)]))
    failures += check("v1 end of walk", r["err"] == 2 and r["idx"] == 1, r)

    r = ask(agent, request(1, "public", PDU_GETBULK, 9, [(SYSTEM + (1,), None), (device, None)], field1=1, field2=40))
    failures += check("getbulk",
                      r["err"] == 0 and r["vbs"][0][0] == SYSTEM + (1, 0) and
                      [v[0] for v in r["vbs"][1:15]] == expected[4:] and r["vbs"][15][2] == "endOfMibView" and
                      r["size"] <= 484, (len(r["vbs"]), r["size"]))

    r = ask(agent, request(1, "public", PDU_GETBULK, 9, [((1, 3), None), ((1, 3, 6, 1, 4), None)],
                           field1=0, field2=3))
    failures += check("getbulk two repeaters",
                      [v[0] for v in r["vbs"]] == [expected[0], expected[4], expected[1], expected[5], expected[2],
                                                   expected[6]], r["vbs"])

    r = ask(agent, request(1, "private", PDU_SET, 3,
                           [(device + (6, 1, 0), encode_integer(42)), (device + (1, 5, 0), tlv(4, b"Lab bench")),
                            (device + (3, 2, 2), encode_integer(0)),
                            (device + (7, 2, 0), tlv(0x40, bytes([10, 0, 0, 7])))]))
    failures += check("set accepted", r["err"] == 0 and len(r["vbs"]) == 4, r)

    r = ask(agent, request(1, "private", PDU_GET, 4,
                           [(device + (6, 1, 0), None), (device + (1, 5, 0), None), (device + (3, 2, 2), None),
                            (device + (7, 2, 0), None)]))
    failures += check("set took effect", [v[2] for v in r["vbs"]] == [42, "Lab bench", 0, "10.0.0.7"], r)

    r = ask(agent, request(1, "private", PDU_SET, 5, [(device + (6, 1, 0), encode_integer(200))]))
    failures += check("set wrongValue", r["err"] == 10 and r["idx"] == 1, r)

    r = ask(agent, request(1, "private", PDU_SET, 5, [(device + (6, 1, 0), tlv(4, b"x"))]))
    failures += check("set wrongType", r["err"] == 7, r)

    r = ask(agent, request(1, "private", PDU_SET, 5, [(device + (1, 1, 0), tlv(4, b"x"))]))
    failures += check("set notWritable", r["err"] == 17, r)

    r = ask(agent, request(0, "private", PDU_SET, 5, [(device + (6, 1, 0), encode_integer(200))]))
    failures += check("v1 set badValue", r["err"] == 3, r)

    failures += check("garbage dropped",
                      ask(agent, bytes([0x30, 0x82, 0xFF, 0xFF, 1, 2, 3])) is None and
                      ask(agent, b"\x30\x03\x02\x01") is None)

    many = [(device + (1, 1, 0), None)] * 40
    r = ask(agent, request(1, "public", PDU_GET, 6, many[:14]))
    failures += check("14 strings fit or tooBig", r["err"] in (0, 1) and r["size"] <= 484, r)

    # A value that is not available: pd.measured_current.
    r = ask(agent, request(1, "public", PDU_GET, 7, [(device + (3, 37, 1), None), (device + (3, 5, 1), None)]))
    failures += check("v2c value not available",
                      r["err"] == 0 and [v[2] for v in r["vbs"]] == ["noSuchInstance", 5000], r)
    r = ask(agent, request(0, "public", PDU_GET, 7, [(device + (3, 37, 1), None)]))
    failures += check("v1 value not available", r["err"] == 2 and r["idx"] == 1, r)
    r = ask(agent, request(1, "public", PDU_GETNEXT, 8, [(device + (3, 5, 4), None)]))
    failures += check("getnext passes over values that are not available",
                      r["err"] == 0 and r["vbs"][0][0] == device + (6, 1, 0), r)

    # The agent switched off: no answer, not even with the right community.
    r = ask(agent, request(1, "private", PDU_SET, 9, [(device + (8, 3, 0), encode_integer(0))]))
    failures += check("agent switched off by set", r["err"] == 0, r)
    failures += check("no answer while switched off",
                      ask(agent, request(1, "private", PDU_GET, 10, [(device + (1, 1, 0), None)])) is None)

    print("failures:", failures)
    agent.stdin.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
