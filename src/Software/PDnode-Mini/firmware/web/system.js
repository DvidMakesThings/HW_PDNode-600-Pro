/**
 * @file   system.js
 * @brief  Settings page of the PDNode-Mini web interface in two columns: unit (label, identification, password
 *         protection) and SNMP with the Prometheus endpoint on the left, network and CAN on the right. A bar at the
 *         bottom of the window holds the device actions: save settings, restart, factory reset.
 */
'use strict';

/** Parameters the page shows. */
const SYS_LISTS = ['sys.label,fw_version,hw_version,serial,uptime',
  'net.dhcp,ip,mask,gateway,hostname,mdns,metrics,active_ip,mac',
  'can.node_id,tx_fd,tx_brs,status_period,nominal_bitrate,data_bitrate,active_*,bitrate_fallback',
  'snmp.enable,community_ro,community_rw', 'auth.enabled,password_set'];
/** Read-only rows of the page: [id of the value element, label]. */
const SYS_INFO = [['syFw', 'Firmware version'], ['syHw', 'Hardware revision'], ['sySer', 'Serial number'],
  ['syUp', 'Operating time since the start']];

/**
 * @brief  Switch the password protection of the web interface on or off, report the result and refresh the data.
 *         Nothing is reported when the request fails: api() shows the login form and the status marker shows a
 *         lost connection.
 * @param  enabled  Present state of the password protection; the opposite state is requested.
 * @return Promise without a value.
 */
async function toggleAuth(enabled) {
  try {
    const reply = await post('/api/auth/enable', { enable: enabled ? 0 : 1 });
    showToast(reply.ok ? 'Password protection ' + (enabled ? 'off' : 'on') : reply.error, !reply.ok);
    refresh();
  } catch (error) {
    /* Not reported, see the description of the function. */
  }
}

/**
 * @brief  Set or change the password with the fields of the Password protection card. The request is not sent
 *         when the two entries of the new password differ. The result is reported, the fields are emptied after
 *         a change and the data is refreshed. A failed request is not reported.
 * @param  None
 * @return Promise without a value.
 */
async function savePassword() {
  if (byId('aNew').value != byId('aRep').value) {
    showToast('The new passwords differ', true);
    return;
  }
  const request = post('/api/auth/password', { current: byId('aCur').value, 'new': byId('aNew').value });
  try {
    const reply = await request;
    showToast(reply.ok ? 'Password set' : reply.error, !reply.ok);
    if (reply.ok) {
      byId('aCur').value = '';
      byId('aNew').value = '';
      byId('aRep').value = '';
    }
    refresh();
  } catch (error) {
    /* Not reported: api() shows the login form, the status marker shows a lost connection. */
  }
}

/**
 * @brief  Build the HTML of the row of one setting: a switch for a boolean parameter, a number field with the
 *         minimum and maximum of the parameter, otherwise a text field.
 * @param  label  Text in front of the field.
 * @param  name   Parameter name.
 * @return HTML text of the row.
 */
function sysRowHtml(label, name) {
  const item = metaByName[name];
  if (item.type == TYPE_BOOL) {
    return switchRowHtml(label, name);
  }
  if (item.type == 1 || item.type == 2) {
    return configRowHtml(label, name);
  }
  return textRowHtml(label, name, item.type == 3 ? item.max : 15);
}

/**
 * @brief  Build the HTML of a read-only row.
 * @param  label  Text in front of the value.
 * @param  id     Id of the value element.
 * @return HTML text of the row.
 */
function sysInfoHtml(label, id) {
  return '<div class="row"><span>' + label + '</span><span class="mono" id="' + id + '">-</span></div>';
}

/**
 * @brief  Create the elements of the page.
 * @param  root  Element of the page.
 * @return None
 */
function sysBuild(root) {
  root.innerHTML = '<div class="cols"><div class="col">' +
    cardHtml('Unit', sysRowHtml('Label', 'sys.label') + SYS_INFO.map(row => sysInfoHtml(row[1], row[0])).join('') +
      groupHtml('Password protection') +
      '<div class="row"><span>Require a login for this web interface</span><div class="sw" id="aSw"></div></div>' +
      '<div class="row"><span>Password</span><span class="pill" id="aSet">-</span></div>' +
      '<div class="row"><span>Current password</span><input type="password" id="aCur" ' +
      'autocomplete="current-password"></div><div class="row"><span>New password (8 to 63 characters)</span>' +
      '<input type="password" id="aNew" autocomplete="new-password"></div><div class="row"><span>Repeat new ' +
      'password</span><input type="password" id="aRep" autocomplete="new-password"></div><div class="btns">' +
      '<button class="btn pri" id="aSave">Set password</button></div><div class="hint" style="margin-top:10px">' +
      'A forgotten password can be replaced on the USB command line. /metrics accepts the same password with ' +
      'HTTP Basic authentication.</div>') +
    cardHtml('SNMP and metrics', sysRowHtml('SNMP agent', 'snmp.enable') +
      sysRowHtml('Read community', 'snmp.community_ro') + sysRowHtml('Write community', 'snmp.community_rw') +
      sysRowHtml('Prometheus metrics (/metrics)', 'net.metrics')) + '</div><div class="col">' +
    cardHtml('Network', sysRowHtml('Get the address automatically (DHCP)', 'net.dhcp') +
      sysRowHtml('IP address', 'net.ip') + sysRowHtml('Subnet mask', 'net.mask') +
      sysRowHtml('Gateway', 'net.gateway') + sysRowHtml('Host name', 'net.hostname') +
      sysRowHtml('Reachable as &lt;host name&gt;.local', 'net.mdns') +
      sysInfoHtml('Address in use', 'syIp') + sysInfoHtml('MAC address', 'syMac') +
      '<div class="hint" style="margin-top:10px">Address settings, host name and mDNS are used after a restart.' +
      '</div>') +
    cardHtml('CAN', sysRowHtml('Node address', 'can.node_id') + sysRowHtml('Send CAN FD frames', 'can.tx_fd') +
      sysRowHtml('Bit-rate switching in CAN FD frames', 'can.tx_brs') +
      sysRowHtml('Nominal bit rate [bit/s]', 'can.nominal_bitrate') +
      sysRowHtml('Data bit rate [bit/s]', 'can.data_bitrate') +
      sysRowHtml('Period of the status message [ms] (0 = off)', 'can.status_period') +
      sysInfoHtml('Bit rates in use (nominal / data)', 'syCan') +
      '<div class="hint" style="margin-top:10px">Bit rate 0 selects the default (500 kbit/s, data 2 Mbit/s). ' +
      'A changed bit rate is used after a restart. Connector supply and termination are switched on the ' +
      'Outputs page.</div>') + '</div></div>' +
    '<div class="actionbar"><span class="hint">Changes are stored automatically after a short delay.</span>' +
    '<button class="btn ok" data-act="sys.save">Save settings</button>' +
    '<button class="btn" data-act="sys.reboot" data-confirm="Restart the device? The outputs keep the state ' +
    'configured for power-up.">Restart</button><button class="btn danger" data-act="sys.factory_reset" ' +
    'data-confirm="Restore the factory settings and restart? Serial number, factory calibration and the ' +
    'password are kept.">Factory reset</button></div>';
  byId('aSave').onclick = savePassword;
}

/**
 * @brief  Show the values of the page that are not input fields: identification, addresses in use, CAN bit rates
 *         in use and the state of the password protection.
 * @param  None
 * @return None
 */
function sysRender() {
  const authEnabled = params['auth.enabled'];
  const passwordSet = params['auth.password_set'];
  byId('syFw').textContent = params['sys.fw_version'];
  byId('syHw').textContent = params['sys.hw_version'];
  byId('sySer').textContent = params['sys.serial'];
  byId('syUp').textContent = formatUptime(params['sys.uptime']);
  byId('syIp').textContent = params['net.active_ip'];
  byId('syMac').textContent = params['net.mac'];
  byId('syCan').textContent = params['can.active_nominal_bitrate'] + ' / ' + params['can.active_data_bitrate'] +
    ' bit/s' + (params['can.bitrate_fallback'] ? ' (stored rate not possible, default used)' : '');
  setSwitch(byId('aSw'), authEnabled, () => toggleAuth(authEnabled));
  setPill(byId('aSet'), passwordSet ? 'set' : 'not set', passwordSet ? 'good' : 'warn');
  byId('aCur').parentElement.hidden = !passwordSet;
}

registerPage('system', { period: 5000, needs: () => SYS_LISTS, build: sysBuild, render: sysRender });
