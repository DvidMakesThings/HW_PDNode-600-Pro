/**
 * @file   diagnostics.js
 * @brief  Advanced diagnostics page of the PDNode-Mini web interface. It holds the low-level information in
 *         views that are selected with buttons: device identification, fault history, the complete state of
 *         the ports, the interfaces, register read-out, event log and the list of all parameters. Only the
 *         parameters of the view that is shown are requested.
 */
'use strict';

/** Texts of the bits in usba.limit_status. */
const LIMITS = ['voltage above limit', 'voltage below limit', 'current above limit', 'current below limit'];
/** Texts of the bits in sys.reset_cause. */
const RESET_CAUSES = ['power-on', 'reset pin', 'software', 'watchdog', 'low-power entry'];
/** Texts of the bits in pd.temp_warning. */
const TEMP_WARNINGS = ['warning 1', 'warning 2'];
/** Texts of the bits in pd.input_low. */
const INPUT_LOW = ['below threshold 1', 'below threshold 2'];
/** Rows of the System card on the Diagnostics page: [label, parameter name, texts of the bits]. */
const DIAG_SYS = [['Reset cause', 'sys.reset_cause', RESET_CAUSES], ['Watchdog enabled', 'sys.watchdog'],
  ['I2C errors', 'sys.i2c_errors'], ['SMBus errors', 'sys.smbus_errors']];
/** Rows of the USB-C PD table on the Diagnostics page: [label, parameter name, texts of the bits]. */
const DIAG_PD = [['Controller', 'pd.controller'], ['Controller answers', 'pd.comm_ok'],
  ['Enable output on (read back)', 'pd.state'], ['Device attached', 'pd.attached'],
  ['Selected object', 'pd.pdo'], ['PPS contract', 'pd.pps'], ['Contract voltage', 'pd.contract_voltage'],
  ['Contract current', 'pd.contract_current'], ['Contract power', 'pd.contract_power'],
  ['Current requested with capability mismatch', 'pd.sink_max_current'],
  ['Output voltage register (setting)', 'pd.vout_register'], ['Measured voltage', 'pd.measured_voltage'],
  ['Measured current', 'pd.measured_current'], ['Measured power', 'pd.measured_power'],
  ['Age of the measurement', 'pd.measured_age'], ['Current limit active', 'pd.current_limit'],
  ['Fault', 'pd.fault'], ['Fault events', 'pd.fault_events'], ['Last fault: registers', 'pd.fault_registers'],
  ['Last fault: phase', 'pd.fault_phase'], ['Last fault: VBUS', 'pd.fault_vbus'],
  ['Last fault: uptime', 'pd.fault_time'], ['Last fault: settings', 'pd.fault_setpoint'],
  ['Cable for 5 A', 'pd.cable_5a'],
  ['Capability mismatch', 'pd.mismatch'], ['Plug flipped', 'pd.plug_flipped'],
  ['Over-temperature warning', 'pd.temp_warning', TEMP_WARNINGS], ['NTC event', 'pd.ntc_event'],
  ['Input voltage low', 'pd.input_low', INPUT_LOW], ['Short to supply', 'pd.short_to_supply'],
  ['Status registers', 'pd.status_raw'], ['Age of the status', 'pd.age'],
  ['Profile written since the start', 'pd.profile_writes']];
/** Rows of the USB-A table on the Diagnostics page: [label, parameter name, texts of the bits]. */
const DIAG_UA = [['Enable output on (read back)', 'usba.state'], ['Fault output of the switch', 'usba.fault'],
  ['Fault events', 'usba.fault_events'], ['Measured voltage', 'usba.voltage'], ['Measured current', 'usba.current'],
  ['Measured power', 'usba.power'], ['Age of the measurement', 'usba.age'],
  ['Limits', 'usba.limit_status', LIMITS], ['Limit events', 'usba.limit_events'],
  ['Full scale of the current measurement', 'usba.full_scale'],
  ['Monitor configuration written', 'usba.config_applied']];
/** Texts of the USB roles in usb.role. */
const USB_ROLES = ['stopped', 'device (management port)', 'host (front port)'];
/** Letters of the log levels 0..2; also the class names of the log lines. */
const LOG_LEVELS = 'IWE';
/** Views of the page: name, title and the parameters the view shows. */
const DIAG_VIEWS = [
  ['system', 'Device', ['sys.reset_cause,watchdog,i2c_errors,smbus_errors,uptime,fw_version,hw_version,serial',
    'net.mac,hostname', 'fw.boot_version']],
  ['faults', 'Fault history', ['sys.fault_*']],
  ['ports', 'Ports', ['pd.*', 'usba.*']],
  ['interfaces', 'Interfaces', ['can.*', 'usb.*']],
  ['registers', 'Registers', []],
  ['log', 'Event log', []],
  ['params', 'Parameters', []]];
/** Rows of the Device card: [label, parameter name]. */
const DIAG_DEVICE = [['Firmware version', 'sys.fw_version'], ['Bootloader version', 'fw.boot_version'],
  ['Hardware revision', 'sys.hw_version'], ['Serial number', 'sys.serial'], ['Host name', 'net.hostname'],
  ['MAC address', 'net.mac']];
/** Name of the view that is shown. */
let diagView = 'system';
/** Descriptions of all parameters; read when the Parameters view is opened for the first time. */
let meta = [];

/**
 * @brief  Build the rows of the table of automation data definitions in the Parameters view: one row per parameter
 *         with its name, unit, access, number of instances, its group and item bytes on CAN and its numbers
 *         below the device prefix in the SNMP tree. The table is built from the parameter descriptions of the
 *         device, so it always matches the firmware.
 * @param  None
 * @return HTML text of the table rows.
 */
function automationRowsHtml() {
  let html = '<tr><th>Name</th><th>Unit</th><th>Access</th><th>Instances</th><th>CAN group, item</th>' +
    '<th>SNMP</th></tr>';
  meta.forEach(item => {
    const group = item.id >> 8;
    const number = item.id & 255;
    let access = 'read';
    if (item.flags & FLAG_ACTION) {
      access = 'action';
    } else if (item.flags & FLAG_WRITE) {
      access = item.flags & FLAG_READ ? 'read, write' : 'write';
    }
    const snmp = item.flags & FLAG_NOSNMP ? '-' : '.' + group + '.' + number + (item.count ? '.&lt;n&gt;' : '.0');
    html += '<tr><td>' + item.name + '</td><td>' + item.unit + '</td><td>' + access + '</td><td>' +
      (item.count ? '1..' + item.count : '-') + '</td><td>' + group + ', ' + number + '</td><td>' + snmp + '</td></tr>';
  });
  return html;
}

/**
 * @brief  Read the registers of the device selected in the Registers view and show them as hexadecimal numbers,
 *         eight registers per line, each as address and content. A register that could not be read is shown
 *         as "--". A failed request is reported.
 * @param  None
 * @return Promise without a value.
 */
async function readRegisters() {
  try {
    const reply = await api('/api/registers?dev=' + byId('dDev').value);
    if (!reply.regs) {
      showToast(reply.error, true);
      return;
    }
    const digits = reply.dev == 'phy' ? 4 : 2;
    let text = '';
    reply.regs.forEach((pair, position) => {
      text += formatHex(pair[0], 2) + ':' + (pair[1] === null ? '-'.repeat(digits) : formatHex(pair[1], digits)) +
        (position % 8 == 7 ? '\n' : '   ');
    });
    byId('dRegs').textContent = text;
  } catch (error) {
    if (error.message != 'login') {
      showToast('Registers could not be read', true);
    }
  }
}

/**
 * @brief  Read the event log from the device and show it with the newest entry first. A line holds the sequence
 *         number, the uptime, the level letter and the text. A failed request is reported.
 * @param  None
 * @return Promise without a value.
 */
async function loadLog() {
  try {
    const entries = await api('/api/log');
    const box = byId('log');
    box.innerHTML = '';
    for (const entry of entries.slice().reverse()) {
      const line = document.createElement('div');
      const level = LOG_LEVELS[entry.level] || 'I';
      line.className = level;
      line.textContent = String(entry.seq).padStart(5) + '  ' + formatUptime(entry.t).padStart(14) + '  ' + level +
        '  ' + entry.text;
      box.appendChild(line);
    }
  } catch (error) {
    showToast('Log could not be read', true);
  }
}

/**
 * @brief  Show a view: mark its button, show its elements and read its data. The event log is read when its
 *         view is opened, the parameter list when its view is opened for the first time.
 * @param  name  Name of the view, see DIAG_VIEWS.
 * @return Promise without a value.
 */
async function diagShow(name) {
  diagView = name;
  for (const button of byId('dgSel').children) {
    button.classList.toggle('sel', button.dataset.view == name);
  }
  for (const view of DIAG_VIEWS) {
    byId('dg-' + view[0]).hidden = view[0] != name;
  }
  if (name == 'log') {
    loadLog();
  } else if (name == 'params' && !meta.length) {
    try {
      meta = await api('/api/meta');
      byId('autoCount').textContent = meta.length;
      byId('tAuto').innerHTML = automationRowsHtml();
    } catch (error) {
      showToast('The parameter list could not be read', true);
    }
  }
  refresh();
}

/**
 * @brief  Click handler of a view button. Shows the view named in the data-view attribute.
 * @param  event  Click event of the button.
 * @return None
 */
function onDiagSelect(event) {
  diagShow(event.currentTarget.dataset.view);
}

/**
 * @brief  Create the elements of the page: the view buttons and the elements of every view.
 * @param  root  Element of the page.
 * @return None
 */
function diagBuild(root) {
  const table = (id, head) => '<div class="scroll"><table>' + (head ? '<thead><tr>' + head.map(text => '<th>' +
    text + '</th>').join('') + '</tr></thead><tbody id="' + id + '"></tbody>' : '<tbody id="' + id + '"></tbody>') +
    '</table></div>';
  let devices = '';
  for (let number = 1; number <= params['pd.count']; number++) {
    devices += '<option value="pd' + number + '">' + portLabel('pd', number) + ' controller (MPQ4242)</option>';
  }
  devices += '<option value="pac">USB-A power monitor (PAC1720)</option><option value="phy">Ethernet PHY</option>';
  root.innerHTML = '<div class="btns" id="dgSel" style="margin-top:0">' + DIAG_VIEWS.map(view =>
    '<button class="btn" data-view="' + view[0] + '">' + view[1] + '</button>').join('') + '</div>' +
    '<div id="dg-system" style="margin-top:14px"><div class="grid two"><div>' +
    cardHtml('Device', '<div class="row"><span>Microcontroller</span><span class="mono">STM32C5A3VGT6</span></div>' +
      rowsHtml('ddR', DIAG_DEVICE) + '<div class="row"><span>Uptime</span><span class="mono" id="dgUp">-</span></div>') +
    '</div>' + cardHtml('State', rowsHtml('dsR', DIAG_SYS)) + '</div></div>' +
    '<div id="dg-faults" style="margin-top:14px">' + cardHtml('Faults since the start', '<div class="note">Active: ' +
      'the condition is present now. Occurred: it was present since the start or since the history was cleared ' +
      'and has gone away by itself; nothing needs to be done unless it comes back.</div>' + table('dFaults',
      ['Fault', 'State', 'Times', 'Last set (uptime)', 'Last cleared (uptime)']) + '<div class="btns">' +
      '<button class="btn" data-act="sys.clear_fault_history" data-confirm="Clear the fault history? Active faults ' +
      'stay listed.">Clear history</button></div>') + '</div>' +
    '<div id="dg-ports" style="margin-top:14px">' + cardHtml('PD ports', '<div class="scroll"><table id="tPd">' +
      '</table></div>') + cardHtml('USB-A ports', '<div class="scroll"><table id="tUa"></table></div>') + '</div>' +
    '<div id="dg-interfaces" style="margin-top:14px"><div class="grid two">' + cardHtml('CAN', table('dCan')) +
    cardHtml('USB', table('dUsb')) + '</div></div>' +
    '<div id="dg-registers" style="margin-top:14px">' + cardHtml('Register read-out', '<div class="hint" ' +
      'style="margin-bottom:12px">Hexadecimal register contents. Registers that a device clears when they are ' +
      'read are shown as the firmware read them last.</div><select id="dDev">' + devices + '</select> ' +
      '<button class="btn" id="dRead">Read</button><div id="dRegs"></div>') + '</div>' +
    '<div id="dg-log" style="margin-top:14px"><div class="card"><div class="sec"><h2>Event log</h2>' +
    '<button class="btn" id="lRef">Refresh</button></div><div id="log"></div></div></div>' +
    '<div id="dg-params" style="margin-top:14px">' + cardHtml('Parameters', '<div class="hint" ' +
      'style="margin-bottom:8px">Every value of the unit is one parameter with the same name and number on all ' +
      'interfaces. USB command line and web API: the name, with the port number appended (pd.enable.2). CAN: the ' +
      'bytes group and item. SNMP: 1.3.6.1.4.1.&lt;enterprise&gt;.&lt;product&gt; followed by the numbers of the ' +
      'table. Prometheus: /metrics. Number of parameters: <span id="autoCount">-</span>.</div>' +
      '<div class="scroll"><table id="tAuto"></table></div>') + '</div>';
  for (const button of byId('dgSel').children) {
    button.onclick = onDiagSelect;
  }
  byId('dRead').onclick = readRegisters;
  byId('lRef').onclick = loadLog;
  diagShow(diagView);
}

/**
 * @brief  Fill a table body with rows of a label and a value.
 * @param  id    Id of the table body.
 * @param  rows  Array of [label, text] pairs.
 * @return None
 */
function diagFill(id, rows) {
  byId(id).innerHTML = rows.map(row => '<tr><td>' + row[0] + '</td><td class="mono">' + escapeHtml(String(row[1])) +
    '</td></tr>').join('');
}

/**
 * @brief  Show the Device view: identification and the rows of DIAG_SYS.
 * @param  None
 * @return None
 */
function diagRenderSystem() {
  renderRows('ddR', DIAG_DEVICE, 0);
  renderRows('dsR', DIAG_SYS, 0);
  byId('dgUp').textContent = formatUptime(params['sys.uptime']);
}

/**
 * @brief  Show the Fault history view. Active faults come first, then faults that occurred since the start, then
 *         the others. Every fault shows what it means and, once it occurred, the cause the device recorded the
 *         last time (which port, what happened). A time the device reports as not available is shown as "-".
 * @param  None
 * @return None
 */
function diagRenderFaults() {
  const rows = [];
  params['sys.fault_name'].forEach((name, bit) => {
    if (name) {
      const active = !!(params['sys.health'] & (1 << bit));
      const count = params['sys.fault_count'][bit];
      rows.push({ bit, name, active, count, rank: active ? 0 : count ? 1 : 2 });
    }
  });
  rows.sort((a, b) => a.rank - b.rank || a.bit - b.bit);
  let html = '';
  for (const row of rows) {
    const detail = (params['sys.fault_detail'] || [])[row.bit] || '';
    const state = row.active ? '<span class="pill bad">active</span>' : row.count ?
      '<span class="pill warn">occurred</span>' : '<span class="pill">never</span>';
    html += '<tr class="' + (row.rank == 2 ? 'quiet' : '') + '"><td><b>' + escapeHtml(HEALTH[row.bit] || row.name) +
      '</b>' + (row.count && detail ? '<div class="cause">' + (row.active ? 'Cause: ' : 'Last cause: ') +
      escapeHtml(detail) + '</div>' : '') + '<div class="hint">' + (HEALTH_INFO[row.bit] || '') + '</div></td><td>' +
      state + '</td><td class="mono">' + row.count + '</td><td class="mono">' +
      formatOrDash(params['sys.fault_set_time'][row.bit], formatUptime) + '</td><td class="mono">' +
      formatOrDash(params['sys.fault_clear_time'][row.bit], formatUptime) + '</td></tr>';
  }
  byId('dFaults').innerHTML = html;
}

/**
 * @brief  Show the Interfaces view: the complete state of the CAN interface (address, frame format, bit rates and
 *         sample points in use, bus state, counters, connector supply, termination) and of the USB interface.
 * @param  None
 * @return None
 */
function diagRenderInterfaces() {
  const value = name => params['can.' + name];
  let bus = 'active';
  if (value('bus_off')) {
    bus = 'bus-off';
  } else if (value('error_passive')) {
    bus = 'error passive';
  } else if (value('error_warning')) {
    bus = 'error warning';
  }
  diagFill('dCan', [['Node address', value('node_id')],
    ['Transmit format', value('tx_fd') ? 'CAN FD, ' + (value('tx_brs') ? 'with' : 'without') +
      ' bit-rate switching' : 'Classic CAN'],
    ['Bit rates in use (nominal / data)', value('active_nominal_bitrate') + ' / ' + value('active_data_bitrate') +
      ' bit/s' + (value('bitrate_fallback') ? ' (stored rate not possible, generated timing used)' : '')],
    ['Sample points (nominal / data)', (value('nominal_sample_point') / 10).toFixed(1) + ' / ' +
      (value('data_sample_point') / 10).toFixed(1) + ' %'],
    ['Bus state', bus], ['CAN device detected', value('peer') ? 'yes' : 'no'],
    ['Frames RX / TX', value('rx_frames') + ' / ' + value('tx_frames')],
    ['Error counters TX / RX', value('tx_errors') + ' / ' + value('rx_errors')],
    ['Bus-off recoveries / dropped RX frames', value('recoveries') + ' / ' + value('rx_dropped')],
    ['Connector supply requested / output read back', (value('supply') ? 'on' : 'off') + ' / ' +
      (value('supply_state') ? 'on' : 'off')],
    ['Termination requested / output read back', (value('termination') ? 'on' : 'off') + ' / ' +
      (value('termination_state') ? 'on' : 'off')],
    ['Supply current (measured)', formatOrDash(value('current'), formatAmp)],
    ['Supply power (calculated from the input voltage)', formatOrDash(value('power'), formatWatt)]]);
  diagFill('dUsb', [['Role', USB_ROLES[params['usb.role']] || '-'],
    ['Management port VBUS', formatOrDash(params['usb.mgmt_vbus'], formatVolt)],
    ['Console (CDC)', params['usb.console'] ? 'open' : 'closed'],
    ['Memory stick', params['usb.stick'] ? 'mounted' : 'none'],
    ['Front port power switch', params['usb.front_fault'] ? 'fault' : 'ok']]);
}

/**
 * @brief  Show the values of the view that is selected. The Registers, Event log and Parameters views are filled
 *         by their own requests.
 * @param  None
 * @return None
 */
function diagRender() {
  if (diagView == 'system') {
    diagRenderSystem();
  } else if (diagView == 'faults') {
    diagRenderFaults();
  } else if (diagView == 'ports') {
    renderParamTable(byId('tPd'), DIAG_PD, params['pd.name'].map((name, index) => portLabel('pd', index + 1)));
    renderParamTable(byId('tUa'), DIAG_UA, params['usba.name'].map((name, index) => portLabel('usba', index + 1)));
  } else if (diagView == 'interfaces') {
    diagRenderInterfaces();
  }
}

registerPage('diagnostics', { period: 2000, needs: () => DIAG_VIEWS.find(view => view[0] == diagView)[2],
  build: diagBuild, render: diagRender });
