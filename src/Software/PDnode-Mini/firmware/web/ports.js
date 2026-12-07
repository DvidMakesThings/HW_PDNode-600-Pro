/**
 * @file   ports.js
 * @brief  Port setup page of the PDNode-Mini web interface. The tabs at the top select the profile library or one
 *         port. Profiles: power profiles that are defined once, stored on the device and assigned to any number
 *         of PD ports. PD port: name, behaviour at power-up and after a fault, and the voltages the port offers
 *         (factory profile, a library profile or a table of its own). USB-A port: name, behaviour and warning
 *         limits. Protection and measurement settings are on the Advanced options page.
 */
'use strict';

/** Texts of the power-up behaviour. */
const STARTUP = ['Off', 'On', 'Same as before power-off'];
/** Texts of the fault recovery. */
const FAULT_RECOVERY = ['Stay off until cleared', 'Retry automatically'];
/** Text and pill style of pd.profile_state. */
const PROFILE_STATES = [['factory profile in use', ''], ['in use', 'good'], ['waiting for the port', 'warn'],
  ['writing failed', 'bad']];
/** Texts of the object types. */
const PDO_TYPES = ['Off', 'Fixed', 'PPS'];
/** Number of the last object of a profile. */
const PDO_LAST = 7;
/** Lowest voltage of a PPS object in V; the controller is set up for 3.3 V applications. */
const PPS_MIN_V = 3.3;
/** Power of the factory profile in mW; a profile above it is marked as not validated. */
const FACTORY_POWER_MW = 45000;
/** Objects of the factory profile of the MPQ4242-0001 (45 W: 5 V, 9 V and 15 V at 3 A, 20 V at 2.25 A), shown
 *  while the controller cannot be read. Same values as CFG_PD_PROFILE_DEFAULT. */
const FACTORY_PDOS = [[1, 5, 3], [1, 9, 3], [1, 15, 3], [1, 20, 2.25], [0, 0, 0], [0, 0, 0], [0, 0, 0]];
/** Texts of usba.alert_enable. */
const ALERTS = ['Nothing', 'Voltage', 'Current', 'Voltage and current'];
/** Texts of the fault recovery state. */
const PORTS_FAULT_STATES = ['no fault', 'off, waiting for the next try', 'off after a fault'];
/** Tab that is shown: kind 'lib' (profile library), 'pd' or 'usba', and the port number. */
const portsSelected = { kind: 'pd', number: 1 };
/** Library profile shown on the Profiles tab; 0 = a new profile. */
let libSelected = 1;
/** Profile whose values a new profile starts with. */
let libBase = 1;
/** Tab and profile the page elements were built for. */
let portsShown = '';

/**
 * @brief  Format a number with at most two decimal places and no trailing zeros.
 * @param  value  Number.
 * @return Text.
 */
function shortNumber(value) {
  return String(Number(value.toFixed(2)));
}

/**
 * @brief  Describe an object of a profile: "20 V  5 A  100 W", for PPS "3.3-21 V  3 A  63 W".
 * @param  values  Object as returned by pdoLineValues().
 * @return Text, "-" for an object that is off.
 */
function offerText(values) {
  if (values.type == 0) {
    return '-';
  }
  const range = values.type == 2 ? shortNumber(values.min) + '-' : '';
  return range + shortNumber(values.voltage) + ' V  ' + shortNumber(values.current) + ' A  ' +
    shortNumber(values.voltage * values.current) + ' W';
}

/**
 * @brief  Shorten an object the port reports (pd.advertised<k>, "fixed 20000 mV 5000 mA" or
 *         "pps 3300-21000 mV 3000 mA") to volts and amperes.
 * @param  text  Text of the device, or null when it is not available.
 * @return Text, "-" for an object that is off or not available.
 */
function advertisedText(text) {
  const values = advertisedValues(text);
  if (!values || values.type == 0) {
    return '-';
  }
  return (values.type == 2 ? shortNumber(values.min) + '-' : '') + shortNumber(values.voltage) + ' V  ' +
    shortNumber(values.current) + ' A';
}

/**
 * @brief  Decode an object the port reports (pd.advertised<k>).
 * @param  text  Text of the device: "off", "fixed <mV> mV <mA> mA" or "pps <mV>-<mV> mV <mA> mA"; null when it is
 *               not available.
 * @return Object as returned by pdoLineValues(), or null when the text is not available.
 */
function advertisedValues(text) {
  let match = /^fixed ([0-9]+) mV ([0-9]+) mA$/.exec(text || '');
  if (match) {
    return { type: 1, voltage: match[1] / 1000, min: 0, current: match[2] / 1000 };
  }
  match = /^pps ([0-9]+)-([0-9]+) mV ([0-9]+) mA$/.exec(text || '');
  if (match) {
    return { type: 2, voltage: match[2] / 1000, min: match[1] / 1000, current: match[3] / 1000 };
  }
  return text == 'off' ? { type: 0, voltage: 0, min: 0, current: 0 } : null;
}

/**
 * @brief  Show fixed values in a table row of a profile, for example the objects of the factory profile. The row
 *         is locked.
 * @param  line    Table row.
 * @param  values  Object as returned by advertisedValues().
 * @return None
 */
function pdoShow(line, values) {
  const set = (name, value) => {
    const field = line.querySelector('[data-f=' + name + ']');
    if (field) {
      field.value = value;
    }
  };
  set('type', values.type);
  set('voltage', values.type ? values.voltage : '');
  set('current', values.type ? values.current : '');
  line.dataset.min = Math.round(values.min * 1000);
  line.dataset.dirty = '';
  pdoLineUpdate(line, false);
}

/**
 * @brief  Build the table of a profile. The fields carry data-f with the field name; the rows carry data-pdo
 *         with the object number.
 * @param  prefix   'pd' for the profile of a port, 'pdlib' for a library profile.
 * @param  withNow  true adds the column with the objects the port offers now.
 * @return HTML text.
 */
function pdoTableHtml(prefix, withNow) {
  const voltMax = metaByName[prefix + '.pdo2_voltage'].max / 1000;
  const ampMax = metaByName[prefix + '.pdo2_current'].max / 1000;
  const typeList = '<select data-f="type">' + PDO_TYPES.map((text, value) => '<option value="' + value + '">' + text +
    '</option>').join('') + '</select>';
  let lines = '';
  for (let object = 1; object <= PDO_LAST; object++) {
    lines += '<tr data-pdo="' + object + '"><td>' + object + '</td>' +
      (object == 1 ? '<td>Fixed</td><td class="mono">5</td>' : '<td>' + typeList + '</td><td><input type="number" ' +
        'data-f="voltage" min="' + PPS_MIN_V + '" max="' + voltMax + '" step="0.1"></td>') +
      '<td><input type="number" data-f="current" min="0" max="' + ampMax + '" step="0.05"></td>' +
      '<td class="mono" data-offer="1">-</td>' + (withNow ? '<td class="mono" data-now="1">-</td>' : '') + '</tr>';
  }
  return '<div class="scroll"><table class="pdo"><thead><tr><th>No.</th><th>Type</th><th>Voltage [V]</th>' +
    '<th>Max current [A]</th><th>Offers</th>' + (withNow ? '<th>Offered now</th>' : '') + '</tr></thead><tbody>' +
    lines + '</tbody></table></div>';
}

/**
 * @brief  Read the fields of a table row of a profile.
 * @param  line  Table row.
 * @return Object with type (0 off, 1 fixed, 2 PPS), voltage, min (lowest PPS voltage) in V and current in A.
 */
function pdoLineValues(line) {
  const value = name => {
    const field = line.querySelector('[data-f=' + name + ']');
    return field ? Number(field.value) || 0 : 0;
  };
  const min = Number(line.dataset.min) / 1000 || PPS_MIN_V;
  return line.dataset.pdo == 1 ? { type: 1, voltage: 5, min: 0, current: value('current') } :
    { type: value('type'), voltage: value('voltage'), min: line.dataset.dirty ? PPS_MIN_V : min,
      current: value('current') };
}

/**
 * @brief  Show the offer of a table row and enable the fields that belong to its type.
 * @param  line      Table row.
 * @param  editable  false locks all fields.
 * @return None
 */
function pdoLineUpdate(line, editable) {
  const values = pdoLineValues(line);
  for (const field of line.querySelectorAll('[data-f]')) {
    field.disabled = !editable || (field.dataset.f != 'type' && values.type == 0);
  }
  line.querySelector('[data-offer]').textContent = offerText(values);
}

/**
 * @brief  Fill the rows of a profile table with the stored values. A row that is being edited keeps its content.
 * @param  table     Element that holds the table.
 * @param  prefix    'pd' or 'pdlib'.
 * @param  index     Port or profile index, starting at 0.
 * @param  editable  false locks all fields.
 * @return None
 */
function pdoFill(table, prefix, index, editable) {
  for (const line of table.querySelectorAll('tr[data-pdo]')) {
    const object = line.dataset.pdo;
    if (!line.dataset.dirty && !line.contains(document.activeElement)) {
      for (const field of line.querySelectorAll('[data-f]')) {
        const value = params[prefix + '.pdo' + object + '_' + field.dataset.f][index];
        field.value = field.dataset.f == 'type' ? value : value / 1000;
      }
      line.dataset.min = object == 1 ? 0 : params[prefix + '.pdo' + object + '_min_voltage'][index];
    }
    pdoLineUpdate(line, editable);
  }
}

/**
 * @brief  Input handler of a field of a profile table: mark the row as changed, show its offer and show the
 *         marker of unsaved changes (element with data-edited inside the card).
 * @param  event  Input or change event of the field.
 * @return None
 */
function onPdoInput(event) {
  const line = event.currentTarget.closest('tr');
  line.dataset.dirty = '1';
  pdoLineUpdate(line, true);
  event.currentTarget.closest('.card').querySelector('[data-edited]').hidden = false;
}

/**
 * @brief  Connect the fields of a profile table to onPdoInput().
 * @param  table  Element that holds the table.
 * @return None
 */
function pdoBind(table) {
  for (const field of table.querySelectorAll('[data-f]')) {
    field.onchange = onPdoInput;
    field.oninput = onPdoInput;
  }
}

/**
 * @brief  Check and store the changed rows of a profile table. Every object is written with one request in the
 *         order type 0, voltage, lowest voltage, current, type; a PPS object always starts at 3.3 V.
 * @param  table   Element that holds the table.
 * @param  prefix  'pd' or 'pdlib'.
 * @param  number  Port or profile number.
 * @return Promise of true when every changed row was stored.
 */
async function pdoSave(table, prefix, number) {
  const limit = metaByName[prefix == 'pd' ? 'pd.profile_max_power' : 'pdlib.max_power'].max / 1000;
  const lines = Array.from(table.querySelectorAll('tr[data-dirty="1"]'));
  for (const line of lines) {
    const values = pdoLineValues(line);
    let problem = '';
    if (values.type != 0 && values.voltage * values.current > limit) {
      problem = shortNumber(values.voltage * values.current) + ' W is above the ' + limit + ' W the port can deliver';
    } else if (values.type == 1 && values.voltage < 5) {
      problem = 'a fixed voltage needs 5 V or more';
    } else if (values.type == 2 && values.voltage <= PPS_MIN_V) {
      problem = 'a PPS range needs a voltage above ' + PPS_MIN_V + ' V';
    }
    if (problem) {
      showToast('Row ' + line.dataset.pdo + ': ' + problem + '. Nothing was saved.', true);
      return false;
    }
  }
  for (const line of lines) {
    const values = pdoLineValues(line);
    const name = item => prefix + '.pdo' + line.dataset.pdo + '_' + item + '.' + number;
    const milli = value => Math.round(value * 1000);
    const fields = line.dataset.pdo == 1 ? [[name('current'), milli(values.current)]] :
      [[name('type'), 0], [name('voltage'), milli(values.voltage)],
        [name('min_voltage'), values.type == 2 ? milli(PPS_MIN_V) : 0], [name('current'), milli(values.current)],
        [name('type'), values.type]];
    if (!await setParams(fields)) {
      return false;
    }
    line.dataset.dirty = '';
  }
  return true;
}

/**
 * @brief  Text of the profile a PD port uses.
 * @param  index  Port index, starting at 0.
 * @return Text.
 */
function portProfileText(index) {
  const source = params['pd.profile_source'][index];
  if (params['pd.profile_mode'][index] == 0) {
    return 'factory profile';
  }
  return source ? params['pdlib.name'][source - 1] || 'Profile ' + source : 'own table';
}

/**
 * @brief  Library profiles that are in use (have a name).
 * @param  None
 * @return Array of profile numbers.
 */
function libProfiles() {
  const list = [];
  for (let number = 1; number <= params['pdlib.count']; number++) {
    if (params['pdlib.name'][number - 1]) {
      list.push(number);
    }
  }
  return list;
}

/**
 * @brief  Build the Profiles tab: one button per profile and "New profile" while a place is free, the name and the
 *         table of the selected profile with Save and Delete, and the ports that use the profile. libSelected 0
 *         shows a new profile, filled with the values of libBase.
 * @param  None
 * @return HTML text.
 */
function libHtml() {
  let buttons = '';
  let ports = '';
  for (const number of libProfiles()) {
    buttons += '<button class="btn" data-lib="' + number + '"></button>';
  }
  if (libProfiles().length < params['pdlib.count']) {
    buttons += '<button class="btn" data-lib="0">+ New profile</button>';
  }
  for (let number = 1; number <= params['pd.count']; number++) {
    ports += '<label class="check"><input type="checkbox" data-use="' + number + '"><span>' + portLabel('pd', number) +
      '</span><span class="hint" id="luS' + number + '"></span></label>';
  }
  return '<div class="card"><div class="sec"><h2>Power profiles</h2><span class="hint">Up to ' +
    params['pdlib.count'] + ' profiles, stored in the unit</span></div><div class="note">Define the voltages once, ' +
    'then use the profile on as many PD ports as you like. Saving under a new name adds a profile; saving under ' +
    'the name of an existing profile replaces it.</div><div class="btns" id="libSel">' + buttons + '</div></div>' +
    '<div class="card"><div class="sec"><h2 id="libN"></h2><span><span class="pill warn" data-edited="1" hidden>' +
    'edited, not saved</span> <span class="pill" id="libP">-</span></span></div>' +
    '<div class="row"><span>Name</span><input type="text" id="libName" maxlength="15"></div>' +
    pdoTableHtml('pdlib', false) + '<div class="btns"><button class="btn pri" id="libSave">Save profile</button>' +
    (libSelected ? '<button class="btn danger" id="libDel">Delete profile</button>' : '') + '</div>' +
    '<div class="hint" style="margin-top:10px">' + pdoHint('pdlib') + '</div></div>' +
    (libSelected ? '<div class="card"><div class="sec"><h2>Ports using this profile</h2></div><div class="checks">' +
      ports + '</div><div class="btns"><button class="btn pri" id="libUse">Apply to the selected ports</button>' +
      '</div></div>' : '');
}

/**
 * @brief  Text that explains the rules of a profile table.
 * @param  prefix  'pd' or 'pdlib'.
 * @return Text.
 */
function pdoHint(prefix) {
  return 'Fixed: 5 to ' + metaByName[prefix + '.pdo2_voltage'].max / 1000 + ' V. PPS: the device may ask for any ' +
    'voltage from ' + PPS_MIN_V + ' V up to the voltage of the row. At most ' +
    metaByName[prefix + '.pdo2_current'].max / 1000 + ' A and 100 W per row. Row 1 is always 5 V. Operation above ' +
    '45 W has not been validated on this hardware revision.';
}

/**
 * @brief  Click handler of a profile button of the Profiles tab. "New profile" starts from the values of the
 *         profile shown before.
 * @param  event  Click event of the button.
 * @return None
 */
function onLibSelect(event) {
  const number = Number(event.currentTarget.dataset.lib);
  if (number == 0 && libSelected) {
    libBase = libSelected;
  }
  libSelected = number;
  refresh();
}

/**
 * @brief  Ports that follow a library profile and use their stored profile.
 * @param  profile  Profile number.
 * @return Array of port numbers.
 */
function libUsers(profile) {
  const users = [];
  for (let number = 1; number <= params['pd.count']; number++) {
    if (params['pd.profile_source'][number - 1] == profile && params['pd.profile_mode'][number - 1] == 1) {
      users.push(number);
    }
  }
  return users;
}

/**
 * @brief  Profile a name is saved under: the profile that already has this name (letter case is ignored), otherwise
 *         the first place that is free.
 * @param  name  Name, without spaces at the ends.
 * @return Profile number; 0 when the name is new and all places are taken.
 */
function libTarget(name) {
  const existing = libProfiles().find(number => params['pdlib.name'][number - 1].toLowerCase() == name.toLowerCase());
  if (existing) {
    return existing;
  }
  for (let number = 1; number <= params['pdlib.count']; number++) {
    if (!params['pdlib.name'][number - 1]) {
      return number;
    }
  }
  return 0;
}

/**
 * @brief  Click handler of "Save profile". The name decides where the table goes: the profile with this name is
 *         replaced (after a confirmation when it is not the one shown), a new name adds a profile. Every row is
 *         written, then the name; afterwards the ports that use the profile get it after a confirmation.
 * @param  None
 * @return Promise without a value.
 */
async function onLibSave() {
  const name = byId('libName').value.trim();
  const card = byId('libSave').closest('.card');
  if (!name) {
    showToast('Enter a name for the profile', true);
    return;
  }
  const profile = libTarget(name);
  if (!profile) {
    showToast('All ' + params['pdlib.count'] + ' profiles are in use. Delete one first.', true);
    return;
  }
  const replaces = !!params['pdlib.name'][profile - 1];
  if (replaces && profile != libSelected && !confirm('Replace the profile "' + params['pdlib.name'][profile - 1] +
      '" by this table?')) {
    return;
  }
  for (const line of card.querySelectorAll('tr[data-pdo]')) {
    line.dataset.dirty = '1';
  }
  const stored = replaces ? params['pdlib.name'][profile - 1] : name;
  if (!await pdoSave(card, 'pdlib', profile) || !await setParams([['pdlib.name.' + profile, stored]])) {
    return;
  }
  card.querySelector('[data-edited]').hidden = true;
  byId('libName').dataset.dirty = '';
  libSelected = profile;
  const users = libUsers(profile);
  if (users.length && confirm('Send the changed profile to ' + users.map(number => portLabel('pd', number))
    .join(', ') + ' now? Connected devices can lose power for a moment.')) {
    if (await setParams([['pdlib.apply.' + profile, 1]])) {
      showToast('Profile saved and sent to the ports');
    }
    return;
  }
  showToast(replaces ? 'Profile saved' : 'Profile "' + name + '" added');
}

/**
 * @brief  Click handler of "Delete profile": after a confirmation the profile is removed. Ports that used it keep
 *         its voltages as their own table.
 * @param  None
 * @return Promise without a value.
 */
async function onLibDelete() {
  const profile = libSelected;
  const users = libUsers(profile);
  if (!confirm('Delete the profile "' + params['pdlib.name'][profile - 1] + '"?' + (users.length ? ' ' +
      users.map(number => portLabel('pd', number)).join(', ') + ' keep its voltages as their own table.' : ''))) {
    return;
  }
  if (await setParams([['pdlib.name.' + profile, '']])) {
    showToast('Profile deleted');
    libSelected = libProfiles().find(number => number != profile) || 0;
  }
}

/**
 * @brief  Click handler of "Apply to the selected ports": a selected port that does not use the profile yet takes
 *         it and applies it; a port that is no longer selected keeps its voltages as a table of its own.
 * @param  None
 * @return Promise without a value.
 */
async function onLibUse() {
  const profile = libSelected;
  const users = libUsers(profile);
  const fields = [];
  const added = [];
  for (const box of document.querySelectorAll('[data-use]')) {
    const number = Number(box.dataset.use);
    if (box.checked && !users.includes(number)) {
      fields.push(['pd.profile_source.' + number, profile], ['pd.profile_apply.' + number, 1]);
      added.push(portLabel('pd', number));
    } else if (!box.checked && params['pd.profile_source'][number - 1] == profile) {
      fields.push(['pd.profile_source.' + number, 0]);
    }
  }
  if (!fields.length) {
    showToast('Nothing to change');
    return;
  }
  if (added.length && !confirm(added.join(', ') + ' will offer the voltages of this profile now. Connected devices ' +
      'can lose power for a moment.')) {
    return;
  }
  if (await setParams(fields)) {
    showToast('Done');
  }
  for (const box of document.querySelectorAll('[data-use]')) {
    box.dataset.dirty = '';
  }
}

/**
 * @brief  Change handler of a port check box of the Profiles tab: keep the choice until it is applied.
 * @param  event  Change event of the box.
 * @return None
 */
function onUseChange(event) {
  event.currentTarget.dataset.dirty = '1';
}

/**
 * @brief  Show the Profiles tab. A profile that no longer exists is replaced by the first one.
 * @param  None
 * @return None
 */
function libRender() {
  const named = libProfiles();
  if (libSelected && !named.includes(libSelected)) {
    libSelected = named[0] || 0;
    refresh();
    return;
  }
  const source = libSelected || (named.includes(libBase) ? libBase : named[0] || 1);
  const index = source - 1;
  const power = params['pdlib.max_power'][index];
  const field = byId('libName');
  for (const button of byId('libSel').children) {
    if (button.dataset.lib != 0) {
      button.textContent = params['pdlib.name'][button.dataset.lib - 1];
    }
    button.classList.toggle('sel', button.dataset.lib == libSelected);
  }
  byId('libN').textContent = libSelected ? params['pdlib.name'][index] : 'New profile';
  if (!field.dataset.dirty && document.activeElement !== field) {
    field.value = libSelected ? params['pdlib.name'][index] : '';
  }
  setPill(byId('libP'), 'up to ' + formatWatt(power), power > FACTORY_POWER_MW ? 'warn' : '');
  pdoFill(byId('libSave').closest('.card'), 'pdlib', index, true);
  for (const box of document.querySelectorAll('[data-use]')) {
    const port = box.dataset.use - 1;
    if (!box.dataset.dirty) {
      box.checked = params['pd.profile_source'][port] == libSelected && params['pd.profile_mode'][port] == 1;
    }
    const alias = portName('pd', port + 1);
    byId('luS' + box.dataset.use).textContent = (alias ? alias + ', ' : '') + 'now: ' + portProfileText(port);
  }
}

/**
 * @brief  Build the rows that PD and USB-A ports share: name, power-up behaviour, fault recovery and state.
 * @param  kind  'pd' or 'usba'.
 * @param  port  Port number.
 * @return HTML text.
 */
function portsGeneralHtml(kind, port) {
  const name = item => kind + '.' + item + '.' + port;
  return textRowHtml('Name', name('name'), 15) +
    configRowHtml('At power-up', name('startup'), STARTUP) +
    configRowHtml('After a fault', name('fault_recovery'), FAULT_RECOVERY) +
    '<div id="poRetry">' + configRowHtml('Wait before a retry [s]', name('fault_retry_delay')) +
    configRowHtml('Number of retries (0 = no limit)', name('fault_retry_limit')) + '</div>' +
    '<div class="row"><span>State</span><span id="poF">-</span></div>';
}

/**
 * @brief  Build the heading of the first card of a port, with the link to its settings on the Advanced options
 *         page.
 * @param  kind  'pd' or 'usba'.
 * @param  link  Text of the link.
 * @return HTML text.
 */
function portsHeadHtml(kind, link) {
  return '<div class="sec"><h2 id="poN"></h2><button class="btn link" id="poAdv" title="Open on the Advanced ' +
    'options page"><span class="infoicon">i</span>' + link + '</button></div>';
}

/**
 * @brief  Build the cards of a PD port: general settings and offered voltages.
 * @param  port  Port number.
 * @return HTML text.
 */
function portsPdHtml(port) {
  const name = item => 'pd.' + item + '.' + port;
  return '<div class="card">' + portsHeadHtml('pd', 'Protection') + portsGeneralHtml('pd', port) +
    '<div class="btns"><button class="btn" data-act="' + name('fault_clear') + '">Clear fault</button>' +
    '<button class="btn" data-act="' + name('hard_reset') + '" data-confirm="Send a PD hard reset to the device on ' +
    portLabel('pd', port) + '? It negotiates again; its supply drops for a moment.">Renegotiate</button>' +
    '<button class="btn danger" data-act="' + name('restart') + '" data-confirm="Restart ' + portLabel('pd', port) +
    '? The output is switched off for a moment.">Restart port</button></div></div>' +

    '<div class="card"><div class="sec"><h2>Offered voltages</h2><span><span class="pill" id="pcS">-</span> ' +
    '<span class="pill warn" id="pcM">saved, not sent to the port</span> <span class="pill warn" data-edited="1" ' +
    'hidden>edited, not saved</span> <span class="pill warn" id="pcV">above 45 W: not validated</span></span></div>' +
    '<div class="row"><span>The port offers</span><select id="pcO"></select></div>' +
    '<div class="row"><span>Highest power</span><span class="mono" id="pcP">-</span></div>' +
    '<div class="hint" id="pcL" style="margin:6px 0"></div>' + pdoTableHtml('pd', true) +
    '<div class="btns" id="pcB"><button class="btn pri" id="pcSave">Save and apply</button>' +
    '<button class="btn" data-act="' + name('profile_copy') + '" data-confirm="Replace the table of ' +
    portLabel('pd', port) + ' by the voltages the port offers now?">Fill the table from the port</button></div>' +
    '<div class="hint" style="margin-top:10px">' + pdoHint('pd') + '</div></div>';
}

/**
 * @brief  Build the cards of a USB-A port: general settings and warning limits.
 * @param  port  Port number.
 * @return HTML text.
 */
function portsUsbaHtml(port) {
  const name = item => 'usba.' + item + '.' + port;
  return '<div class="card">' + portsHeadHtml('usba', 'Measurement') + portsGeneralHtml('usba', port) +
    '<div class="btns"><button class="btn" data-act="' + name('fault_clear') + '">Clear fault</button></div></div>' +
    '<div class="card"><div class="sec"><h2>Warning limits</h2></div>' +
    '<div class="note">A value outside its limits is reported as a warning. It does not switch the port off; the ' +
    'current limiting of the port is fixed.</div>' +
    configRowHtml('Warn about', name('alert_enable'), ALERTS) +
    configRowHtml('Voltage above [V]', name('voltage_high'), null, 1000) +
    configRowHtml('Voltage below [V]', name('voltage_low'), null, 1000) +
    configRowHtml('Current above [A]', name('current_high'), null, 1000) +
    configRowHtml('Current below [A]', name('current_low'), null, 1000) + '</div>';
}

/**
 * @brief  Value of the "The port offers" list for the present settings of a port.
 * @param  index  Port index, starting at 0.
 * @return 'f', 'l<profile>' or 'own'.
 */
function offerValue(index) {
  if (params['pd.profile_mode'][index] == 0) {
    return 'f';
  }
  return params['pd.profile_source'][index] ? 'l' + params['pd.profile_source'][index] : 'own';
}

/**
 * @brief  Change handler of "The port offers": after a confirmation the port takes the factory profile, a library
 *         profile or its own table, and the choice is applied.
 * @param  event  Change event of the list.
 * @return Promise without a value.
 */
async function onOfferChange(event) {
  const list = event.currentTarget;
  const port = portsSelected.number;
  const choice = list.value;
  const field = item => 'pd.' + item + '.' + port;
  let fields = [[field('profile_mode'), 0]];
  if (choice == 'own') {
    fields = [[field('profile_source'), 0], [field('profile_mode'), 1]];
  } else if (choice != 'f') {
    fields = [[field('profile_source'), Number(choice.slice(1))]];
  }
  list.dataset.dirty = '1';
  if (confirm(portLabel('pd', port) + ' will offer the new voltages now. Connected devices can lose power for a ' +
      'moment.') && await setParams(fields.concat([[field('profile_apply'), 1]]))) {
    showToast(portLabel('pd', port) + ': ' + list.selectedOptions[0].textContent);
  }
  list.dataset.dirty = '';
  refresh();
}

/**
 * @brief  Click handler of "Save and apply" of a port: store the changed rows of its own table, then send the
 *         table to the port.
 * @param  None
 * @return Promise without a value.
 */
async function onProfileSave() {
  const port = portsSelected.number;
  const card = byId('pcSave').closest('.card');
  if (!await pdoSave(card, 'pd', port)) {
    return;
  }
  card.querySelector('[data-edited]').hidden = true;
  if (await setParams([['pd.profile_apply.' + port, 1]])) {
    showToast('Saved and sent to ' + portLabel('pd', port));
  }
}

/**
 * @brief  Click handler of a tab button: show the profile library or a port.
 * @param  event  Click event of the button.
 * @return None
 */
function onPortSelect(event) {
  portsSelected.kind = event.currentTarget.dataset.kind;
  portsSelected.number = Number(event.currentTarget.dataset.port);
  refresh();
}

/**
 * @brief  Create the elements of the page: one tab button for the profiles and one per port, and the area of the
 *         selected tab.
 * @param  root  Element of the page.
 * @return None
 */
function portsBuild(root) {
  let buttons = '<button class="btn" data-kind="lib" data-port="1">Profiles</button><span class="tabgap"></span>';
  for (const kind of ['pd', 'usba']) {
    for (let number = 1; number <= params[kind + '.count']; number++) {
      buttons += '<button class="btn" data-kind="' + kind + '" data-port="' + number + '">' + portLabel(kind, number) +
        '</button>';
    }
    buttons += kind == 'pd' ? '<span class="tabgap"></span>' : '';
  }
  root.innerHTML = '<div class="btns tabs" id="poSel">' + buttons + '</div><div id="poBody"></div>';
  for (const button of byId('poSel').querySelectorAll('button')) {
    button.onclick = onPortSelect;
  }
}

/**
 * @brief  Build the elements of the selected tab and connect their handlers.
 * @param  body  Element of the tab area.
 * @return None
 */
function portsBuildTab(body) {
  const kind = portsSelected.kind;
  const port = portsSelected.number;
  if (kind == 'lib') {
    body.innerHTML = libHtml();
    for (const button of byId('libSel').children) {
      button.onclick = onLibSelect;
    }
    for (const box of body.querySelectorAll('[data-use]')) {
      box.onchange = onUseChange;
    }
    byId('libName').oninput = event => {
      event.currentTarget.dataset.dirty = '1';
      byId('libSave').closest('.card').querySelector('[data-edited]').hidden = false;
    };
    byId('libSave').onclick = onLibSave;
    if (byId('libDel')) {
      byId('libDel').onclick = onLibDelete;
      byId('libUse').onclick = onLibUse;
    }
  } else {
    body.innerHTML = kind == 'pd' ? portsPdHtml(port) : portsUsbaHtml(port);
    byId('poAdv').onclick = () => openPage('advanced', { kind, number: port });
    if (kind == 'pd') {
      byId('pcSave').onclick = onProfileSave;
      byId('pcO').onchange = onOfferChange;
    }
  }
  bindFields(body);
  pdoBind(body);
}

/**
 * @brief  Show a PD port: offered voltages, their state and the table.
 * @param  port  Port number.
 * @return None
 */
function portsRenderPd(port) {
  const index = port - 1;
  const state = PROFILE_STATES[params['pd.profile_state'][index]] || ['-', ''];
  const offer = offerValue(index);
  const list = byId('pcO');
  if (!list.dataset.dirty && document.activeElement !== list) {
    list.innerHTML = '<option value="f">Factory profile (45 W)</option>' + libProfiles().map(number =>
      '<option value="l' + number + '">Profile: ' + escapeHtml(params['pdlib.name'][number - 1]) + '</option>')
      .join('') + '<option value="own">Own table</option>';
    list.value = offer;
  }
  setPill(byId('pcS'), state[0], state[1]);
  byId('pcM').hidden = !params['pd.profile_modified'][index];
  byId('pcV').hidden = offer == 'f' || !(params['pd.profile_max_power'][index] > FACTORY_POWER_MW);
  byId('pcP').textContent = offer == 'f' ? '45 W' : paramText('pd.profile_max_power', index) + ' set, ' +
    paramText('pd.advertised_max_power', index) + ' offered now';
  byId('pcB').hidden = offer != 'own';
  const card = byId('pcSave').closest('.card');
  let fromController = true;
  pdoFill(card, 'pd', index, offer == 'own');
  for (const line of card.querySelectorAll('tr[data-pdo]')) {
    const advertised = params['pd.advertised' + line.dataset.pdo][index];
    line.querySelector('[data-now]').textContent = advertisedText(advertised);
    if (offer == 'f') {
      /* The factory profile is in the controller, not in the stored table: show what the controller offers. */
      const factory = FACTORY_PDOS[line.dataset.pdo - 1];
      const values = advertisedValues(advertised);
      fromController = fromController && !!values;
      pdoShow(line, values || { type: factory[0], voltage: factory[1], min: 0, current: factory[2] });
    }
  }
  byId('pcL').textContent = offer == 'own' ? '' : offer == 'f' ? 'The port offers the factory profile of its ' +
    'controller' + (fromController ? ', as read from the controller.' : '; the controller cannot be read now, the ' +
    'table shows the factory profile of the MPQ4242-0001.') + ' Select "Own table" to set the voltages here.' :
    'The table is a copy of the profile; change the profile on the Profiles tab.';
}

/**
 * @brief  Show the selected tab. Its elements are built again when another tab or profile was selected.
 * @param  None
 * @return None
 */
function portsRender() {
  const kind = portsSelected.kind;
  const port = portsSelected.number;
  const index = port - 1;
  const body = byId('poBody');
  const key = kind + port + (kind == 'lib' ? '.' + libSelected + '.' + libProfiles().join(',') : '');
  for (const button of byId('poSel').querySelectorAll('button')) {
    button.classList.toggle('sel', button.dataset.kind == kind && (kind == 'lib' || button.dataset.port == port));
  }
  if (portsShown != key) {
    portsBuildTab(body);
    portsShown = key;
  }
  if (kind == 'lib') {
    libRender();
    return;
  }
  const alias = portName(kind, port);
  byId('poN').textContent = portLabel(kind, port) + (alias ? '  ' + alias : '');
  byId('poRetry').hidden = params[kind + '.fault_recovery'][index] != 1;
  byId('poF').textContent = (PORTS_FAULT_STATES[params[kind + '.fault_state'][index]] || '-') +
    (params[kind + '.fault_recovery'][index] == 1 ? ', retries so far: ' + paramText(kind + '.fault_retries', index) :
      '');
  if (kind == 'pd') {
    portsRenderPd(port);
  }
}

/**
 * @brief  Parameter lists of the selected tab: only the values the tab shows.
 * @param  None
 * @return Array of lists.
 */
function portsNeeds() {
  const general = 'name,startup,fault_recovery,fault_retry_delay,fault_retry_limit,fault_state,fault_retries';
  if (portsSelected.kind == 'lib') {
    return ['pdlib.*', 'pd.name,profile_source,profile_mode'];
  }
  return portsSelected.kind == 'pd' ? ['pd.' + general + ',profile_mode,profile_source,profile_state,' +
    'profile_modified,profile_max_power,advertised*,pdo*', 'pdlib.count,name'] :
    ['usba.' + general + ',alert_enable,voltage_high,voltage_low,current_high,current_low'];
}

registerPage('ports', { period: 3000, needs: portsNeeds, build: portsBuild, render: portsRender });
