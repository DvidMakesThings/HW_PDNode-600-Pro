/**
 * @file   advanced.js
 * @brief  Advanced options page of the PDNode-Mini web interface: settings that rarely need a change. PD port:
 *         the protection settings of its controller (power reduction when it gets hot or the input voltage drops,
 *         current limits). USB-A port: sampling, averaging and range of its power monitor. The Port setup page
 *         opens this page with the port to show (pageArgs.advanced).
 */
'use strict';

/** Texts of pd.prot_mode. */
const PROT_MODES = ['Factory settings', 'Settings below'];
/** Texts of pd.prot_state. */
const PROT_STATES = ['factory settings in use', 'settings below in use', 'waiting for the port', 'writing failed'];
/** Texts of the temperature warning levels. */
const OTW_LEVELS = ['never', '105 &deg;C', '115 &deg;C', '125 &deg;C', '135 &deg;C', '145 &deg;C', '155 &deg;C', '165 &deg;C'];
/** Texts of the sampling times, averaging and ranges of the USB-A monitor. */
const CURRENT_TIMES = ['2.5 ms', '5 ms', '10 ms', '20 ms', '40 ms', '80 ms', '160 ms', '320 ms'];
const VOLTAGE_TIMES = ['2.5 ms', '5 ms', '10 ms', '20 ms'];
const AVERAGING = ['off', '2 samples', '4 samples', '8 samples'];
const RANGES = ['&plusmn;10 mV (&plusmn;0.5 A)', '&plusmn;20 mV (&plusmn;1 A)', '&plusmn;40 mV (&plusmn;2 A)', '&plusmn;80 mV (&plusmn;4 A)'];
/** Port that is shown. */
const advSelected = { kind: 'pd', number: 1 };
/** Kind and number of the port the page elements were built for. */
let advShown = '';

/**
 * @brief  Texts of an input voltage threshold: "never" and 15 levels in steps of 0.4 V.
 * @param  first  Highest level in 0.1 V.
 * @return Array of texts, indexed by the register code.
 */
function inputLevels(first) {
  return ['never'].concat(Array.from({ length: 15 }, (unused, code) => ((first - 4 * code) / 10).toFixed(1) + ' V'));
}

/**
 * @brief  Build the HTML of a power row in watt. The parameter holds the power in steps of 0.5 W.
 * @param  label  Text of the row.
 * @param  name   Parameter name with the port number.
 * @return HTML text.
 */
function wattRowHtml(label, name) {
  return '<div class="row"><span>' + label + '</span><input type="number" data-w="' + name +
    '" min="0.5" max="127.5" step="0.5"></div>';
}

/**
 * @brief  Change handler of a power field: store the power in steps of 0.5 W.
 * @param  event  Change event of the field.
 * @return Promise without a value.
 */
async function onWattChange(event) {
  const field = event.currentTarget;
  await setParams([[field.dataset.w, Math.round(field.value * 2)]]);
}

/**
 * @brief  Build the protection card of a PD port.
 * @param  port  Port number.
 * @return HTML text.
 */
function advPdHtml(port) {
  const name = item => 'pd.' + item + '.' + port;
  return '<div class="card" id="avProt"><div class="sec"><h2>' + portLabel('pd', port) + ': protection</h2>' +
    '<span class="pill" id="avT">-</span></div>' +
    '<div class="note">The port lowers the power it offers when it gets hot or when the input voltage of the unit ' +
    'drops, and switches off at the last step. The factory settings suit normal use.</div>' +
    configRowHtml('The port uses', name('prot_mode'), PROT_MODES) +
    groupHtml('When the port gets hot') +
    configRowHtml('Step 1 at', name('prot_otw1_threshold'), OTW_LEVELS) +
    wattRowHtml('Step 1: at most [W]', name('prot_otw1_power')) +
    configRowHtml('Step 2 at', name('prot_otw2_threshold'), OTW_LEVELS) +
    wattRowHtml('Step 2: at most [W]', name('prot_otw2_power')) +
    configRowHtml('Switch off at', name('prot_otp_threshold'), ['155 &deg;C', '165 &deg;C', '175 &deg;C', '185 &deg;C']) +
    groupHtml('When the input voltage drops') +
    configRowHtml('Step 1 below', name('prot_vin_low1_threshold'), inputLevels(126)) +
    wattRowHtml('Step 1: at most [W]', name('prot_vin_low1_power')) +
    configRowHtml('Step 2 below', name('prot_vin_low2_threshold'), inputLevels(118)) +
    wattRowHtml('Step 2: at most [W]', name('prot_vin_low2_power')) +
    configRowHtml('Switch off below', name('prot_vin_low3_threshold'), inputLevels(98)) +
    configRowHtml('Ignore drops shorter than', name('prot_vin_low_blank_time'), ['10 ms', '160 ms', '320 ms', '640 ms']) +
    groupHtml('Current') +
    configRowHtml('Ignore over-current shorter than', name('prot_cc_blank_time'), ['0 ms', '2 ms', '16 ms', '32 ms']) +
    configRowHtml('Peak current limit of the converter', name('prot_peak_limit'), ['8 A', '12 A', '16 A', '20 A']) +
    '<div class="btns"><button class="btn" data-act="' + name('prot_copy') + '" data-confirm="Replace the settings ' +
    'below by the values ' + portLabel('pd', port) + ' uses now?">Fill from the port</button></div></div>';
}

/**
 * @brief  Build the measurement card of a USB-A port.
 * @param  port  Port number.
 * @return HTML text.
 */
function advUsbaHtml(port) {
  const name = item => 'usba.' + item + '.' + port;
  return '<div class="card"><div class="sec"><h2>' + portLabel('usba', port) + ': measurement</h2>' +
    '<span class="pill" id="avA">-</span></div>' +
    '<div class="note">Sampling of the power monitor. A longer sampling time and averaging give steadier values; ' +
    'the range sets the largest current that can be measured.</div>' +
    configRowHtml('Current: sampling time', name('current_sample_time'), CURRENT_TIMES) +
    configRowHtml('Current: averaging', name('current_averaging'), AVERAGING) +
    configRowHtml('Current: range', name('current_range'), RANGES) +
    configRowHtml('Voltage: sampling time', name('voltage_sample_time'), VOLTAGE_TIMES) +
    configRowHtml('Voltage: averaging', name('voltage_averaging'), AVERAGING) +
    '<div class="row"><span>Largest current that can be measured</span><span class="mono" id="avF">-</span></div>' +
    '</div>';
}

/**
 * @brief  Click handler of a port button.
 * @param  event  Click event of the button.
 * @return None
 */
function onAdvSelect(event) {
  advSelected.kind = event.currentTarget.dataset.kind;
  advSelected.number = Number(event.currentTarget.dataset.port);
  refresh();
}

/**
 * @brief  Create the elements of the page: one button per port and the area of the selected port.
 * @param  root  Element of the page.
 * @return None
 */
function advBuild(root) {
  let buttons = '';
  for (const kind of ['pd', 'usba']) {
    for (let number = 1; number <= params[kind + '.count']; number++) {
      buttons += '<button class="btn" data-kind="' + kind + '" data-port="' + number + '">' + portLabel(kind, number) +
        '</button>';
    }
    buttons += kind == 'pd' ? '<span class="tabgap"></span>' : '';
  }
  root.innerHTML = '<div class="btns tabs" id="avSel">' + buttons + '</div><div id="avBody"></div>';
  for (const button of byId('avSel').querySelectorAll('button')) {
    button.onclick = onAdvSelect;
  }
}

/**
 * @brief  Show the selected port. The elements are built again when another port was selected.
 * @param  None
 * @return None
 */
function advRender() {
  const kind = advSelected.kind;
  const port = advSelected.number;
  const index = port - 1;
  const body = byId('avBody');
  for (const button of byId('avSel').querySelectorAll('button')) {
    button.classList.toggle('sel', button.dataset.kind == kind && button.dataset.port == port);
  }
  if (advShown != kind + port) {
    body.innerHTML = kind == 'pd' ? advPdHtml(port) : advUsbaHtml(port);
    bindFields(body);
    for (const field of body.querySelectorAll('[data-w]')) {
      field.onchange = onWattChange;
    }
    advShown = kind + port;
  }
  if (kind == 'usba') {
    const written = params['usba.config_applied'][index];
    setPill(byId('avA'), written ? 'in effect' : 'not in effect yet', written ? 'good' : 'warn');
    byId('avF').textContent = paramText('usba.full_scale', index);
    return;
  }
  const own = params['pd.prot_mode'][index] == 1;
  const state = params['pd.prot_state'][index];
  setPill(byId('avT'), PROT_STATES[state] || '-', state == 3 ? 'bad' : state == 2 ? 'warn' : '');
  for (const field of byId('avProt').querySelectorAll('[data-n],[data-w]')) {
    if (field.dataset.w && field != document.activeElement) {
      field.value = params[field.dataset.w.replace(/[.][0-9]+$/, '')][index] / 2;
    }
    field.disabled = !own && !/prot_mode/.test(field.dataset.n || '');
  }
}

/**
 * @brief  Parameter lists of the selected port. A port handed over by another page is selected first.
 * @param  None
 * @return Array of lists.
 */
function advNeeds() {
  if (pageArgs.advanced) {
    Object.assign(advSelected, pageArgs.advanced);
    pageArgs.advanced = null;
  }
  return advSelected.kind == 'pd' ? ['pd.prot_*'] : ['usba.current_sample_time,current_averaging,current_range,' +
    'voltage_sample_time,voltage_averaging,full_scale,config_applied'];
}

registerPage('advanced', { period: 3000, needs: advNeeds, build: advBuild, render: advRender });
