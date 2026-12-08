/**
 * @file   app.js
 * @brief  Core of the PDNode-Mini web interface. It holds what all pages share: the requests to the device, the
 *         formatting of values, the handling of input fields, switches and action buttons, the login and the
 *         navigation. A page is a script file of its own that is loaded when the page is opened for the first
 *         time. Only the page that is shown reads data: it names the parameters it shows and its refresh period,
 *         and the core requests these parameters (/api/params?p=...) with that period. Nothing is requested
 *         while the browser tab is hidden. A value the device reports as null is not available; it is shown as
 *         text and never as 0.
 */
'use strict';

/** Tag of the files of the web interface; part of their addresses, so that a browser keeps them. */
const ASSET_TAG = '@WEB_TAG@';
/** Titles of the pages, indexed by the page name, which is also the name of the script file. */
const PAGE_TITLES = { dashboard: 'Outputs', ports: 'Port setup', system: 'Settings',
  maintenance: 'Maintenance', diagnostics: 'Diagnostics', advanced: 'Advanced options' };
/** Second line of the navigation buttons, indexed by the page name. */
const PAGE_HINTS = { dashboard: 'Live values, on and off', ports: 'Profiles, PD and USB-A ports',
  system: 'Unit, network, SNMP, CAN', maintenance: 'Firmware update, calibration',
  diagnostics: 'Faults and event log', advanced: 'Protection, measurement' };
/** Arguments handed to a page when another page opens it, indexed by the page name. */
const pageArgs = {};
/** Parameters requested with every refresh, for the header and the side menu: lists of a group and its items. */
const COMMON = ['sys.label,health,unsaved,restart_required,meas_clearing', 'fw.state', 'auth.enabled', 'pd.count',
  'usba.count', 'in.voltage,current,power,pgood', 'net.link,active_ip,speed'];
/** Texts of the health flags in sys.health; the index is the bit number. */
const HEALTH = ['Internal supply rail low', 'Input voltage too low', 'Input voltage too high',
  'PD port not responding', 'PD port fault', 'USB-A port fault', 'Front USB port fault', 'Port expander',
  'Settings storage', 'Firmware storage', 'Ethernet', 'CAN bus-off', 'USB interface', 'USB-A measurement',
  'Measurement', 'Internal task stalled', 'PD power profile not applied', 'Settings memory not responding',
  'Ethernet interface not responding', 'USB-A limit violated'];
/** Meaning of the health flags and what to do; the index is the bit number. */
const HEALTH_INFO = [
  'The 3.3 V or 5 V rail inside the unit is out of range. Check the supply input; if it persists the unit needs ' +
    'service.',
  'The supply input is below the lowest allowed voltage. The PD ports reduce their power or switch off.',
  'The supply input is above the highest allowed voltage. Disconnect the supply and check it.',
  'The controller of a PD port that is switched on does not answer. Restart the port; if it persists the port ' +
    'needs service.',
  'The controller of a PD port reported a fault and switched its output off: over-current, over-temperature or a ' +
    'pin shorted to the supply. Check the device and the cable, then clear the fault on the Port setup page.',
  'The power switch of a USB-A port reported an overload and limited or switched off the output. Remove the ' +
    'device, then clear the fault on the Port setup page.',
  'The power switch of the front USB-A port reported an overload. Remove the memory stick or device.',
  'The port expander or the I2C switch of the PD ports does not answer. The PD ports cannot be switched.',
  'The settings could not be read or written. Changes are kept until the next restart only.',
  'The external flash for firmware updates is not detected. Updates are not possible.',
  'The network stack or the Ethernet interface could not be started.',
  'The CAN controller stopped sending after too many errors. Check wiring, termination and bit rate.',
  'The USB interface could not be started.',
  'The power monitor of the USB-A ports does not answer. USB-A values are not available.',
  'A measurement of the analog inputs failed. Supply and output values are not available.',
  'An internal task stopped responding. The unit restarts through its watchdog.',
  'A power profile or protection settings could not be written to a PD port controller. Use Save and apply ' +
    'again, or restart the port.',
  'The settings memory does not answer.',
  'The Ethernet interface chip does not answer.',
  'A measured value of a USB-A port is outside the warning limits set on the Port setup page. The port is not ' +
    'switched off.'];
/** Health flag: a measurement of the analog inputs failed. */
const HEALTH_ADC = 1 << 14;
/** Text shown for a value that the device reports as not available. */
const NOT_AVAILABLE = 'not available';
/** Flag in /api/meta: the parameter can be read. */
const FLAG_READ = 1;
/** Flag in /api/meta: the parameter can be written. */
const FLAG_WRITE = 2;
/** Flag in /api/meta: writing the parameter triggers an action. */
const FLAG_ACTION = 8;
/** Flag in /api/meta: the parameter is not part of the SNMP tree. */
const FLAG_NOSNMP = 16;
/** Type in /api/meta: boolean. */
const TYPE_BOOL = 0;
/** Header of a request with a form-encoded body. */
const FORM = { 'Content-Type': 'application/x-www-form-urlencoded' };
/** Time a message stays visible in ms. */
const TOAST_MS = 2600;
/** Refresh period in ms while no page is shown. */
const IDLE_MS = 2000;
/** Time after which a request to the device is given up, in ms. */
const REQUEST_TIMEOUT_MS = 5000;
/** Failed refreshes in a row after which the connection is shown as lost. The device serves one connection at a
 *  time, so a single request can fail while it is busy. */
const OFFLINE_AFTER = 3;
/** Failed refreshes in a row. */
let failures = 0;
/** Last values received from the device, indexed by parameter name. Holds only what the pages asked for. */
const params = {};
/** Parameter descriptions received so far, indexed by the parameter name. */
const metaByName = {};
/** Parameter lists whose descriptions have been read; the index is the list. */
const metaLoaded = {};
/** Pages whose script has been loaded, indexed by the page name; filled by registerPage(). */
const PAGES = {};
/** Page that is shown, or null. */
let current = null;
/** Timer of the next refresh. */
let timer = 0;
/** True while a refresh runs. */
let busy = false;
/** True when a refresh was asked for while one was running. */
let again = false;
/** Counts the page changes, so that a page that finishes loading late is not shown. */
let navTicket = 0;
/** Timer that hides the message box. */
let toastTimer = 0;

/**
 * @brief  Look up an element of the page.
 * @param  id  Value of the id attribute.
 * @return The element, or null when no element has this id.
 */
function byId(id) {
  return document.getElementById(id);
}

/**
 * @brief  Show a message in the box at the lower right corner. The box is hidden after TOAST_MS; a new message
 *         replaces the one shown and restarts the time.
 * @param  text     Message text.
 * @param  isError  True marks the message as an error; may be omitted.
 * @return None
 */
function showToast(text, isError) {
  const box = byId('toast');
  box.textContent = text;
  box.className = 'show' + (isError ? ' err' : '');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => { box.className = ''; }, TOAST_MS);
}

/**
 * @brief  Send a request to the device and read the JSON reply. The request is sent without cache and with the
 *         session cookie, and given up after REQUEST_TIMEOUT_MS. On status 401 the login form is shown and the
 *         request fails with the error 'login'; the login request itself is excluded from this, its reply is
 *         returned.
 * @param  url      Address of the request.
 * @param  options  Additional fetch() options (method, headers, body); may be omitted.
 * @return Promise of the decoded reply.
 */
async function api(url, options) {
  const abort = new AbortController();
  const timeout = setTimeout(() => abort.abort(), REQUEST_TIMEOUT_MS);
  try {
    const response = await fetch(url, Object.assign({ cache: 'no-store', credentials: 'same-origin',
      signal: abort.signal }, options || {}));
    if (response.status == 401 && url != '/api/login') {
      byId('login').classList.add('show');
      throw new Error('login');
    }
    return await response.json();
  } finally {
    clearTimeout(timeout);
  }
}

/**
 * @brief  Send a POST request with a form-encoded body (name=value&name=value). The pairs are sent in the order
 *         given; the device processes them in this order.
 * @param  url     Address of the request.
 * @param  fields  Object with the names and values to send, or an array of [name, value] pairs when a name
 *                 occurs more than once.
 * @return Promise of the decoded reply, see api().
 */
function post(url, fields) {
  const body = (Array.isArray(fields) ? fields : Object.entries(fields))
    .map(pair => encodeURIComponent(pair[0]) + '=' + encodeURIComponent(pair[1]))
    .join('&');
  return api(url, { method: 'POST', headers: FORM, body });
}

/**
 * @brief  Write parameters to the device. A value rejected by the device is reported with the parameter name and
 *         the reason, a failed request as a lost connection; nothing is reported when a login is required, because
 *         api() shows the login form. The data is refreshed after every reply.
 * @param  fields  Object with parameter names and new values, or an array of [name, value] pairs that are
 *                 written in the order given; a per-port parameter is named name.number.
 * @return Promise of true when the device accepted all values, otherwise false.
 */
async function setParams(fields) {
  const request = post('/api/set', fields);
  try {
    const reply = await request;
    if (!reply.ok) {
      showToast((reply.name ? reply.name + ': ' : '') + reply.error, true);
    }
    refresh();
    return reply.ok;
  } catch (error) {
    if (error.message != 'login') {
      showToast('No connection to the device', true);
    }
    return false;
  }
}

/**
 * @brief  Write the opposite of a boolean state to a parameter.
 * @param  name  Parameter name.
 * @param  on    Present state of the parameter.
 * @return Promise of setParams().
 */
function toggleParam(name, on) {
  return setParams({ [name]: on ? 0 : 1 });
}

/**
 * @brief  Read a value from the last /api/params reply by the name used in /api/set. A name that ends with a
 *         number, for example pd.name.2, addresses one element of a per-port parameter; the numbers start at 1.
 * @param  name  Parameter name.
 * @return The value; an empty string when the parameter does not exist or its value is not available.
 */
function paramValue(name) {
  const parts = name.split('.');
  const last = parts[parts.length - 1];
  if (/^[0-9]+$/.test(last)) {
    const values = params[parts.slice(0, -1).join('.')];
    const value = values ? values[last - 1] : '';
    return value === null || value === undefined ? '' : value;
  }
  return params[name] === null || params[name] === undefined ? '' : params[name];
}

/**
 * @brief  Replace the characters that have a meaning in HTML by entities.
 * @param  text  Text to convert.
 * @return Text that can be inserted into HTML.
 */
function escapeHtml(text) {
  const span = document.createElement('span');
  span.textContent = text;
  return span.innerHTML;
}

/**
 * @brief  Format a voltage with two decimal places.
 * @param  millivolt  Voltage in mV.
 * @return Text in volts with the unit.
 */
function formatVolt(millivolt) {
  return (millivolt / 1000).toFixed(2) + ' V';
}

/**
 * @brief  Format a current with two decimal places. A current is always shown as its magnitude.
 * @param  milliamp  Current in mA.
 * @return Text in amperes with the unit.
 */
function formatAmp(milliamp) {
  return (Math.abs(milliamp) / 1000).toFixed(2) + ' A';
}

/**
 * @brief  Format a value in thousandths of its unit with as few decimal places as needed: 5000 gives "5",
 *         2250 gives "2.25". Used where a value was set by the user, for example the voltages of a profile.
 * @param  milli  Value in thousandths of the unit.
 * @return Text without the unit.
 */
function formatShort(milli) {
  return String(Number((milli / 1000).toFixed(2)));
}

/**
 * @brief  Name of a port as shown everywhere on the pages: PD-Port1, USBA-Port1.
 * @param  kind    'pd' or 'usba'.
 * @param  number  Port number, starting at 1.
 * @return Text.
 */
function portLabel(kind, number) {
  return (kind == 'pd' ? 'PD-Port' : 'USBA-Port') + number;
}

/**
 * @brief  Name the user gave a port. A name that is empty or only repeats the port name (also in the form of an
 *         earlier firmware, "USB-C 1") is not a name of its own.
 * @param  kind    'pd' or 'usba'.
 * @param  number  Port number, starting at 1.
 * @return The name, or an empty text.
 */
function portName(kind, number) {
  const names = params[kind + '.name'];
  const name = names ? String(names[number - 1] || '').trim() : '';
  return name == portLabel(kind, number) || /^USB-[AC] [0-9]$/.test(name) ? '' : name;
}

/**
 * @brief  Format a power with one decimal place.
 * @param  milliwatt  Power in mW.
 * @return Text in watts with the unit.
 */
function formatWatt(milliwatt) {
  return (milliwatt / 1000).toFixed(1) + ' W';
}

/**
 * @brief  Format a time span as days, hours, minutes and seconds. The days are left out when they are 0.
 * @param  seconds  Time span in s.
 * @return Text, for example "1d 2h 3m 4s".
 */
function formatUptime(seconds) {
  const days = Math.floor(seconds / 86400);
  const hours = Math.floor(seconds % 86400 / 3600);
  const minutes = Math.floor(seconds % 3600 / 60);
  return (days ? days + 'd ' : '') + hours + 'h ' + minutes + 'm ' + (seconds % 60) + 's';
}

/**
 * @brief  Format a value that may be not available.
 * @param  value   Value from /api/params; null or undefined when it is not available.
 * @param  format  Function that converts an available value to text.
 * @return Text of the value, or "-" when it is not available.
 */
function formatOrDash(value, format) {
  return value === null || value === undefined ? '-' : format(value);
}

/**
 * @brief  Format a number as upper-case hexadecimal digits with leading zeros.
 * @param  value   Number, 0 or above.
 * @param  digits  Smallest number of digits.
 * @return Text without a prefix.
 */
function formatHex(value, digits) {
  return value.toString(16).toUpperCase().padStart(digits, '0');
}

/**
 * @brief  List the texts of the bits that are set in a value.
 * @param  value  Bit mask.
 * @param  texts  Texts of the bits; the index is the bit number.
 * @return Texts separated by commas, or "none" when no bit with a text is set.
 */
function bitNames(value, texts) {
  return texts.filter((text, bit) => value & (1 << bit)).join(', ') || 'none';
}

/**
 * @brief  Convert the value of a parameter to text, by the type and the unit in its description: yes or no for a
 *         boolean, volts, amperes and watts for mV, mA and mW, otherwise the value followed by its unit.
 * @param  name   Parameter name without a port number.
 * @param  index  Index of the element of a per-port parameter, starting at 0; ignored for a single value.
 * @param  bits   Texts of the bits when the value is a bit mask; may be omitted.
 * @return Text of the value, or NOT_AVAILABLE when the device reports it as null or does not know the parameter.
 */
function paramText(name, index, bits) {
  const item = metaByName[name];
  let value = params[name];
  if (Array.isArray(value)) {
    value = value[index];
  }
  if (!item || value === null || value === undefined) {
    return NOT_AVAILABLE;
  }
  if (bits) {
    return bitNames(value, bits);
  }
  if (item.type == TYPE_BOOL) {
    return value ? 'yes' : 'no';
  }
  if (item.unit == 'mV') {
    return formatVolt(value);
  }
  if (item.unit == 'mA') {
    return formatAmp(value);
  }
  if (item.unit == 'mW') {
    return formatWatt(value);
  }
  return value + (item.unit ? ' ' + item.unit : '');
}

/**
 * @brief  Build the HTML of a list of label and value rows. The value elements get the ids prefix0, prefix1 and so
 *         on, so that renderRows() can fill them.
 * @param  prefix  Start of the ids of the value elements.
 * @param  list    Array of rows: [label, parameter name, texts of the bits].
 * @return HTML text of the rows.
 */
function rowsHtml(prefix, list) {
  return list.map((entry, position) => '<div class="row"><span>' + entry[0] + '</span><span class="mono" id="' +
    prefix + position + '">-</span></div>').join('');
}

/**
 * @brief  Fill the value elements created with rowsHtml() with the present parameter values, see paramText().
 * @param  prefix  Start of the ids, as given to rowsHtml().
 * @param  list    The array of rows given to rowsHtml().
 * @param  index   Index of the port for per-port parameters, starting at 0.
 * @return None
 */
function renderRows(prefix, list, index) {
  list.forEach((entry, position) => {
    byId(prefix + position).textContent = paramText(entry[1], index, entry[2]);
  });
}

/**
 * @brief  Fill a table with one line per parameter and one column per port, see paramText().
 * @param  table  Table element; its content is replaced.
 * @param  list   Array of lines: [label, parameter name, texts of the bits].
 * @param  names  Port names; their number is the number of columns.
 * @return None
 */
function renderParamTable(table, list, names) {
  let html = '<tr><th></th>' + names.map(name => '<th>' + escapeHtml(name) + '</th>').join('') + '</tr>';
  for (const entry of list) {
    html += '<tr><td>' + entry[0] + '</td>' + names.map((name, index) => '<td class="mono">' +
      escapeHtml(paramText(entry[1], index, entry[2])) + '</td>').join('') + '</tr>';
  }
  table.innerHTML = html;
}

/**
 * @brief  Set the text and the colour of a status label.
 * @param  element  Label element.
 * @param  text     Text to show.
 * @param  style    Colour class: good, warn, bad, info, or empty for neutral.
 * @return None
 */
function setPill(element, text, style) {
  element.textContent = text;
  element.className = 'pill ' + (style || '');
}

/**
 * @brief  Set the colour of a status dot.
 * @param  element  Dot element.
 * @param  style    Colour class: good, warn, bad, or empty for neutral.
 * @return None
 */
function setDot(element, style) {
  element.className = 'dot ' + (style || '');
}

/**
 * @brief  Show the state of a switch and set the function that is called when the switch is clicked.
 * @param  element  Switch element.
 * @param  on       State to show.
 * @param  handler  Click handler; it replaces the handler set before.
 * @return None
 */
function setSwitch(element, on, handler) {
  element.classList.toggle('on', !!on);
  element.onclick = handler;
}

/**
 * @brief  Replace the content of an element by a row of status labels.
 * @param  element  Container element.
 * @param  list     Array with one [text, colour class] pair per label.
 * @return None
 */
function setTags(element, list) {
  element.innerHTML = '';
  for (const tag of list) {
    const label = document.createElement('span');
    label.className = 'pill ' + tag[1];
    label.textContent = tag[0];
    element.appendChild(label);
  }
}

/**
 * @brief  Build the HTML of one row of a configuration card: a label and a field that writes the parameter when it
 *         is changed. The field is a selection list when texts are given, otherwise a number field with the
 *         minimum and maximum of the parameter description. A number field with a scale shows the value divided
 *         by the scale, for example a parameter in mV as volts with scale 1000.
 * @param  label  Text in front of the field.
 * @param  name   Parameter name with the port number, for example usba.startup.1.
 * @param  texts  Texts of the selection list; the index is the value written. Omitted or null for a number field.
 * @param  scale  Divisor of a number field; may be omitted.
 * @return HTML text of the row.
 */
function configRowHtml(label, name, texts, scale) {
  let field;
  if (texts) {
    field = '<select data-n="' + name + '">' +
      texts.map((text, value) => '<option value="' + value + '">' + text + '</option>').join('') + '</select>';
  } else {
    const item = metaByName[name.replace(/[.][0-9]+$/, '')];
    const divisor = scale || 1;
    field = '<input type="number" data-n="' + name + '" min="' + item.min / divisor + '" max="' + item.max / divisor +
      '"' + (scale ? ' step="' + 10 / scale + '" data-scale="' + scale + '"' : '') + '>';
  }
  return '<div class="row"><span>' + label + '</span>' + field + '</div>';
}

/**
 * @brief  Change handler of an input field or a selection list with a data-n attribute. Writes the value to the
 *         parameter named there, multiplied by the data-scale attribute when the field has one, and reports a
 *         stored value. The mark set by onSettingInput() is removed after the reply, so that the field follows
 *         the device value again.
 * @param  event  Change event of the field.
 * @return Promise without a value.
 */
async function onSettingChange(event) {
  const input = event.currentTarget;
  const value = input.dataset.scale ? Math.round(input.value * input.dataset.scale) : input.value;
  const stored = await setParams({ [input.dataset.n]: value });
  if (stored) {
    showToast('Saved');
  }
  input.dataset.dirty = '';
}

/**
 * @brief  Input handler of an input field with a data-n attribute. Marks the field as edited, so that
 *         renderFields() does not overwrite the text while it is typed.
 * @param  event  Input event of the field.
 * @return None
 */
function onSettingInput(event) {
  event.currentTarget.dataset.dirty = '1';
}

/**
 * @brief  Click handler of a button with a data-act attribute. Writes 1 to the action parameter named there and
 *         reports the execution. A button with a data-confirm attribute asks for confirmation with that text
 *         first.
 * @param  event  Click event of the button.
 * @return Promise without a value.
 */
async function onActionClick(event) {
  const button = event.currentTarget;
  if (button.dataset.confirm && !confirm(button.dataset.confirm)) {
    return;
  }
  if (await setParams({ [button.dataset.act]: 1 })) {
    showToast('Done');
  }
}

/**
 * @brief  Send the password of the login form. After a successful login the form is hidden and emptied and the
 *         data is refreshed; otherwise the form shows the reason given by the device or the lost connection.
 * @param  None
 * @return Promise without a value.
 */
async function login() {
  const request = post('/api/login', { password: byId('lPw').value });
  try {
    const reply = await request;
    if (reply.ok) {
      byId('login').classList.remove('show');
      byId('lPw').value = '';
      byId('lMsg').textContent = '';
      refresh();
    } else {
      byId('lMsg').textContent = reply.error;
    }
  } catch (error) {
    byId('lMsg').textContent = 'No connection to the device';
  }
}

/**
 * @brief  Key handler of the password field of the login form. The Enter key sends the password.
 * @param  event  Key event of the field.
 * @return None
 */
function onLoginKey(event) {
  if (event.key == 'Enter') {
    login();
  }
}

/**
 * @brief  End the session on the device and refresh the data; without a session the refresh shows the login form.
 *         A failed request is not reported.
 * @param  None
 * @return Promise without a value.
 */
async function logout() {
  try {
    await post('/api/logout', {});
    await refresh();
  } catch (error) {
    /* Not reported: the status marker shows a lost connection. */
  }
}

/**
 * @brief  Switch off all USB-C PD and USB-A outputs with one request, after a confirmation. Does nothing before
 *         the number of ports has been read.
 * @param  None
 * @return Promise without a value.
 */
async function allOutputsOff() {
  if (params['pd.count'] === undefined || !confirm('Switch off all PD and USB-A outputs?')) {
    return;
  }
  const fields = {};
  for (let number = 1; number <= params['pd.count']; number++) {
    fields['pd.enable.' + number] = 0;
  }
  for (let number = 1; number <= params['usba.count']; number++) {
    fields['usba.enable.' + number] = 0;
  }
  if (await setParams(fields)) {
    showToast('All outputs are off');
  }
}

/**
 * @brief  Format a value for a large display. Values are shown as magnitudes, so a current never has a sign.
 * @param  value    Value from the device in thousandths of the unit shown; null or undefined when not available.
 * @param  decimals  Number of decimal places.
 * @return Text of the value, or "--" when it is not available.
 */
function formatNumber(value, decimals) {
  return value === null || value === undefined ? '--' : (Math.abs(value) / 1000).toFixed(decimals);
}

/**
 * @brief  Build the HTML of a card.
 * @param  title  Title of the card.
 * @param  body   HTML text of the content.
 * @return HTML text of the card.
 */
function cardHtml(title, body) {
  return '<div class="card"><div class="label">' + title + '</div>' + body + '</div>';
}

/**
 * @brief  Build the HTML of a group heading inside a card.
 * @param  text  Heading.
 * @return HTML text.
 */
function groupHtml(text) {
  return '<div class="group">' + text + '</div>';
}

/**
 * @brief  Build the HTML of a row with a label and a switch that writes a boolean parameter.
 * @param  label  Text in front of the switch.
 * @param  name   Parameter name.
 * @return HTML text of the row.
 */
function switchRowHtml(label, name) {
  return '<div class="row"><span>' + label + '</span><div class="sw" data-b="' + name + '"></div></div>';
}

/**
 * @brief  Build the HTML of a row with a label and a text field that writes a parameter when it is changed.
 * @param  label  Text in front of the field.
 * @param  name   Parameter name.
 * @param  size   Largest number of characters.
 * @return HTML text of the row.
 */
function textRowHtml(label, name, size) {
  return '<div class="row"><span>' + label + '</span><input type="text" data-n="' + name + '" maxlength="' + size +
    '"></div>';
}

/**
 * @brief  Connect the handlers of the fields, switches and action buttons inside an element: fields with a data-n
 *         attribute write their parameter when they are changed, buttons with a data-act attribute trigger their
 *         action parameter. Switches with a data-b attribute are connected by renderFields().
 * @param  root  Element that holds the fields.
 * @return None
 */
function bindFields(root) {
  for (const field of root.querySelectorAll('[data-n]')) {
    field.onchange = onSettingChange;
    field.oninput = onSettingInput;
  }
  for (const button of root.querySelectorAll('[data-act]')) {
    button.onclick = onActionClick;
  }
}

/**
 * @brief  Show the present values in the fields with a data-n attribute and the switches with a data-b attribute
 *         inside an element. A field that has the focus or has been edited keeps its content.
 * @param  root  Element that holds the fields.
 * @return None
 */
function renderFields(root) {
  for (const input of root.querySelectorAll('[data-n]')) {
    if (document.activeElement !== input && !input.dataset.dirty) {
      const value = paramValue(input.dataset.n);
      input.value = input.dataset.scale && value !== '' ? value / input.dataset.scale : value;
    }
  }
  for (const element of root.querySelectorAll('[data-b]')) {
    const name = element.dataset.b;
    const on = paramValue(name);
    setSwitch(element, on, () => toggleParam(name, on));
  }
}

/**
 * @brief  Read the descriptions of the parameters in the given lists that have not been read yet.
 * @param  lists  Parameter lists as in /api/params?p=, one text per group.
 * @return Promise without a value.
 */
async function loadMeta(lists) {
  const missing = lists.filter(list => !metaLoaded[list]);
  if (missing.length) {
    const items = await api('/api/meta?p=' + missing.join(';'));
    items.forEach(item => { metaByName[item.name] = item; });
    missing.forEach(list => { metaLoaded[list] = true; });
  }
}

/**
 * @brief  Show the state of the connection in the header.
 * @param  text   Text of the marker.
 * @param  style  Colour class, see setPill().
 * @return None
 */
function setConnection(text, style) {
  setPill(byId('pConn'), text, style);
}

/**
 * @brief  Show the header and the side menu: label of the unit, number and names of active faults, the markers of
 *         settings that are not stored and of a pending restart, the log-out button while the password protection
 *         is on, the supply input and the network.
 * @param  None
 * @return None
 */
function renderShell() {
  const faults = HEALTH.filter((text, bit) => params['sys.health'] & (1 << bit));
  const health = byId('pHealth');
  byId('sLabel').textContent = params['sys.label'] || '';
  health.hidden = false;
  health.title = faults.join(', ');
  setPill(health, faults.length ? faults.length + (faults.length > 1 ? ' faults' : ' fault') : 'no faults',
    faults.length ? 'bad' : 'good');
  byId('sHealthH').hidden = !faults.length;
  byId('sHealthH').textContent = faults.length ? faults.join(', ') + '. Details: Diagnostics, Fault history.' : '';
  byId('rSave').hidden = !params['sys.unsaved'];
  byId('rRst').hidden = !params['sys.restart_required'];
  byId('logout').hidden = !params['auth.enabled'];
  renderSupply();
}

/**
 * @brief  Show the supply input and the network in the side menu.
 * @param  None
 * @return None
 */
function renderSupply() {
  const measured = !(params['sys.health'] & HEALTH_ADC);
  let state = ['normal', 'good'];
  if (!measured) {
    state = ['measurement failed', 'bad'];
  } else if (!params['in.pgood']) {
    state = ['internal rail low', 'bad'];
  }
  setDot(byId('sInD'), state[1]);
  byId('sInV').textContent = formatOrDash(params['in.voltage'], formatVolt);
  byId('sInA').textContent = formatOrDash(params['in.current'], formatAmp);
  byId('sInW').textContent = formatOrDash(params['in.power'], formatWatt);
  setPill(byId('sInS'), state[0], state[1]);
  byId('sNetA').textContent = params['net.active_ip'] || '-';
  setPill(byId('sNetL'), params['net.link'] ? params['net.speed'] + ' Mbit/s' : 'no link',
    params['net.link'] ? 'good' : 'warn');
  const clearing = Boolean(params['sys.meas_clearing']);
  byId('sClear').disabled = clearing;
  byId('sClear').textContent = clearing ? 'Clearing...' : 'Clear';
  if (!historyDownloading) {
    byId('sidebar').querySelector('[data-history]').disabled = clearing;
  }
}

/**
 * @brief  Click handler of the Clear button in the side menu: after a confirmation, erase the measurement history of
 *         all ports and the supply input in the device (sys.clear_meas_history) and empty the graphs.
 * @param  None
 * @return Promise without a value.
 */
async function clearHistory() {
  if (!confirm('Erase the measurement history of all ports and the supply input in the device? Downloads of it ' +
    'are no longer possible afterwards.')) {
    return;
  }
  if (await setParams({ 'sys.clear_meas_history': 1 })) {
    if (typeof historyReset === 'function') {
      historyReset();
    }
    showToast('Clearing the measurement history');
  }
}

/**
 * @brief  Read the parameters of the page that is shown and show them. The page is built with the first values.
 *         Values that arrive after the page or its parameter list has changed are not shown; the refresh is
 *         repeated instead. The connection is shown as offline after OFFLINE_AFTER failed refreshes in a row;
 *         a single failure keeps the values shown.
 * @param  None
 * @return Promise without a value.
 */
async function update() {
  const page = current;
  if (!page) {
    return;
  }
  const lists = COMMON.concat(page.needs());
  try {
    await loadMeta(lists);
    Object.assign(params, await api('/api/params?p=' + lists.join(';')));
  } catch (error) {
    if (error.message == 'login') {
      setConnection('login required', 'warn');
    } else if (++failures >= OFFLINE_AFTER) {
      setConnection('offline', 'bad');
    }
    return;
  }
  failures = 0;
  setConnection('online', 'good');
  renderShell();
  if (page !== current || COMMON.concat(page.needs()).join(';') != lists.join(';')) {
    again = true;
    return;
  }
  if (!page.built) {
    page.build(page.root);
    bindFields(page.root);
    page.built = true;
  }
  await page.render();
  renderFields(page.root);
}

/**
 * @brief  Refresh the data of the page that is shown and start the time to the next refresh. A call while a
 *         refresh runs makes that refresh run once more.
 * @param  None
 * @return Promise without a value.
 */
async function refresh() {
  if (busy) {
    again = true;
    return;
  }
  busy = true;
  clearTimeout(timer);
  do {
    again = false;
    try {
      await update();
    } catch (error) {
      console.error(error);
      showToast('The page could not be shown: ' + error.message, true);
    }
  } while (again);
  busy = false;
  timer = setTimeout(poll, current ? current.period : IDLE_MS);
}

/**
 * @brief  Periodic refresh. While the browser tab is hidden nothing is requested; the refresh continues when the
 *         tab is shown again, see onVisibilityChange().
 * @param  None
 * @return None
 */
function poll() {
  if (!document.hidden) {
    refresh();
  }
}

/**
 * @brief  Handler of a change of the visibility of the browser tab. Refreshes the data when the tab is shown.
 * @param  None
 * @return None
 */
function onVisibilityChange() {
  if (!document.hidden) {
    refresh();
  }
}

/**
 * @brief  Register a page. Called by the script file of the page.
 * @param  name  Page name, see PAGE_TITLES.
 * @param  page  Object of the page: needs() returns the parameter lists the page shows now, period is the
 *               refresh period in ms, build(root) creates the elements once, render() shows the values.
 * @return None
 */
function registerPage(name, page) {
  PAGES[name] = page;
}

/** True while a history CSV download runs; graph refreshes pause meanwhile. */
let historyDownloading = false;

/** Network failures in a row after which a history request is given up. The device serves one connection at a time,
 *  so a request can be refused or cut while it serves another one, for example the parameter refresh. */
const HISTORY_NETWORK_RETRIES = 6;

/**
 * @brief  Fetch a history page, retrying brief flash contention (503) and refused or cut connections, and honoring
 *         login. Every history request names its cursor and snapshot end, so repeating it is safe.
 * @param  url  JSON or CSV history URL.
 * @return Response after its complete body was read, with text in historyText.
 */
async function historyFetch(url) {
  let networkFailures = 0;
  for (let attempt = 0; attempt < 12; attempt++) {
    const controller = new AbortController();
    const timeout = setTimeout(() => controller.abort(), 8000);
    let response;
    try {
      response = await fetch(url, { cache: 'no-store', credentials: 'same-origin', signal: controller.signal });
      response.historyText = await response.text();
    } catch (error) {
      if (++networkFailures >= HISTORY_NETWORK_RETRIES) {
        throw new Error('the device did not answer');
      }
      await new Promise(resolve => setTimeout(resolve, 200 * networkFailures));
      continue;
    } finally {
      clearTimeout(timeout);
    }
    if (response.status == 401) {
      byId('login').classList.add('show');
      throw new Error('Login required');
    }
    if (response.status != 503) {
      if (!response.ok) {
        throw new Error('History request failed (' + response.status + ')');
      }
      return response;
    }
    await new Promise(resolve => setTimeout(resolve, 150 + attempt * 50));
  }
  throw new Error('History busy or unavailable');
}

/**
 * @brief  Download a fixed chronological snapshot in short firmware-converted CSV chunks.
 * @param  channel  Channel to export.
 * @param  button   Button showing progress and cancellation.
 * @return Promise without a value.
 */
async function historyDownload(channel, button) {
  if (historyDownloading) {
    return;
  }
  historyDownloading = true;
  const buttons = document.querySelectorAll('[data-history]');
  buttons.forEach(item => { item.disabled = true; });
  let cancelled = false;
  button.disabled = false;
  button.onclick = () => { cancelled = true; };
  const chunks = [];
  let cursor = 0, end = 0, start = 0, gaps = 0;
  try {
    do {
      button.textContent = 'Cancel download' + (end > start ? ' (' + Math.round((cursor - start) / (end - start) * 100) + '%)' : '');
      const response = await historyFetch('/api/history.csv?channel=' + channel + '&cursor=' + cursor + '&end=' + end);
      const next = Number(response.headers.get('X-History-Next'));
      const snapshotEnd = Number(response.headers.get('X-History-End'));
      if (!Number.isSafeInteger(next) || !Number.isSafeInteger(snapshotEnd) || next < cursor || (end && snapshotEnd != end)) {
        throw new Error('Invalid history response');
      }
      if (!cursor) {
        start = next - 64;
      }
      chunks.push(response.historyText);
      gaps += Number(response.headers.get('X-History-Gaps'));
      if (next == cursor && next < snapshotEnd) {
        throw new Error('History download made no progress');
      }
      cursor = next;
      end = snapshotEnd;
      /* Yield between connections so normal control/status requests can run. */
      await new Promise(resolve => setTimeout(resolve, 30));
    } while (cursor < end && !cancelled);
    if (!cancelled) {
      const name = channel < 4 ? 'usb-c-' + (channel + 1) : channel < 6 ? 'usb-a-' + (channel - 3) : 'supply';
      const url = URL.createObjectURL(new Blob(chunks, { type: 'text/csv;charset=utf-8' }));
      const link = document.createElement('a');
      link.href = url; link.download = 'pdnode-' + name + '-history.csv';
      document.body.appendChild(link); link.click(); link.remove();
      setTimeout(() => URL.revokeObjectURL(url), 30000);
      showToast(gaps ? 'Downloaded; empty, incomplete or expired history slots were skipped.' : 'History downloaded');
    }
  } catch (error) {
    showToast('Download failed: ' + error.message, true);
  } finally {
    historyDownloading = false;
    buttons.forEach(item => { item.disabled = false; });
    button.textContent = button.dataset.label || 'Download history CSV';
    button.onclick = () => historyDownload(channel, button);
  }
}

/**
 * @brief  Load the script file of a page. The device serves one connection at a time, so a request can be refused
 *         while it is busy; a failed load is repeated up to two times after a short pause.
 * @param  name  Page name.
 * @return Promise that is fulfilled when the script has run.
 */
async function loadScript(name) {
  for (let attempt = 1; ; attempt++) {
    try {
      await new Promise((resolve, reject) => {
        const script = document.createElement('script');
        script.src = '/' + name + '.js?v=' + ASSET_TAG;
        script.onload = resolve;
        script.onerror = () => {
          script.remove();
          reject(new Error('the file ' + name + '.js could not be read from the device'));
        };
        document.head.appendChild(script);
      });
      return;
    } catch (error) {
      if (attempt >= 3) {
        throw error;
      }
      await new Promise(resolve => setTimeout(resolve, 700 * attempt));
    }
  }
}

/**
 * @brief  Show a page: mark its button in the navigation, load its script when it is opened for the first time,
 *         hide the page shown before and refresh the data. The page name is kept in the address, so that the
 *         same page is shown after a reload.
 * @param  name  Page name, see PAGE_TITLES; an unknown name shows the dashboard.
 * @return Promise without a value.
 */
async function showPage(name) {
  const ticket = ++navTicket;
  if (!PAGE_TITLES[name]) {
    name = 'dashboard';
  }
  document.querySelectorAll('#nav button')
    .forEach(button => button.classList.toggle('active', button.dataset.p == name));
  document.title = 'PDNode-Mini - ' + PAGE_TITLES[name];
  byId('pageTitle').textContent = PAGE_TITLES[name];
  byId('pageCrumb').textContent = 'PDNode-Mini / ' + PAGE_TITLES[name];
  byId('sidebar').classList.remove('open');
  history.replaceState(null, '', '#' + name);
  if (current) {
    current.root.hidden = true;
    current = null;
  }
  if (!PAGES[name]) {
    try {
      await loadScript(name);
    } catch (error) {
      showToast('The page could not be loaded: ' + error.message, true);
      return;
    }
    if (!PAGES[name]) {
      showToast('The page could not be loaded: a script error, see the browser console', true);
      return;
    }
  }
  if (ticket != navTicket) {
    return;
  }
  const page = PAGES[name];
  if (!page.root) {
    page.root = document.createElement('section');
    byId('main').appendChild(page.root);
  }
  page.root.hidden = false;
  current = page;
  refresh();
}

/**
 * @brief  Open a page and hand it arguments, for example the port to show.
 * @param  name  Page name, see PAGE_TITLES.
 * @param  args  Object the page reads from pageArgs[name].
 * @return Promise of showPage().
 */
function openPage(name, args) {
  pageArgs[name] = args;
  return showPage(name);
}

/**
 * @brief  Click handler of the menu button of narrow screens. Shows or hides the side menu.
 * @param  None
 * @return None
 */
function toggleMenu() {
  byId('sidebar').classList.toggle('open');
}

/**
 * @brief  Click handler of a navigation button. Shows the page named in the data-p attribute.
 * @param  event  Click event of the button.
 * @return None
 */
function onNavClick(event) {
  showPage(event.currentTarget.dataset.p);
}

for (const name of Object.keys(PAGE_TITLES)) {
  const button = document.createElement('button');
  button.dataset.p = name;
  button.innerHTML = '<b>' + PAGE_TITLES[name] + '</b><span class="meta">' + PAGE_HINTS[name] + '</span>';
  button.onclick = onNavClick;
  byId('nav').appendChild(button);
}
byId('lGo').onclick = login;
byId('lPw').onkeydown = onLoginKey;
byId('logout').onclick = logout;
byId('allOff').onclick = allOutputsOff;
byId('hamb').onclick = toggleMenu;
byId('sClear').onclick = clearHistory;
document.querySelectorAll('#sidebar [data-history]')
  .forEach(button => { button.onclick = () => historyDownload(Number(button.dataset.history), button); });
document.addEventListener('visibilitychange', onVisibilityChange);
showPage(location.hash.slice(1));
