/**
 * @file   dashboard.js
 * @brief  Outputs page of the PDNode-Mini web interface: a box with the supply input, the faults and the network on
 *         top, the PD ports two by two, the USB-A ports side by side, and the CAN and USB interfaces at the bottom.
 *         Measured values and the values of a negotiated contract are shown apart; a value that is not available
 *         is shown as "--" and never as 0. Currents are shown as magnitudes.
 */
'use strict';

/** Parameters the page shows. */
const DASH_LISTS = ['in.voltage,current,power,pgood', 'net.link,active_ip,speed',
  'pd.name,enable,present,comm_ok,attached,pdo,pps,measured_*,contract_*,current_limit,mismatch,temp_warning,' +
  'profile_state,fault,fault_state',
  'usba.name,enable,voltage,current,power,fault,fault_state,limit_status,monitor_ok',
  'can.supply,termination,bus_off,error_passive,error_warning,peer', 'usb.role,stick,front_fault'];
/** Texts of the USB roles in usb.role. */
const DASH_USB_ROLES = ['inactive', 'management port', 'front port'];

/**
 * @brief  Build the HTML of one value box: caption, number and unit.
 * @param  caption  Caption above the number.
 * @param  id       Id of the element that shows the number.
 * @param  unit     Unit text.
 * @return HTML text.
 */
function dashReadoutHtml(caption, id, unit) {
  return '<div><span class="cap">' + caption + '</span><span class="val"><span class="num" id="' + id +
    '">--</span><span class="unit">' + unit + '</span></span></div>';
}

/**
 * @brief  Build the HTML of one row of value boxes: voltage, current and power.
 * @param  id  Prefix of the ids of the numbers; V, A and W are appended.
 * @return HTML text.
 */
function dashValuesHtml(id) {
  return '<div class="readout">' + dashReadoutHtml('Voltage', id + 'V', 'V') + dashReadoutHtml('Current', id + 'A',
    'A') + dashReadoutHtml('Power', id + 'W', 'W') + '</div>';
}

/**
 * @brief  Build the HTML of the card of one port: status dot, port name and the name the user gave it, switch,
 *         measured voltage, current and power, for a PD port also the negotiated contract, a state line and status
 *         labels. The ids of the elements are the kind, the port number and D, N, S, V, A, W, H or T; the contract
 *         row of a PD port uses C (its heading), CV, CA and CW.
 * @param  kind    'pd' or 'usba'.
 * @param  number  Port number, starting at 1.
 * @return HTML text of the card.
 */
function dashOutputHtml(kind, number) {
  const id = 'd' + kind + number;
  const contract = kind == 'pd' ? '<div class="rohead"><span>Negotiated contract</span><span id="' + id +
    'C">-</span></div>' + dashValuesHtml(id + 'C') : '';
  return '<div class="card"><div class="phead"><span class="dot" id="' + id + 'D"></span><div class="pname">' +
    portLabel(kind, number) + '<span class="alias" id="' + id + 'N"></span></div><div class="sw" id="' + id +
    'S"></div></div>' + (kind == 'pd' ? '<div class="rohead"><span>Measured</span></div>' : '') +
    dashValuesHtml(id) + contract + '<div class="hint" id="' + id + 'H"></div><div class="tags" id="' + id +
    'T"></div></div>';
}

/**
 * @brief  Build the HTML of a small row with a label and a value element.
 * @param  label  Label.
 * @param  id     Id of the value element.
 * @param  pill   true shows the value as a status label.
 * @return HTML text.
 */
function dashRowHtml(label, id, pill) {
  return '<div class="row"><span>' + label + '</span><span class="' + (pill ? 'pill' : 'mono') + '" id="' + id +
    '">-</span></div>';
}

/**
 * @brief  Create the elements of the page.
 * @param  root  Element of the page.
 * @return None
 */
function dashBuild(root) {
  let pd = '';
  let usba = '';
  for (let number = 1; number <= params['pd.count']; number++) {
    pd += dashOutputHtml('pd', number);
  }
  for (let number = 1; number <= params['usba.count']; number++) {
    usba += dashOutputHtml('usba', number);
  }
  root.innerHTML = '<div class="card"><div class="unitbar">' +
    '<div><div class="label"><span class="dot" id="dInD"></span>Supply input</div>' +
    '<div class="mono strong" id="dInV">-</div><div class="hint" id="dInH"></div></div>' +
    '<div><div class="label"><span class="dot" id="dSysD"></span>Faults</div>' +
    '<div class="strong" id="dSysV">-</div><div class="hint" id="dSysH"></div></div>' +
    '<div><div class="label">Network</div>' + dashRowHtml('Address', 'dNetA') + dashRowHtml('Link', 'dNetL', true) +
    '</div></div></div>' +
    '<div class="sec"><h2>PD ports</h2><span class="hint">Current and power of the PD ports are not measured on this ' +
    'hardware revision; the contract row shows what the port controller negotiated with the device.</span></div>' +
    '<div class="grid two">' + pd + '</div>' +
    '<div class="sec"><h2>USB-A ports</h2></div><div class="grid two">' + usba + '</div>' +
    '<div class="sec"><h2>Interfaces</h2></div><div class="grid two">' +
    cardHtml('CAN', dashRowHtml('Bus', 'dCanB', true) + switchRowHtml('Connector supply', 'can.supply') +
      switchRowHtml('Termination 120 &Omega;', 'can.termination')) +
    cardHtml('USB', dashRowHtml('Active port', 'dUsbR', true) + dashRowHtml('Memory stick', 'dUsbS', true) +
      dashRowHtml('Front port', 'dUsbF', true)) + '</div>';
}

/**
 * @brief  Show the supply input, the faults and the network.
 * @param  None
 * @return None
 */
function dashRenderUnit() {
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
  byId('dInV').textContent = formatOrDash(params['in.voltage'], formatVolt) + '  ' +
    formatOrDash(params['in.current'], formatAmp) + '  ' + formatOrDash(params['in.power'], formatWatt);
  byId('dInH').textContent = input;
  setDot(byId('dSysD'), faults.length ? 'bad' : 'good');
  byId('dSysV').textContent = faults.length ? faults.length + (faults.length > 1 ? ' active faults' : ' active fault') :
    'None';
  byId('dSysH').textContent = faults.length ? faults.join(', ') + '. Details: Diagnostics, Fault history.' : '';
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
 * @brief  Show the values of the common elements of a port card.
 * @param  kind     'pd' or 'usba'.
 * @param  number   Port number, starting at 1.
 * @param  values   [voltage, current, power] in mV, mA and mW; null when not available.
 * @param  state    Text of the state line.
 * @param  tags     Status labels, see setTags().
 * @param  dot      Colour of the status dot; red when a label is red.
 * @return None
 */
function dashRenderCard(kind, number, values, state, tags, dot) {
  const id = 'd' + kind + number;
  const enabled = params[kind + '.enable'][number - 1];
  setDot(byId(id + 'D'), tags.some(tag => tag[1] == 'bad') ? 'bad' : dot);
  byId(id + 'N').textContent = portName(kind, number);
  setSwitch(byId(id + 'S'), enabled, () => toggleParam(kind + '.enable.' + number, enabled));
  byId(id + 'V').textContent = formatNumber(values[0], 2);
  byId(id + 'A').textContent = formatNumber(values[1], 2);
  byId(id + 'W').textContent = formatNumber(values[2], 1);
  byId(id + 'H').textContent = state;
  setTags(byId(id + 'T'), tags);
}

/**
 * @brief  Show one PD port: measured voltage, current and power, the negotiated contract (object number, type,
 *         voltage, current and power as the controller reports them), the state and the status labels.
 * @param  number  Port number, starting at 1.
 * @return None
 */
function dashRenderPd(number) {
  const value = name => params['pd.' + name][number - 1];
  let state = 'No device connected';
  let dot = 'good';
  if (!value('present')) {
    state = 'Port not available';
    dot = 'bad';
  } else if (!value('enable')) {
    state = 'Off';
    dot = '';
  } else if (!value('comm_ok')) {
    state = 'Port not responding';
    dot = 'warn';
  } else if (value('attached')) {
    state = 'Device connected';
  }
  const id = 'dpd' + number;
  const object = value('pdo');
  const agreed = value('enable') && value('attached') && object > 0;
  byId(id + 'C').textContent = agreed ? 'PDO ' + object + ', ' + (value('pps') ? 'PPS' : 'fixed') : 'none';
  byId(id + 'CV').textContent = agreed ? formatNumber(value('contract_voltage'), 2) : '--';
  byId(id + 'CA').textContent = agreed ? formatNumber(value('contract_current'), 2) : '--';
  byId(id + 'CW').textContent = agreed ? formatNumber(value('contract_power'), 1) : '--';
  if (agreed && value('pps')) {
    state += '; a PPS device sets its own voltage, the controller does not report it';
  }
  const tags = [];
  if (value('current_limit')) {
    tags.push(['current limit', 'warn']);
  }
  if (value('mismatch')) {
    tags.push(['device wants more power', 'warn']);
  }
  if (value('temp_warning')) {
    tags.push(['hot', 'warn']);
  }
  if (value('profile_state') == 3) {
    tags.push(['profile not applied', 'bad']);
  }
  if (value('fault')) {
    tags.push(['fault', 'bad']);
  }
  dashFaultTags(tags, value('fault_state'));
  dashRenderCard('pd', number, [value('measured_voltage'), value('measured_current'), value('measured_power')],
    state, tags, dot);
}

/**
 * @brief  Show one USB-A port: measured voltage, current and power, the state and the status labels.
 * @param  number  Port number, starting at 1.
 * @return None
 */
function dashRenderUsba(number) {
  const value = name => params['usba.' + name][number - 1];
  const tags = [];
  let state = value('enable') ? 'On' : 'Off';
  if (!params['usba.monitor_ok']) {
    state += ', measurement not available';
  }
  if (value('fault')) {
    tags.push(['fault', 'bad']);
  }
  if (value('limit_status')) {
    tags.push(['outside warning limits', 'warn']);
  }
  dashFaultTags(tags, value('fault_state'));
  dashRenderCard('usba', number, [value('voltage'), value('current'), value('power')], state, tags,
    value('enable') ? 'good' : '');
}

/**
 * @brief  Show the CAN and USB cards: bus state, active USB port, memory stick and front port supply. The switches
 *         of the CAN card are filled by the core.
 * @param  None
 * @return None
 */
function dashRenderInterfaces() {
  let bus = ['active', 'good'];
  if (params['can.bus_off']) {
    bus = ['bus-off', 'bad'];
  } else if (params['can.error_passive'] || params['can.error_warning']) {
    bus = ['errors on the bus', 'warn'];
  } else if (!params['can.peer']) {
    bus = ['no device', ''];
  }
  setPill(byId('dCanB'), bus[0], bus[1]);
  setPill(byId('dUsbR'), DASH_USB_ROLES[params['usb.role']] || '-', params['usb.role'] ? 'info' : '');
  setPill(byId('dUsbS'), params['usb.stick'] ? 'connected' : 'none', params['usb.stick'] ? 'good' : '');
  setPill(byId('dUsbF'), params['usb.front_fault'] ? 'overload' : 'normal', params['usb.front_fault'] ? 'bad' : 'good');
}

/**
 * @brief  Show the values of the page.
 * @param  None
 * @return None
 */
function dashRender() {
  for (let number = 1; number <= params['pd.count']; number++) {
    dashRenderPd(number);
  }
  for (let number = 1; number <= params['usba.count']; number++) {
    dashRenderUsba(number);
  }
  dashRenderUnit();
  dashRenderInterfaces();
}

registerPage('dashboard', { period: 500, needs: () => DASH_LISTS, build: dashBuild, render: dashRender });
