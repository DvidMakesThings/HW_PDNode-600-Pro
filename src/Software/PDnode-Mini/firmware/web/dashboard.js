/**
 * @file   dashboard.js
 * @brief  Dashboard page of the PDNode-Mini web interface: supply input, status, the USB-C and USB-A outputs with
 *         their switches and large voltage, current and power values, and the state and switches of the CAN and
 *         USB interfaces. Measured values and the values of a negotiated contract are shown apart; a value that
 *         is not available is shown as "--" and never as 0.
 */
'use strict';

/** Parameters the dashboard shows. */
const DASH_LISTS = ['in.voltage,current,power,pgood', 'net.link,active_ip,speed,hostname',
  'pd.name,enable,present,comm_ok,attached,pps,pdo,measured_*,contract_*,current_limit,mismatch,temp_warning,' +
  'profile_state,fault,fault_state',
  'usba.name,enable,voltage,current,power,fault,fault_state,limit_status,monitor_ok',
  'can.supply*,termination*,current,power,bus_off,error_*,peer', 'usb.role,stick,front_fault'];
/** Texts of the USB roles in usb.role. */
const DASH_USB_ROLES = ['inactive', 'management port', 'front port'];

/**
 * @brief  Build the HTML of one large value with its unit.
 * @param  id    Id of the element that shows the number.
 * @param  unit  Unit text.
 * @return HTML text.
 */
function dashReadoutHtml(id, unit) {
  return '<div><span class="num" id="' + id + '">--</span><span class="unit">' + unit + '</span></div>';
}

/**
 * @brief  Build the HTML of the card of one output: status dot, name, switch, voltage, current and power, a state
 *         line and status labels. The ids of the elements are the kind, the port number and D, N, S, V, A, W, H
 *         or T.
 * @param  kind    'dpd' for a USB-C output, 'dua' for a USB-A output.
 * @param  number  Port number, starting at 1.
 * @return HTML text of the card.
 */
function dashOutputHtml(kind, number) {
  const id = kind + number;
  return '<div class="card"><div class="phead"><span class="dot" id="' + id + 'D"></span><span class="pname" id="' +
    id + 'N"></span><div class="sw" id="' + id + 'S"></div></div><div class="readout">' +
    dashReadoutHtml(id + 'V', 'V') + dashReadoutHtml(id + 'A', 'A') + dashReadoutHtml(id + 'W', 'W') +
    '</div><div class="hint" id="' + id + 'H"></div><div class="tags" id="' + id + 'T"></div></div>';
}

/**
 * @brief  Create the elements of the dashboard.
 * @param  root  Element of the page.
 * @return None
 */
function dashBuild(root) {
  let pd = '';
  let usba = '';
  for (let number = 1; number <= params['pd.count']; number++) {
    pd += dashOutputHtml('dpd', number);
  }
  for (let number = 1; number <= params['usba.count']; number++) {
    usba += dashOutputHtml('dua', number);
  }
  root.innerHTML = '<div class="grid tiles"><div class="card"><div class="label"><span class="dot" id="dInD"></span>' +
    'Supply input</div><div class="readout main">' + dashReadoutHtml('dInV', 'V') + dashReadoutHtml('dInA', 'A') +
    dashReadoutHtml('dInW', 'W') + '</div><div class="hint" id="dInH"></div></div>' +
    '<div class="card"><div class="label"><span class="dot" id="dSysD"></span>Status</div>' +
    '<div class="value" id="dSysV">-</div><div class="hint" id="dSysH"></div>' +
    '<div class="row" style="margin-top:8px"><span>Network address</span><span class="mono" id="dNetA">-</span></div>' +
    '<div class="row"><span>Network link</span><span class="pill" id="dNetL">-</span></div></div></div>' +
    '<div class="sec"><h2>USB-C outputs</h2></div><div class="note">Voltage is measured at the output. Current ' +
    'and power of a USB-C output are not measured on this hardware revision; the negotiated contract is shown ' +
    'below the values and is not a measurement.</div><div class="grid ports">' + pd + '</div>' +
    '<div class="sec"><h2>USB-A outputs</h2></div><div class="grid ports">' + usba + '</div>' +
    '<div class="sec"><h2>Interfaces</h2></div><div class="grid two">' +
    cardHtml('CAN', '<div class="row"><span>Bus</span><span class="pill" id="dCanB">-</span></div>' +
      '<div class="row"><span>Device on the bus</span><span class="pill" id="dCanP">-</span></div>' +
      switchRowHtml('Connector supply', 'can.supply') +
      '<div class="row"><span>Connector supply output</span><span class="mono" id="dCanS">-</span></div>' +
      switchRowHtml('Termination 120 &Omega;', 'can.termination') +
      '<div class="row"><span>Termination</span><span class="pill" id="dCanT">-</span></div>') +
    cardHtml('USB', '<div class="row"><span>Active port</span><span class="pill" id="dUsbR">-</span></div>' +
      '<div class="row"><span>Memory stick</span><span class="pill" id="dUsbS">-</span></div>' +
      '<div class="row"><span>Front port supply</span><span class="pill" id="dUsbF">-</span></div>') + '</div>';
}

/**
 * @brief  Show the supply input and the status tile.
 * @param  None
 * @return None
 */
function dashRenderSystem() {
  const health = params['sys.health'];
  const faults = HEALTH.filter((text, bit) => health & (1 << bit));
  const measured = !(health & HEALTH_ADC);
  let input = 'Normal';
  if (!measured) {
    input = 'Measurement failed';
  } else if (!params['in.pgood']) {
    input = 'Internal supply rail low';
  }
  setDot(byId('dInD'), params['in.pgood'] && measured ? 'good' : 'bad');
  byId('dInV').textContent = formatNumber(params['in.voltage'], 2);
  byId('dInA').textContent = formatNumber(params['in.current'], 2);
  byId('dInW').textContent = formatNumber(params['in.power'], 1);
  byId('dInH').textContent = input;
  setDot(byId('dSysD'), faults.length ? 'bad' : 'good');
  byId('dSysV').textContent = faults.length ? faults.length + (faults.length > 1 ? ' faults' : ' fault') : 'Normal';
  byId('dSysH').textContent = faults.length ? faults.join(', ') : 'No active faults';
  byId('dNetA').textContent = params['net.active_ip'] || '-';
  setPill(byId('dNetL'), params['net.link'] ? params['net.speed'] + ' Mbit/s' : 'no link',
    params['net.link'] ? 'good' : 'warn');
}

/**
 * @brief  Add the status labels of a fault recovery state to a list.
 * @param  tags   List of [text, colour class] pairs; extended.
 * @param  state  Value of pd.fault_state or usba.fault_state.
 * @return None
 */
function dashFaultTags(tags, state) {
  if (Number(state) === 2) {
    tags.push(['off after a fault', 'bad']);
  } else if (Number(state) === 1) {
    tags.push(['waiting for retry', 'warn']);
  }
}

/**
 * @brief  Show one USB-C output: name, switch, measured voltage, measured current and power, the state with the
 *         negotiated contract, and the status labels.
 * @param  number  Port number, starting at 1.
 * @return None
 */
function dashRenderPd(number) {
  const index = number - 1;
  const id = 'dpd' + number;
  const enabled = params['pd.enable'][index];
  const value = name => params['pd.' + name][index];
  let state = 'No device connected';
  let dot = 'good';
  if (!value('present')) {
    state = 'Port not available';
    dot = 'bad';
  } else if (!enabled) {
    state = 'Off';
    dot = '';
  } else if (!value('comm_ok')) {
    state = 'Port not responding';
    dot = 'warn';
  } else if (value('attached')) {
    state = 'Device connected. Contract: ' + formatOrDash(value('contract_voltage'), formatVolt) + ', ' +
      formatOrDash(value('contract_current'), formatAmp) + ', ' + formatOrDash(value('contract_power'), formatWatt);
  }
  const tags = [];
  if (enabled && value('attached')) {
    tags.push([value('pps') ? 'PPS' : 'fixed profile ' + value('pdo'), 'info']);
  }
  if (value('current_limit')) {
    tags.push(['current limit', 'warn']);
  }
  if (value('mismatch')) {
    tags.push(['device asks for more power', 'warn']);
  }
  if (value('temp_warning')) {
    tags.push(['temperature warning', 'warn']);
  }
  if (value('profile_state') == 3) {
    tags.push(['power profile not applied', 'bad']);
  }
  if (value('fault')) {
    tags.push(['fault', 'bad']);
  }
  dashFaultTags(tags, value('fault_state'));
  if (tags.some(tag => tag[1] == 'bad')) {
    dot = 'bad';
  }
  setDot(byId(id + 'D'), dot);
  byId(id + 'N').textContent = value('name') || ('USB-C ' + number);
  setSwitch(byId(id + 'S'), enabled, () => toggleParam('pd.enable.' + number, enabled));
  byId(id + 'V').textContent = formatNumber(value('measured_voltage'), 2);
  byId(id + 'A').textContent = formatNumber(value('measured_current'), 2);
  byId(id + 'W').textContent = formatNumber(value('measured_power'), 1);
  byId(id + 'H').textContent = state;
  setTags(byId(id + 'T'), tags);
}

/**
 * @brief  Show one USB-A output: name, switch, measured voltage, current and power, the state and the status
 *         labels.
 * @param  number  Port number, starting at 1.
 * @return None
 */
function dashRenderUsba(number) {
  const index = number - 1;
  const id = 'dua' + number;
  const enabled = params['usba.enable'][index];
  const tags = [];
  let state = enabled ? 'On' : 'Off';
  if (!params['usba.monitor_ok']) {
    state += '. Measurement not available';
  }
  if (params['usba.fault'][index]) {
    tags.push(['fault', 'bad']);
  }
  if (params['usba.limit_status'][index]) {
    tags.push(['limit violated', 'warn']);
  }
  dashFaultTags(tags, params['usba.fault_state'][index]);
  setDot(byId(id + 'D'), tags.some(tag => tag[1] == 'bad') ? 'bad' : (enabled ? 'good' : ''));
  byId(id + 'N').textContent = params['usba.name'][index] || ('USB-A ' + number);
  setSwitch(byId(id + 'S'), enabled, () => toggleParam('usba.enable.' + number, enabled));
  byId(id + 'V').textContent = formatNumber(params['usba.voltage'][index], 2);
  byId(id + 'A').textContent = formatNumber(params['usba.current'][index], 2);
  byId(id + 'W').textContent = formatNumber(params['usba.power'][index], 1);
  byId(id + 'H').textContent = state;
  setTags(byId(id + 'T'), tags);
}

/**
 * @brief  Show the CAN and USB cards: bus state, detected device, state of the connector supply with its measured
 *         current and power, state of the termination, active USB port, memory stick and front port supply.
 * @param  None
 * @return None
 */
function dashRenderInterfaces() {
  let bus = ['active', 'good'];
  if (params['can.bus_off']) {
    bus = ['bus-off', 'bad'];
  } else if (params['can.error_passive'] || params['can.error_warning']) {
    bus = ['errors on the bus', 'warn'];
  }
  setPill(byId('dCanB'), bus[0], bus[1]);
  setPill(byId('dCanP'), params['can.peer'] ? 'detected' : 'none', params['can.peer'] ? 'good' : '');
  byId('dCanS').textContent = (params['can.supply_state'] ? 'on' : 'off') + ', ' +
    formatOrDash(params['can.current'], formatAmp) + ', ' + formatOrDash(params['can.power'], formatWatt);
  setPill(byId('dCanT'), params['can.termination_state'] ? 'connected' : 'open',
    params['can.termination_state'] ? 'good' : '');
  setPill(byId('dUsbR'), DASH_USB_ROLES[params['usb.role']] || '-', params['usb.role'] ? 'info' : '');
  setPill(byId('dUsbS'), params['usb.stick'] ? 'connected' : 'none', params['usb.stick'] ? 'good' : '');
  setPill(byId('dUsbF'), params['usb.front_fault'] ? 'fault' : 'normal', params['usb.front_fault'] ? 'bad' : 'good');
}

/**
 * @brief  Show the values of the dashboard.
 * @param  None
 * @return None
 */
function dashRender() {
  dashRenderSystem();
  for (let number = 1; number <= params['pd.count']; number++) {
    dashRenderPd(number);
  }
  for (let number = 1; number <= params['usba.count']; number++) {
    dashRenderUsba(number);
  }
  dashRenderInterfaces();
}

registerPage('dashboard', { period: 1000, needs: () => DASH_LISTS, build: dashBuild, render: dashRender });
