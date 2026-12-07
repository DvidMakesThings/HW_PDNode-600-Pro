# PDNode-Mini - Prometheus metrics

Endpoint: `GET http://<device>/metrics` on the web server port (80). Format: Prometheus text exposition format 0.0.4 (`Content-Type: text/plain; version=0.0.4; charset=utf-8`). Implementation: `api_metrics()` in `firmware/interfaces/http/http_server.c`.

A scrape reads the parameter registry, i.e. the results of the last measurement cycle of the power task (every 250 ms). It does not start a measurement and does not access hardware.

## 1. Naming rules

Every numeric, readable parameter of the application API is one metric. The rule is applied by the firmware to the whole parameter table, so a new parameter appears as a metric without further code.

| Rule | Detail |
|---|---|
| Name | `pdnode_` + parameter name with `.` replaced by `_` + unit suffix |
| Units | Base units. mV -> `_volts`, mA -> `_amperes`, mW -> `_watts`, ms -> `_seconds` (value / 1000, three decimals); s -> `_seconds`; % -> `_percent`; Mbit/s -> `_mbps`; bit/s -> `_bits_per_second`; ppm -> `_ppm`; permille -> `_permille`; B -> `_bytes` |
| Type | `counter` with suffix `_total` for parameters whose name ends in `_frames`, `_events`, `fault_count`, `_writes`, `recoveries`, `_dropped`, `i2c_errors` or `smbus_errors`; `gauge` for everything else |
| Label `port` | Per-port parameters, value 1..n |
| Label `slot` | Firmware slots, value = slot number + 1 |
| Label `channel` | Calibration channels, value 1..8 in the order of the Calibration specification |
| Label `flag` | History of the health flags (`sys.fault_count`, `sys.fault_set_time`, `sys.fault_clear_time`), value = bit number + 1 |
| Label `task` | Task list (`sys.task_stack_free`), value = position in the list, 1..n |
| Left out | Text and IPv4 parameters, secrets (SNMP communities), actions |
| Value not available | The sample is left out. A value that is not available is never exported as 0 |

Booleans are gauges with the values 0 and 1.

## 2. Additional metrics

| Metric | Type | Labels | Value |
|---|---|---|---|
| `pdnode_info` | gauge | `name`, `vendor`, `hw_version`, `fw_version`, `serial`, `label` | always 1; carries the identity as labels |
| `pdnode_health_flag` | gauge | `flag` | 1 while the condition is present, one sample per flag |

Values of the `flag` label: `pgood_low`, `vin_under`, `vin_over`, `pd_comm`, `pd_fault`, `usba_fault`, `usb_host_fault`, `expander`, `settings`, `ext_flash`, `ethernet`, `can_bus_off`, `usb_stack`, `power_monitor`, `adc`, `task_stalled`, `pd_profile`, `eeprom`, `phy`, `usba_limit`. Their meaning is defined in the Fault specification. The history metrics (`pdnode_sys_fault_count_total` and the two times) carry the bit number + 1 in the `flag` label, not the name; `pdnode_health_flag` is the metric with names. The same flags are available as one bit mask in `pdnode_sys_health`.

## 3. Metric list

The full list with type, unit, label and source parameter is section 3 of [parameter-reference.md](parameter-reference.md), generated from the parameter table. The metrics most used for monitoring:

| Subject | Metrics |
|---|---|
| Supply | `pdnode_in_voltage_volts`, `pdnode_in_current_amperes`, `pdnode_in_power_watts`, `pdnode_in_pgood` |
| PD ports (`port`), measured | `pdnode_pd_measured_voltage_volts`, `pdnode_pd_measured_age_seconds` |
| PD ports (`port`), reported by the controller | `pdnode_pd_enable`, `pdnode_pd_attached`, `pdnode_pd_comm_ok`, `pdnode_pd_pdo`, `pdnode_pd_pps`, `pdnode_pd_contract_voltage_volts`, `pdnode_pd_contract_current_amperes`, `pdnode_pd_contract_power_watts`, `pdnode_pd_sink_max_current_amperes`, `pdnode_pd_advertised_max_power_watts`, `pdnode_pd_fault`, `pdnode_pd_fault_events_total`, `pdnode_pd_profile_state` |
| USB-A ports (`port`), measured | `pdnode_usba_enable`, `pdnode_usba_fault`, `pdnode_usba_voltage_volts`, `pdnode_usba_current_amperes`, `pdnode_usba_power_watts`, `pdnode_usba_limit_status`, `pdnode_usba_limit_events_total`, `pdnode_usba_fault_events_total` |
| CAN | `pdnode_can_supply`, `pdnode_can_termination`, `pdnode_can_current_amperes`, `pdnode_can_power_watts`, `pdnode_can_peer`, `pdnode_can_bus_off`, `pdnode_can_rx_frames_total`, `pdnode_can_tx_frames_total`, `pdnode_can_rx_errors`, `pdnode_can_tx_errors`, `pdnode_can_recoveries_total`, `pdnode_can_rx_dropped_total`, `pdnode_can_active_nominal_bitrate_bits_per_second` |
| Network | `pdnode_net_link`, `pdnode_net_speed_mbps` |
| System | `pdnode_sys_uptime_seconds`, `pdnode_sys_health`, `pdnode_sys_health_history`, `pdnode_sys_fault_count_total` (`flag`), `pdnode_sys_reset_cause`, `pdnode_sys_heap_free_bytes`, `pdnode_sys_heap_min_free_bytes`, `pdnode_sys_task_stack_free_bytes` (`task`), `pdnode_sys_i2c_errors_total`, `pdnode_sys_smbus_errors_total`, `pdnode_sys_unsaved`, `pdnode_sys_restart_required` |
| Firmware update | `pdnode_fw_state`, `pdnode_fw_progress_percent`, `pdnode_fw_result` |

## 4. Semantics to be aware of

- **Measured and reported values have different names.** `pdnode_pd_measured_voltage_volts` is the VBUS voltage measured by the board. `pdnode_pd_contract_voltage_volts`, `pdnode_pd_contract_current_amperes` and `pdnode_pd_contract_power_watts` describe the contract the controller negotiated; they are not measurements and say nothing about the load. `pdnode_pd_sink_max_current_amperes` is a current the sink asked for.
- **PD port current and power are not measured on hardware 1.0.0.** The MPQ4242 has no output current register and the board has no current sensor in the USB-C outputs. The metrics `pdnode_pd_measured_current_amperes` and `pdnode_pd_measured_power_watts` exist in the list but have no samples. The measured power of the unit is `pdnode_in_power_watts`.
- **Validity.** A value whose source does not answer has no sample; it is not exported as 0. A query therefore sees a gap, and `absent()` can be used to alarm on it. `pdnode_pd_comm_ok{port="n"}` and `pdnode_health_flag{flag="pd_comm"|"power_monitor"|"adc"|"expander"}` name the cause.
- **`pdnode_can_power_watts`** is calculated from the supply voltage and the CAN supply current; the connector voltage itself is not measured.
- **`pdnode_cal_raw` / `pdnode_cal_value`** are in mV or mA depending on the channel and carry no unit suffix.
- **Counters** restart at 0 with the device.

## 5. Access

The endpoint is switched with `net.metrics` (default 1). While it is 0 the request is answered with `404 Not Found`.

While the password protection of the web interface is off, the endpoint is open. While it is on, the endpoint answers `401` with `WWW-Authenticate: Basic` unless the request carries

- HTTP Basic authorization with the web password (any user name), or
- the session cookie of a web login.

Scrape configuration:

```yaml
scrape_configs:
  - job_name: pdnode
    metrics_path: /metrics
    static_configs:
      - targets: ['pdnode-mini.local:80']
    basic_auth:              # only when the password protection is on
      username: prometheus
      password: <web password>
```

The connection is plain HTTP; with Basic authorization the password crosses the network unencrypted. After a wrong password further attempts are refused for 2 s.

## 6. Example output

```
# HELP pdnode_info Device identity.
# TYPE pdnode_info gauge
pdnode_info{name="PDNode-Mini",vendor="DMT-Hardware",hw_version="1.0.0",fw_version="1.0.0",serial="...",label="Rack 3"} 1
# HELP pdnode_health_flag Health flags, 1 = condition present.
# TYPE pdnode_health_flag gauge
pdnode_health_flag{flag="pgood_low"} 0
pdnode_health_flag{flag="vin_under"} 0
...
# HELP pdnode_pd_measured_voltage_volts Parameter pd.measured_voltage.
# TYPE pdnode_pd_measured_voltage_volts gauge
pdnode_pd_measured_voltage_volts{port="1"} 20.007
pdnode_pd_measured_voltage_volts{port="2"} 5.012
# HELP pdnode_pd_fault_events_total Parameter pd.fault_events.
# TYPE pdnode_pd_fault_events_total counter
pdnode_pd_fault_events_total{port="1"} 0
```

The numbers in this example are illustrative.
