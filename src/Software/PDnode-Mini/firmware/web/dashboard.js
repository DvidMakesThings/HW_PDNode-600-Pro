/**
 * @file   dashboard.js
 * @brief  Outputs page of the PDNode-Mini web interface: the PD ports two by two, the USB-A ports side by side, and
 *         the CAN and USB interfaces at the bottom. The supply input, the faults and the network are shown in the
 *         side menu by the core. Measured values and the values of a negotiated contract are shown apart; a value
 *         that is not available is shown as "--" and never as 0. A port whose output is off reports its measured
 *         values as 0 and is not logged. Currents are shown as magnitudes.
 */
'use strict';

/** Parameters the page shows. */
const DASH_LISTS = [
  'pd.name,enable,present,comm_ok,attached,state,pdo,pps,measured_*,contract_*,current_limit,mismatch,temp_warning,' +
  'profile_state,fault,fault_state', 'pd.current_source',
  'usba.name,enable,state,voltage,current,power,fault,fault_state,limit_status,monitor_ok',
  'can.supply,termination,bus_off,error_passive,error_warning,peer', 'usb.role,stick,front_fault'];
/** Value of pd.current_source (CFG_PD_CURRENT_SOURCE in CONFIG.h) for which a PD port that is on shows the total
 *  supply input current of the unit instead of its own current. */
const DASH_PD_CURRENT_TOTAL = 0;
/** Texts of the USB roles in usb.role. */
const DASH_USB_ROLES = ['inactive', 'management port', 'front port'];

/**
 * @brief  Tell whether PD ports show the total supply input current, see DASH_PD_CURRENT_TOTAL.
 * @param  None
 * @return true when the firmware is built for the total current.
 */
function dashPdTotalCurrent() {
  return params['pd.current_source'] === DASH_PD_CURRENT_TOTAL;
}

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
    'T"></div>' + historyHtml(kind == 'pd' ? number - 1 : number + 3) + '</div>';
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
  root.classList.add('outputs-page');
  let pd = '';
  let usba = '';
  for (let number = 1; number <= params['pd.count']; number++) {
    pd += dashOutputHtml('pd', number);
  }
  for (let number = 1; number <= params['usba.count']; number++) {
    usba += dashOutputHtml('usba', number);
  }
  root.innerHTML = '<div class="sec"><h2>PD ports</h2><span class="hint">' + (dashPdTotalCurrent() ?
    'This hardware revision does not measure the current and power of each PD port; the graph of a port that is ' +
    'on shows the total current of the unit (supply input) in red. ' : '') + 'The contract row shows what the port ' +
    'controller negotiated with the device.</span></div>' +
    '<div class="grid two">' + pd + '</div>' +
    '<div class="sec"><h2>USB-A ports</h2></div><div class="grid two">' + usba + '</div>' +
    '<div class="sec"><h2>Interfaces</h2></div><div class="grid two">' +
    cardHtml('CAN', dashRowHtml('Bus', 'dCanB', true) + switchRowHtml('Connector supply', 'can.supply') +
      switchRowHtml('Termination 120 &Omega;', 'can.termination')) +
    cardHtml('USB', dashRowHtml('Active port', 'dUsbR', true) + dashRowHtml('Memory stick', 'dUsbS', true) +
      dashRowHtml('Front port', 'dUsbF', true)) + '</div>';
}

/**
 * @brief  Tell whether the output of a port is on, as the firmware decides it: switched on and the enable output
 *         reads back high. An unknown read-back counts as on. A port that is off is not logged.
 * @param  kind    'pd' or 'usba'.
 * @param  number  Port number, starting at 1.
 * @return true while the output is on.
 */
function dashPortOn(kind, number) {
  const state = params[kind + '.state'] ? params[kind + '.state'][number - 1] : null;
  return Boolean(params[kind + '.enable'][number - 1]) && (state == null || Number(state) !== 0);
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
async function dashRender() {
  for (let number = 1; number <= params['pd.count']; number++) {
    dashRenderPd(number);
  }
  for (let number = 1; number <= params['usba.count']; number++) {
    dashRenderUsba(number);
  }
  dashRenderInterfaces();
  await historyRefresh();
}

/** Graph data belongs to the browser. Device RAM holds no five-minute arrays. Channels 0..5 are the ports, channel 6
 *  the supply input, read only for the total current line of the PD graphs (no graph of its own). */
const historyChannels = Array.from({ length: 7 }, () => ({ cursor: 0, boot: 0, now: 0, records: [] }));
/** Channel of the supply input in historyChannels. */
const HISTORY_SUPPLY = 6;

/**
 * @brief  Tell whether a graph shows the total current line: PD ports while pd.current_source selects the total.
 * @param  channel  Zero-based channel.
 * @return true for such a graph.
 */
function historyShowsTotal(channel) {
  return channel < 4 && dashPdTotalCurrent();
}

/**
 * @brief  Build a graph and export controls within the original output card.
 * @param  channel  Zero-based measurement channel of a port (0..5).
 * @return HTML text.
 */
function historyHtml(channel) {
  const controls = '<div class="row"><button class="btn" type="button" data-history="' + channel +
    '">Download history CSV</button><span class="hint" id="historyStatus' + channel +
    '" aria-live="polite">Loading history...</span></div>';
  return '<div class="history"><div class="rohead"><span>Measured - last 5 minutes</span>' +
    '<span>5-second average</span></div><canvas id="history' + channel + '" height="170" role="img" ' +
    'aria-label="Measured voltage and current over five minutes, independently scaled axes"></canvas>' +
    '<div class="history-legend"><span class="lv">Voltage (V)</span>' +
    (historyShowsTotal(channel) ? '<span class="lt">Total current of the unit (A)</span>' : '') +
    '<span class="la">Current (A)</span></div>' +
    (historyShowsTotal(channel) ?
      '<div class="hint">Per-port current and power: not measured on this hardware revision.</div>' : '') +
    controls + '</div>';
}

/**
 * @brief  Compute a trailing five-second mean, resetting at missing samples and gaps.
 * @param  rows   Original samples [boot, uptime, voltage_mV, current_mA, power_mW].
 * @param  field  Voltage (2) or current (3).
 * @return Array of [uptime, smoothed value in SI units or null].
 */
function historySmooth(rows, field) {
  let window = [];
  let previous = null;
  return rows.map(row => {
    const time = row[1];
    if (row[field] === null || (previous !== null && time - previous > 2)) {
      window = [];
    }
    previous = time;
    window = window.filter(point => time - point[0] < 5);
    if (row[field] === null) {
      return [time, null];
    }
    window.push([time, row[field] / 1000]);
    return [time, window.reduce((sum, point) => sum + point[1], 0) / window.length];
  });
}

/**
 * @brief  Draw voltage and signed current with separate scales and explicit gaps.
 * @param  channel  Channel whose browser history is drawn.
 * @return None
 */
function historyDraw(channel) {
  const canvas = byId('history' + channel);
  if (!canvas || canvas.clientWidth < 1) {
    return;
  }
  const data = historyChannels[channel];
  const width = canvas.clientWidth;
  const height = 170;
  const ratio = window.devicePixelRatio || 1;
  canvas.width = Math.round(width * ratio);
  canvas.height = height * ratio;
  const ctx = canvas.getContext('2d');
  ctx.scale(ratio, ratio);
  const left = 51, right = width - 51, top = 19, bottom = 140;
  ctx.font = '10px monospace';
  ctx.strokeStyle = 'rgba(255,255,255,.12)';
  ctx.fillStyle = '#9aa9bd';
  ctx.textAlign = 'center';
  for (let i = 0; i <= 2; i++) {
    const y = top + (bottom - top) * i / 2;
    ctx.beginPath(); ctx.moveTo(left, y); ctx.lineTo(right, y); ctx.stroke();
    const x = left + (right - left) * i / 2;
    ctx.fillText(['-5 min', '-2.5 min', 'now'][i], x, 161);
  }
  const series = [{ points: historySmooth(data.records, 2), color: '#60baff', axis: 'V' },
    { points: historySmooth(data.records, 3), color: '#ffbd69', axis: 'A' }];
  if (historyShowsTotal(channel)) {
    /* Total current of the unit only at the seconds this port was logged, that is while it was on. */
    const times = new Set(data.records.map(row => row[1]));
    const total = historyChannels[HISTORY_SUPPLY].records.filter(row => row[0] == data.boot && times.has(row[1]));
    series.push({ points: historySmooth(total, 3), color: '#ff5d73', axis: 'A' });
  }
  const scales = {};
  for (const [axis, color, side] of [['V', '#60baff', 'left'], ['A', '#ffbd69', 'right']]) {
    const numbers = series.filter(item => item.axis == axis)
      .flatMap(item => item.points.filter(p => p[1] !== null).map(p => p[1]));
    const low = Math.min(0, ...numbers);
    const high = Math.max(axis == 'V' ? 1 : 0.1, ...numbers);
    const padding = (high - low) * 0.08;
    const min = low < 0 ? low - padding : 0;
    const max = high + padding;
    scales[axis] = [min, max];
    ctx.fillStyle = color;
    ctx.textAlign = side == 'left' ? 'right' : 'left';
    const labelX = side == 'left' ? left - 6 : right + 6;
    ctx.fillText(axis, labelX, 10);
    for (let i = 0; i <= 2; i++) {
      ctx.fillText(numbers.length ? (max - (max - min) * i / 2).toFixed(2) : '--',
        labelX, top + (bottom - top) * i / 2 + 3);
    }
  }
  for (const item of series) {
    const [min, max] = scales[item.axis];
    ctx.save();
    ctx.beginPath(); ctx.rect(left, top, right - left, bottom - top); ctx.clip();
    ctx.strokeStyle = item.color; ctx.lineWidth = 1.7; ctx.beginPath();
    let previous = null;
    for (const point of item.points) {
      if (point[1] === null) {
        previous = null;
        continue;
      }
      const x = right - (data.now - point[0]) / 300 * (right - left);
      const y = bottom - (point[1] - min) / (max - min) * (bottom - top);
      if (previous === null || point[0] - previous > 2) {
        ctx.moveTo(x, y);
      } else {
        ctx.lineTo(x, y);
      }
      previous = point[0];
    }
    ctx.stroke(); ctx.restore();
  }
  if (!data.records.length) {
    ctx.textAlign = 'center'; ctx.fillStyle = '#9aa9bd';
    ctx.fillText(historyPortOn(channel) ? 'Waiting for measured samples' : 'Port off: nothing logged', width / 2, 80);
  }
}

/**
 * @brief  Tell whether the port of a graph channel is on; a port that is off is not logged.
 * @param  channel  Zero-based channel: PD1..4, USB-A1..2, supply (always on).
 * @return true while the output of the port is on.
 */
function historyPortOn(channel) {
  if (channel == HISTORY_SUPPLY) {
    return true;
  }
  return channel < 4 ? dashPortOn('pd', channel + 1) : dashPortOn('usba', channel - 3);
}

/**
 * @brief  Empty all graphs and restart reading from the beginning, after the history was cleared.
 * @param  None
 * @return None
 */
function historyReset() {
  historyChannels.forEach((data, channel) => {
    Object.assign(data, { cursor: 0, boot: 0, now: 0, records: [] });
    historyDraw(channel);
  });
}

/**
 * @brief  Read new persistent samples; backfill five minutes on first entry. The supply input is read first while
 *         PD graphs show the total current, so they are drawn with its latest samples. While the device clears the
 *         history nothing is read and the graphs stay empty.
 * @param  None
 * @return Promise without a value.
 */
async function historyRefresh() {
  if (historyDownloading) {
    return;
  }
  for (const button of PAGES.dashboard.root.querySelectorAll('[data-history]')) {
    button.onclick = () => historyDownload(Number(button.dataset.history), button);
  }
  if (params['sys.meas_clearing']) {
    historyReset();
    PAGES.dashboard.root.querySelectorAll('[id^="historyStatus"]').forEach(status => {
      status.textContent = 'Clearing the history...';
    });
    return;
  }
  const order = [0, 1, 2, 3, 4, 5];
  if (dashPdTotalCurrent()) {
    order.unshift(HISTORY_SUPPLY);
  }
  for (const channel of order) {
    const data = historyChannels[channel];
    const status = byId('historyStatus' + channel) || {};
    /* A port that is off has no relevant measurements: clear its curve at once, even when history cannot be read.
       The cursor is kept, so the samples from before switching off do not return when the port is on again. */
    const on = historyPortOn(channel);
    if (!on && data.records.length) {
      data.records = [];
      historyDraw(channel);
    }
    try {
      let end = 0;
      for (let batch = 0; batch < 7; batch++) {
        if (current !== PAGES.dashboard || document.hidden || historyDownloading) {
          return;
        }
        const response = await historyFetch('/api/history?channel=' + channel + '&cursor=' + data.cursor +
          '&end=' + end + '&recent=1');
        const page = JSON.parse(response.historyText);
        if (data.boot !== page.boot) {
          data.records = [];
          data.boot = page.boot;
        }
        data.now = page.now;
        data.records.push(...page.records);
        data.records = on ? data.records.filter(row => row[0] == data.boot && row[1] >= data.now - 300) : [];
        data.cursor = page.next;
        end = page.end;
        const latest = data.records[data.records.length - 1];
        let text = latest && page.now - latest[1] > 3 ? 'Waiting for latest samples' : '1-second samples';
        if (!on) {
          text = 'Port off: nothing logged';
        }
        status.textContent = page.dropped || page.errors ?
          page.dropped + ' missed samples; ' + page.errors + ' storage errors' : text;
        if (data.cursor >= end) {
          break;
        }
      }
      historyDraw(channel);
    } catch (error) {
      /* Keep the curves and cursors: the device keeps logging on its own, so the next refresh fetches the samples
         missed meanwhile and the graph catches up. Only the status tells that the shown data is not current. */
      const text = error.message == 'Login required' ? error.message :
        'Connection interrupted; showing the last data, retrying';
      historyChannels.forEach((state, number) => {
        const element = byId('historyStatus' + number);
        if (element) {
          element.textContent = text;
        }
      });
      break;
    }
  }
}

/** Redraw after viewport changes without sampling hardware or changing stored data. */
window.addEventListener('resize', () => {
  if (current === PAGES.dashboard) {
    historyChannels.forEach((value, channel) => historyDraw(channel));
  }
});

registerPage('dashboard', { period: 1000, needs: () => DASH_LISTS, build: dashBuild, render: dashRender });
