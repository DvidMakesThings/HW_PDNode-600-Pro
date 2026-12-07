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
const PAGE_TITLES = { dashboard: 'Dashboard', ports: 'Port configuration', system: 'System settings',
  maintenance: 'Maintenance', diagnostics: 'Advanced diagnostics' };
/** Parameters requested with every refresh, for the header: lists of a group and its items. */
const COMMON = ['sys.label,health,unsaved,restart_required', 'fw.state', 'auth.enabled', 'pd.count', 'usba.count'];
/** Texts of the health flags in sys.health; the index is the bit number. */
const HEALTH = ['Internal supply rail low', 'Input voltage too low', 'Input voltage too high',
  'USB-C port not responding', 'USB-C port fault', 'USB-A port fault', 'Front USB port fault', 'Output control',
  'Settings storage', 'Firmware storage', 'Ethernet', 'CAN bus-off', 'USB interface', 'USB-A measurement',
  'Measurement', 'Internal task stalled', 'USB-C power profile not applied', 'Settings memory not responding',
  'Ethernet interface not responding', 'USB-A limit violated'];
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
 *         session cookie. On status 401 the login form is shown and the request fails with the error 'login';
 *         the login request itself is excluded from this, its reply is returned.
 * @param  url      Address of the request.
 * @param  options  Additional fetch() options (method, headers, body); may be omitted.
 * @return Promise of the decoded reply.
 */
async function api(url, options) {
  const response = await fetch(url, Object.assign({ cache: 'no-store', credentials: 'same-origin' }, options || {}));
  if (response.status == 401 && url != '/api/login') {
    byId('login').classList.add('show');
    throw new Error('login');
  }
  return response.json();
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
 * @brief  Format a current with two decimal places.
 * @param  milliamp  Current in mA.
 * @return Text in amperes with the unit.
 */
function formatAmp(milliamp) {
  return (milliamp / 1000).toFixed(2) + ' A';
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
 *         minimum and maximum of the parameter description.
 * @param  label  Text in front of the field.
 * @param  name   Parameter name with the port number, for example usba.startup.1.
 * @param  texts  Texts of the selection list; the index is the value written. Omitted for a number field.
 * @return HTML text of the row.
 */
function configRowHtml(label, name, texts) {
  let field;
  if (texts) {
    field = '<select data-n="' + name + '">' +
      texts.map((text, value) => '<option value="' + value + '">' + text + '</option>').join('') + '</select>';
  } else {
    const item = metaByName[name.replace(/[.][0-9]+$/, '')];
    field = '<input type="number" data-n="' + name + '" min="' + item.min + '" max="' + item.max + '">';
  }
  return '<div class="row"><span>' + label + '</span>' + field + '</div>';
}

/**
 * @brief  Change handler of an input field or a selection list with a data-n attribute. Writes the value to the
 *         parameter named there and reports a stored value. The mark set by onSettingInput() is removed after
 *         the reply, so that the field follows the device value again.
 * @param  event  Change event of the field.
 * @return Promise without a value.
 */
async function onSettingChange(event) {
  const input = event.currentTarget;
  const stored = await setParams({ [input.dataset.n]: input.value });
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
  if (params['pd.count'] === undefined || !confirm('Switch off all USB-C and USB-A outputs?')) {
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
 * @brief  Format a value for a large display.
 * @param  value    Value from the device in thousandths of the unit shown; null or undefined when not available.
 * @param  decimals  Number of decimal places.
 * @return Text of the value, or "--" when it is not available.
 */
function formatNumber(value, decimals) {
  return value === null || value === undefined ? '--' : (value / 1000).toFixed(decimals);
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
      input.value = paramValue(input.dataset.n);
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
 * @brief  Show the header: label of the unit, number of active faults, the markers of settings that are not stored
 *         and of a pending restart, and the log-out button while the password protection is on.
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
  byId('pSave').hidden = !params['sys.unsaved'];
  byId('pRst').hidden = !params['sys.restart_required'];
  byId('logout').hidden = !params['auth.enabled'];
}

/**
 * @brief  Read the parameters of the page that is shown and show them. The page is built with the first values.
 *         Values that arrive after the page or its parameter list has changed are not shown; the refresh is
 *         repeated instead.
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
    const needsLogin = error.message == 'login';
    setConnection(needsLogin ? 'login required' : 'offline', needsLogin ? 'warn' : 'bad');
    return;
  }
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
  page.render();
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
      showToast('The page could not be shown', true);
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

/**
 * @brief  Load the script file of a page.
 * @param  name  Page name.
 * @return Promise that is fulfilled when the script has run.
 */
function loadScript(name) {
  return new Promise((resolve, reject) => {
    const script = document.createElement('script');
    script.src = '/' + name + '.js?v=' + ASSET_TAG;
    script.onload = resolve;
    script.onerror = () => reject(new Error('load'));
    document.head.appendChild(script);
  });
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
  history.replaceState(null, '', '#' + name);
  if (current) {
    current.root.hidden = true;
    current = null;
  }
  if (!PAGES[name]) {
    try {
      await loadScript(name);
    } catch (error) {
      showToast('The page could not be loaded', true);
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
  button.textContent = PAGE_TITLES[name];
  button.onclick = onNavClick;
  byId('nav').appendChild(button);
}
byId('lGo').onclick = login;
byId('lPw').onkeydown = onLoginKey;
byId('logout').onclick = logout;
byId('allOff').onclick = allOutputsOff;
document.addEventListener('visibilitychange', onVisibilityChange);
showPage(location.hash.slice(1));
