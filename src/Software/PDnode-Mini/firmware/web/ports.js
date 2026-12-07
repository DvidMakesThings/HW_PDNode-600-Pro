/**
 * @file   ports.js
 * @brief  Port configuration page of the PDNode-Mini web interface. One port is shown at a time and only the
 *         parameters of its kind are requested. USB-C port: name, behaviour after a start, fault recovery, the
 *         power profile with its power data objects (fixed and PPS) and the protection settings. USB-A port:
 *         name, behaviour after a start, fault recovery, limits and the settings of the measurement.
 */
'use strict';

/** Texts of the start-up behaviour in pd.startup and usba.startup. */
const STARTUP = ['off', 'on', 'last state'];
/** Texts of the profile mode in pd.profile_mode. */
const PROFILE_MODES = ['factory configuration', 'stored profile'];
/** Texts of the protection mode in pd.prot_mode. */
const PROT_MODES = ['factory configuration', 'stored settings'];
/** Texts of the protection state in pd.prot_state. */
const PROT_STATES = ['not written', 'written to the controller', 'waiting for the controller', 'writing failed'];
/** Texts of the temperature warning thresholds in pd.prot_otw1_threshold and pd.prot_otw2_threshold. */
const OTW_LEVELS = ['off', '105 degC', '115 degC', '125 degC', '135 degC', '145 degC', '155 degC', '165 degC'];
/** Rows of the protection settings of a USB-C PD port: [label, parameter item, texts of the codes]. */
const PROT_ROWS = [['Protection settings', 'prot_mode', PROT_MODES],
  ['Thermal shutdown', 'prot_otp_threshold', ['155 degC', '165 degC', '175 degC', '185 degC']],
  ['Temperature warning 1', 'prot_otw1_threshold', OTW_LEVELS],
  ['Power above warning 1 [0.5 W]', 'prot_otw1_power'],
  ['Temperature warning 2', 'prot_otw2_threshold', OTW_LEVELS],
  ['Power above warning 2 [0.5 W]', 'prot_otw2_power'],
  ['Input threshold 1', 'prot_vin_low1_threshold', inputLevels(126)],
  ['Power below input threshold 1 [0.5 W]', 'prot_vin_low1_power'],
  ['Input threshold 2', 'prot_vin_low2_threshold', inputLevels(118)],
  ['Power below input threshold 2 [0.5 W]', 'prot_vin_low2_power'],
  ['Input threshold 3 (shutdown)', 'prot_vin_low3_threshold', inputLevels(98)],
  ['Blank time of the input thresholds', 'prot_vin_low_blank_time', ['10 ms', '160 ms', '320 ms', '640 ms']],
  ['Blank time of the output current limit', 'prot_cc_blank_time', ['none', '2 ms', '16 ms', '32 ms']],
  ['Peak current limit in boost mode', 'prot_peak_limit', ['8 A', '12 A', '16 A', '20 A']]];
/** Texts of the fault recovery in pd.fault_recovery and usba.fault_recovery. */
const FAULT_RECOVERY = ['manual: off until the fault is cleared', 'automatic: retry after the delay'];
/** Texts and colour classes of the profile state in pd.profile_state. */
const PROFILE_STATES = [['factory configuration', ''], ['stored profile written', 'good'],
  ['waiting for the controller', 'warn'], ['writing failed', 'bad']];
/** Texts of the object kind in pd.pdo<k>_type. */
const PDO_TYPES = ['off', 'fixed', 'PPS'];
/** Number of the last power data object of a port; object 1 is the fixed 5 V object. */
const PDO_LAST = 7;
/** Largest power of the factory configuration in mW; a stored profile above it is marked as not validated. */
const FACTORY_POWER_MW = 45000;
/** Texts of usba.alert_enable. */
const ALERTS = ['none', 'voltage limits', 'current limits', 'voltage and current limits'];
/** Texts of the PAC1720 current sampling time codes in usba.current_sample_time. */
const CURRENT_TIMES = ['2.5 ms', '5 ms', '10 ms', '20 ms', '40 ms', '80 ms', '160 ms', '320 ms'];
/** Texts of the PAC1720 voltage sampling time codes in usba.voltage_sample_time. */
const VOLTAGE_TIMES = ['2.5 ms', '5 ms', '10 ms', '20 ms'];
/** Texts of the PAC1720 averaging codes. */
const AVERAGING = ['off', '2 samples', '4 samples', '8 samples'];
/** Texts of the PAC1720 sense range codes in usba.current_range. */
const RANGES = ['+/-10 mV', '+/-20 mV', '+/-40 mV', '+/-80 mV'];
/** Texts of the fault recovery state in pd.fault_state and usba.fault_state. */
const PORTS_FAULT_STATES = ['no fault', 'off, waiting for a retry', 'off after a fault'];
/** Port that is shown: kind 'pd' or 'usba' and the port number, starting at 1. */
const portsSelected = { kind: 'pd', number: 1 };
/** Kind and number of the port whose elements exist, or an empty text. */
let portsShown = '';

/**
 * @brief  Build the texts of an input voltage threshold of the USB-C PD controller: code 0 is off, codes 1 to 15
 *         go down in steps of 0.4 V.
 * @param  first  Voltage of code 1 in units of 0.1 V.
 * @return Texts of the codes 0 to 15.
 */
function inputLevels(first) {
  return ['off'].concat(Array.from({ length: 15 }, (unused, code) => ((first - 4 * code) / 10).toFixed(1) + ' V'));
}

/**
 * @brief  Build the HTML of the table line of one power data object in the profile of a USB-C port. Object 1
 *         has a current field that is written when it is changed. The objects 2 to PDO_LAST have fields for
 *         type, voltage, lowest voltage and current, marked with data-f, and a Store button; the line carries
 *         the port and object numbers in data-port and data-pdo. The last but one cell, with the id pcR, port
 *         number, underscore and object number, shows the object the controller advertises.
 * @param  port    Port number, starting at 1.
 * @param  object  Object number 1 to PDO_LAST.
 * @return HTML text of the table line.
 */
function pdoRowHtml(port, object) {
  const advertised = '<td class="mono" id="pcR' + port + '_' + object + '">-</td>';
  if (object == 1) {
    const item = metaByName['pd.pdo1_current'];
    return '<tr><td>1</td><td>fixed</td><td class="mono">5000</td><td></td><td><input type="number" ' +
      'data-n="pd.pdo1_current.' + port + '" min="' + item.min + '" max="' + item.max + '"></td>' + advertised +
      '<td></td></tr>';
  }
  const voltage = metaByName['pd.pdo2_voltage'];
  const current = metaByName['pd.pdo2_current'];
  return '<tr data-port="' + port + '" data-pdo="' + object + '"><td>' + object + '</td><td><select data-f="type">' +
    PDO_TYPES.map((text, value) => '<option value="' + value + '">' + text + '</option>').join('') +
    '</select></td><td><input type="number" data-f="voltage" min="0" max="' + voltage.max + '"></td>' +
    '<td><input type="number" data-f="min_voltage" min="0" max="' + voltage.max + '"></td>' +
    '<td><input type="number" data-f="current" min="0" max="' + current.max + '"></td>' + advertised +
    '<td style="text-align:right"><button class="btn" data-store="1">Store</button></td></tr>';
}

/**
 * @brief  Input handler of a field in the table line of a power data object. Marks the line as edited, so that
 *         portsRenderPd() does not overwrite its fields, and enables the field of the lowest voltage for a PPS object
 *         only.
 * @param  event  Input or change event of the field.
 * @return None
 */
function onPdoInput(event) {
  const line = event.currentTarget.closest('tr');
  line.dataset.dirty = '1';
  line.querySelector('[data-f=min_voltage]').disabled = line.querySelector('[data-f=type]').value != 2;
}

/**
 * @brief  Click handler of the Store button of a power data object. Writes the fields of the line to the stored
 *         profile of the port with one request: the object is switched off first, then voltage, lowest voltage
 *         (0 for a fixed object) and current are written, then the type. The device checks the object with the
 *         last step; when it rejects the object, the object stays switched off in the stored profile. An object
 *         whose voltage times current is above the power limit of the controller is not sent at all. The mark
 *         set by onPdoInput() is removed after the reply. The controller is not changed, see the Apply button.
 * @param  event  Click event of the button.
 * @return Promise without a value.
 */
async function onPdoStore(event) {
  const line = event.currentTarget.closest('tr');
  const field = name => line.querySelector('[data-f=' + name + ']').value || 0;
  const name = item => 'pd.pdo' + line.dataset.pdo + '_' + item + '.' + line.dataset.port;
  const type = field('type');
  const limit = metaByName['pd.profile_max_power'].max;
  if (type != 0 && field('voltage') * field('current') / 1000 > limit) {
    showToast('Not stored: voltage x current is above ' + limit / 1000 + ' W, the limit of the controller', true);
    return;
  }
  const stored = await setParams([[name('type'), 0], [name('voltage'), field('voltage')],
    [name('min_voltage'), type == 1 ? 0 : field('min_voltage')], [name('current'), field('current')],
    [name('type'), type]]);
  if (stored) {
    showToast('Object ' + line.dataset.pdo + ' stored. "Apply to controller" puts it into effect.');
  }
  line.dataset.dirty = '';
}

/**
 * @brief  Build the HTML of the rows that are the same for both kinds of ports: name, state after a start, fault
 *         recovery with its retry settings, the fault recovery state and the button that clears a fault.
 * @param  kind  'pd' or 'usba'.
 * @param  port  Port number, starting at 1.
 * @return HTML text of the rows.
 */
function portsGeneralHtml(kind, port) {
  const name = item => kind + '.' + item + '.' + port;
  return textRowHtml('Name', name('name'), 15) +
    configRowHtml('State after a start', name('startup'), STARTUP) +
    configRowHtml('Fault recovery', name('fault_recovery'), FAULT_RECOVERY) +
    configRowHtml('Largest number of retries (0 = no limit)', name('fault_retry_limit')) +
    configRowHtml('Delay before a retry [s]', name('fault_retry_delay')) +
    '<div class="row"><span>Fault recovery state</span><span id="poF">-</span></div>';
}

/**
 * @brief  Build the HTML of the cards of one USB-C port: general settings, power profile and protection
 *         settings. The value elements have the ids poN (name), pcS (profile state), pcM (changed), pcV (not
 *         validated), pcP and pcA (largest power stored and advertised) and pcT (state of the protection
 *         settings).
 * @param  port  Port number, starting at 1.
 * @return HTML text of the cards.
 */
function portsPdHtml(port) {
  let lines = '';
  for (let object = 1; object <= PDO_LAST; object++) {
    lines += pdoRowHtml(port, object);
  }
  return '<div class="card"><div class="sec"><h2 id="poN"></h2></div>' + portsGeneralHtml('pd', port) +
    '<div class="btns"><button class="btn" data-act="pd.fault_clear.' + port + '">Clear fault</button>' +
    '<button class="btn danger" data-act="pd.restart.' + port + '" data-confirm="Restart USB-C ' + port +
    '? The output is switched off for a moment.">Restart port</button></div></div>' +
    '<div class="card"><div class="sec"><h2>Power profile</h2><span><span class="pill" id="pcS">-</span> ' +
    '<span class="pill warn" id="pcM">changed, not applied</span> <span class="pill warn" id="pcV">' +
    'above 45 W: not validated</span></span></div>' +
    configRowHtml('Profile', 'pd.profile_mode.' + port, PROFILE_MODES) +
    '<div class="row"><span>Largest power in the stored profile</span><span class="mono" id="pcP">-</span></div>' +
    '<div class="row"><span>Largest power offered by the port</span><span class="mono" id="pcA">-</span></div>' +
    '<div class="scroll" style="margin-top:8px"><table><thead><tr><th>Object</th><th>Type</th><th>Voltage [mV]</th>' +
    '<th>Lowest voltage [mV] (PPS)</th><th>Current [mA]</th><th>Offered by the port</th><th></th></tr></thead>' +
    '<tbody>' + lines + '</tbody></table></div><div class="btns">' +
    '<button class="btn pri" data-act="pd.profile_apply.' + port + '" data-confirm="Put the stored profile of ' +
    'USB-C ' + port + ' into effect? The connected device receives new capabilities; a change back to the ' +
    'factory configuration restarts the port and interrupts the output.">Apply</button>' +
    '<button class="btn" data-act="pd.profile_copy.' + port + '" data-confirm="Replace the stored profile of ' +
    'USB-C ' + port + ' by the objects the port offers now?">Copy from port</button></div>' +
    '<div class="hint" style="margin-top:10px">"Factory configuration" keeps the objects the port was delivered ' +
    'with; the stored profile is then not used. A change is stored at once and takes effect with Apply. Object 1 ' +
    'is always fixed 5 V. Fixed objects: 5000 to ' + metaByName['pd.pdo2_voltage'].max + ' mV. PPS objects: ' +
    'lowest voltage from 3300 mV. Current up to ' + metaByName['pd.pdo2_current'].max + ' mA, voltage x current ' +
    'up to ' + metaByName['pd.profile_max_power'].max / 1000 + ' W. Voltages are stored in steps of 100 mV, ' +
    'currents in steps of 20 mA (PPS: 50 mA), rounded down. Operation above 45 W has not been validated on ' +
    'this hardware revision.</div></div>' +
    '<div class="card"><div class="sec"><h2>Protection</h2></div>' +
    PROT_ROWS.map(row => configRowHtml(row[0], 'pd.' + row[1] + '.' + port, row[2])).join('') +
    '<div class="row"><span>State of the protection settings</span><span id="pcT">-</span></div>' +
    '<div class="btns"><button class="btn" data-act="pd.prot_copy.' + port + '" data-confirm="Replace the stored ' +
    'protection settings of USB-C ' + port + ' by the values the port uses now?">Copy from port</button></div></div>';
}

/**
 * @brief  Build the HTML of the cards of one USB-A port: general settings, limits and the settings of the
 *         measurement. The value elements have the ids poN (name), ucA (settings written) and ucF (full scale).
 * @param  port  Port number, starting at 1.
 * @return HTML text of the cards.
 */
function portsUsbaHtml(port) {
  const name = item => 'usba.' + item + '.' + port;
  return '<div class="card"><div class="sec"><h2 id="poN"></h2></div>' + portsGeneralHtml('usba', port) +
    '<div class="btns"><button class="btn" data-act="' + name('fault_clear') + '">Clear fault</button></div></div>' +
    '<div class="card"><div class="sec"><h2>Limits</h2></div>' +
    configRowHtml('Upper voltage limit [mV]', name('voltage_high')) +
    configRowHtml('Lower voltage limit [mV]', name('voltage_low')) +
    configRowHtml('Upper current limit [mA]', name('current_high')) +
    configRowHtml('Lower current limit [mA]', name('current_low')) +
    configRowHtml('Limits that raise the alert', name('alert_enable'), ALERTS) +
    '<div class="hint" style="margin-top:10px">A violated limit is reported; it does not switch the port off. ' +
    'The current limiting of the port is fixed and cannot be set.</div></div>' +
    '<div class="card"><div class="sec"><h2>Measurement</h2><span class="pill" id="ucA">-</span></div>' +
    configRowHtml('Current sampling time', name('current_sample_time'), CURRENT_TIMES) +
    configRowHtml('Current averaging', name('current_averaging'), AVERAGING) +
    configRowHtml('Range of the current measurement', name('current_range'), RANGES) +
    configRowHtml('Voltage sampling time', name('voltage_sample_time'), VOLTAGE_TIMES) +
    configRowHtml('Voltage averaging', name('voltage_averaging'), AVERAGING) +
    '<div class="row"><span>Full scale of the current measurement</span><span class="mono" id="ucF">-</span></div>' +
    '</div>';
}

/**
 * @brief  Click handler of a button of the port selection. Shows the port named in its data attributes.
 * @param  event  Click event of the button.
 * @return None
 */
function onPortSelect(event) {
  portsSelected.kind = event.currentTarget.dataset.kind;
  portsSelected.number = Number(event.currentTarget.dataset.port);
  refresh();
}

/**
 * @brief  Create the elements of the page: the port selection and the container of the port that is shown.
 * @param  root  Element of the page.
 * @return None
 */
function portsBuild(root) {
  let buttons = '';
  for (const kind of ['pd', 'usba']) {
    for (let number = 1; number <= params[kind + '.count']; number++) {
      buttons += '<button class="btn" data-kind="' + kind + '" data-port="' + number + '"></button>';
    }
  }
  root.innerHTML = '<div class="btns" id="poSel" style="margin-top:0">' + buttons + '</div>' +
    '<div id="poBody" style="margin-top:14px"></div>';
  for (const button of byId('poSel').children) {
    button.onclick = onPortSelect;
  }
}

/**
 * @brief  Show the values of a USB-C port that are not input fields: profile state, the markers of a change that
 *         has not been applied and of a profile above the factory power, the largest power stored and offered,
 *         the objects the port offers, the fields of the stored objects and the state of the protection
 *         settings. The fields of an object line that has been edited or has the focus keep their content.
 * @param  port  Port number, starting at 1.
 * @return None
 */
function portsRenderPd(port) {
  const index = port - 1;
  const state = PROFILE_STATES[params['pd.profile_state'][index]] || ['-', ''];
  setPill(byId('pcS'), state[0], state[1]);
  byId('pcT').textContent = PROT_STATES[params['pd.prot_state'][index]] || '-';
  byId('pcM').hidden = !params['pd.profile_modified'][index];
  byId('pcV').hidden = !(params['pd.profile_max_power'][index] > FACTORY_POWER_MW);
  byId('pcP').textContent = paramText('pd.profile_max_power', index);
  byId('pcA').textContent = paramText('pd.advertised_max_power', index);
  for (let object = 1; object <= PDO_LAST; object++) {
    byId('pcR' + port + '_' + object).textContent = paramText('pd.advertised' + object, index);
  }
  for (const line of byId('poBody').querySelectorAll('tr[data-pdo]')) {
    if (!line.dataset.dirty && !line.contains(document.activeElement)) {
      for (const field of line.querySelectorAll('[data-f]')) {
        field.value = params['pd.pdo' + line.dataset.pdo + '_' + field.dataset.f][index];
      }
      line.querySelector('[data-f=min_voltage]').disabled = line.querySelector('[data-f=type]').value != 2;
    }
  }
}

/**
 * @brief  Show the page: the port selection with the port names and the port that is selected. The elements of
 *         the port are created when another port is selected.
 * @param  None
 * @return None
 */
function portsRender() {
  const kind = portsSelected.kind;
  const port = portsSelected.number;
  const index = port - 1;
  const title = (kind == 'pd' ? 'USB-C ' : 'USB-A ') + port;
  const body = byId('poBody');
  for (const button of byId('poSel').children) {
    const text = (button.dataset.kind == 'pd' ? 'USB-C ' : 'USB-A ') + button.dataset.port;
    const name = params[button.dataset.kind + '.name'][button.dataset.port - 1];
    button.textContent = name ? text + ' - ' + name : text;
    button.classList.toggle('sel', button.dataset.kind == kind && button.dataset.port == port);
  }
  if (portsShown != kind + port) {
    body.innerHTML = kind == 'pd' ? portsPdHtml(port) : portsUsbaHtml(port);
    bindFields(body);
    for (const field of body.querySelectorAll('[data-f]')) {
      field.onchange = onPdoInput;
      field.oninput = onPdoInput;
    }
    for (const button of body.querySelectorAll('[data-store]')) {
      button.onclick = onPdoStore;
    }
    portsShown = kind + port;
  }
  byId('poN').textContent = title;
  byId('poF').textContent = (PORTS_FAULT_STATES[params[kind + '.fault_state'][index]] || '-') + ', retries: ' +
    paramText(kind + '.fault_retries', index);
  if (kind == 'pd') {
    portsRenderPd(port);
  } else {
    const written = params['usba.config_applied'][index];
    setPill(byId('ucA'), written ? 'settings in effect' : 'settings not in effect', written ? 'good' : 'warn');
    byId('ucF').textContent = paramText('usba.full_scale', index);
  }
}

registerPage('ports', { period: 3000, needs: () => [portsSelected.kind + '.*', 'pd.name', 'usba.name'],
  build: portsBuild, render: portsRender });
