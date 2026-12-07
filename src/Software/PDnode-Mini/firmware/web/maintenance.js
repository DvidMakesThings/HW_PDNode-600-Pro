/**
 * @file   maintenance.js
 * @brief  Maintenance page of the PDNode-Mini web interface: firmware update (state, upload of an image, the
 *         stored images and their installation) and the calibration of the measurements.
 */
'use strict';

/** Parameters the page shows. */
const MAINT_LISTS = ['fw.*', 'cal.*', 'sys.fw_version'];
/** Purpose of the image slots; the index is the slot number minus 1. */
const SLOTS = ['Download', 'Rollback', 'Factory', 'Spare'];
/** Texts of the update states in fw.state. */
const FW_STATES = ['Idle', 'Receiving', 'Verifying', 'Copying', 'Installing'];
/** Page object; its refresh period is shortened while an update runs. */
const maintPage = { period: 2000, needs: () => MAINT_LISTS, build: maintBuild, render: maintRender };

/**
 * @brief  Add the row of one channel to the calibration table: name, raw value, calibrated value and the input
 *         fields of gain and offset.
 * @param  channel  Channel name.
 * @param  index    Channel index, starting at 0.
 * @return None
 */
function addCalibrationRow(channel, index) {
  const row = document.createElement('tr');
  row.innerHTML = '<td>' + escapeHtml(channel) + '</td><td class="mono" id="cr' + index +
    '">-</td><td class="mono" id="cv' + index + '">-</td>' +
    '<td><input type="number" data-n="cal.gain.' + (index + 1) +
    '"></td><td><input type="number" data-n="cal.offset.' + (index + 1) + '"></td>';
  byId('gCal').appendChild(row);
}

/**
 * @brief  Add the row of one image slot to the slot table: number, purpose, version and the Install button. The
 *         Factory slot also gets the button that stores the running firmware in it.
 * @param  purpose  Purpose of the slot.
 * @param  index    Slot index, starting at 0.
 * @return None
 */
function addSlotRow(purpose, index) {
  const row = document.createElement('tr');
  row.innerHTML = '<td class="mono">' + (index + 1) + '</td><td>' + purpose + '</td><td class="mono" id="fs' + index +
    '">-</td><td style="text-align:right">' +
    (index == 2 ? '<button class="btn" data-cap="3">Store running firmware</button> ' : '') +
    '<button class="btn pri" data-inst="' + (index + 1) + '">Install</button></td>';
  byId('fSlots').appendChild(row);
}

/**
 * @brief  Click handler of an Install button. Asks for confirmation and starts the installation of the image in
 *         the slot named in the data-inst attribute.
 * @param  event  Click event of the button.
 * @return Promise without a value.
 */
async function onInstallClick(event) {
  const slot = event.currentTarget.dataset.inst;
  if (confirm('Install the image from slot ' + slot + ' and restart the device?')) {
    if (await setParams({ 'fw.install': slot })) {
      showToast('Installation started');
    }
  }
}

/**
 * @brief  Click handler of the Store running firmware button. Starts the copy of the running firmware into the
 *         slot named in the data-cap attribute.
 * @param  event  Click event of the button.
 * @return Promise without a value.
 */
async function onCaptureClick(event) {
  if (await setParams({ 'fw.capture': event.currentTarget.dataset.cap })) {
    showToast('Copy started');
  }
}

/**
 * @brief  Progress handler of the image upload. Sets the upload bar to the part of the file that has been sent.
 * @param  event  Progress event of the upload.
 * @return None
 */
function onUploadProgress(event) {
  byId('fUpBar').style.width = (event.loaded * 100 / event.total) + '%';
}

/**
 * @brief  Handler of the reply to the image upload. Reports the stored image or the reason of the rejection (the
 *         HTTP status when the reply holds no reason), resets the upload bar and refreshes the data.
 * @param  event  Load event of the request.
 * @return None
 */
function onUploadDone(event) {
  const request = event.target;
  let reply = {};
  try {
    reply = JSON.parse(request.responseText);
  } catch (error) {
    /* The reply is not JSON: the HTTP status is reported below. */
  }
  showToast(reply.ok ? 'Image stored and verified' : 'Upload rejected: ' + (reply.error || request.status), !reply.ok);
  byId('fUpBar').style.width = '0';
  refresh();
}

/**
 * @brief  Error handler of the image upload. Reports the failed transfer and resets the upload bar.
 * @param  None
 * @return None
 */
function onUploadError() {
  showToast('Upload failed', true);
  byId('fUpBar').style.width = '0';
}

/**
 * @brief  Send the selected image file to the download slot of the device. The file is the body of the request.
 *         Reports a missing selection.
 * @param  None
 * @return None
 */
function uploadFirmware() {
  const file = byId('fFile').files[0];
  if (!file) {
    showToast('Select a file first', true);
    return;
  }
  const request = new XMLHttpRequest();
  request.open('POST', '/api/fw/upload');
  request.upload.onprogress = onUploadProgress;
  request.onload = onUploadDone;
  request.onerror = onUploadError;
  request.send(file);
}

/**
 * @brief  Create the elements of the page and connect their handlers.
 * @param  root  Element of the page.
 * @return None
 */
function maintBuild(root) {
  root.innerHTML = '<div class="sec"><h2>Firmware</h2></div><div class="grid two">' +
    cardHtml('Update status', '<div class="value" id="fState">-</div><div class="bar"><i id="fBar"></i></div>' +
      '<div class="row"><span>Last result</span><span id="fRes">-</span></div>' +
      '<div class="row"><span>Running version</span><span class="mono" id="fVer">-</span></div>' +
      '<div class="row"><span>Bootloader version</span><span class="mono" id="fBoot">-</span></div>') +
    cardHtml('Upload image', '<div class="hint" style="margin-bottom:12px">Select the image file ' +
      '(PDNMINI_Firmware_vXYZ.bin). It is stored and checked; nothing is installed until you press Install. The ' +
      'same file on a USB stick in the front port is taken over automatically.</div>' +
      '<input type="file" id="fFile" accept=".bin,.BIN"> <button class="btn pri" id="fUp">Upload</button>' +
      '<div class="bar"><i id="fUpBar"></i></div>') + '</div>' +
    '<div class="card" style="margin-top:14px"><div class="label">Stored images</div><table><thead><tr><th>Slot</th>' +
    '<th>Purpose</th><th>Version</th><th></th></tr></thead><tbody id="fSlots"></tbody></table>' +
    '<div class="hint" style="margin-top:10px">Installing checks the image, keeps the running firmware in the ' +
    'rollback slot and restarts the device, which then replaces its firmware and verifies it. The connection is ' +
    'lost during that time; the result is shown here afterwards.</div></div>' +
    '<div class="sec"><h2>Calibration</h2></div><div class="card"><div class="hint" style="margin-bottom:8px">' +
    'calibrated = raw &times; gain / 1000000 + offset. The negotiated values of the USB-C ports are not ' +
    'calibrated.</div><div class="scroll"><table><thead><tr><th>Channel</th><th>Raw</th><th>Calibrated</th>' +
    '<th>Gain [ppm]</th><th>Offset</th></tr></thead><tbody id="gCal"></tbody></table></div><div class="btns">' +
    '<button class="btn" data-act="cal.restore_factory" data-confirm="Replace the calibration by the factory ' +
    'calibration?">Restore factory calibration</button><span class="pill" id="calF">-</span></div></div>';
  params['cal.channel'].forEach(addCalibrationRow);
  SLOTS.forEach(addSlotRow);
  for (const button of root.querySelectorAll('[data-inst]')) {
    button.onclick = onInstallClick;
  }
  for (const button of root.querySelectorAll('[data-cap]')) {
    button.onclick = onCaptureClick;
  }
  byId('fUp').onclick = uploadFirmware;
}

/**
 * @brief  Show the values of the page: update state and progress, last result, running and bootloader version,
 *         the version in every slot, and the raw and calibrated value of every calibration channel. An Install
 *         button is disabled while an update runs and while its slot is empty.
 * @param  None
 * @return None
 */
function maintRender() {
  const state = params['fw.state'];
  maintPage.period = state ? 1000 : 2000;
  byId('fState').textContent = FW_STATES[state] || state;
  byId('fBar').style.width = (state ? params['fw.progress'] : 0) + '%';
  byId('fRes').textContent = params['fw.result_text'];
  byId('fVer').textContent = params['sys.fw_version'];
  byId('fBoot').textContent = params['fw.boot_version'] == null ? NOT_AVAILABLE : params['fw.boot_version'];
  params['fw.slot_version'].forEach((version, index) => { byId('fs' + index).textContent = version || 'empty'; });
  for (const button of byId('fSlots').querySelectorAll('[data-inst]')) {
    button.disabled = !!state || !params['fw.slot_version'][button.dataset.inst - 1];
  }
  for (let index = 0; index < params['cal.raw'].length; index++) {
    byId('cr' + index).textContent = formatOrDash(params['cal.raw'][index], String);
    byId('cv' + index).textContent = formatOrDash(params['cal.value'][index], String);
  }
  setPill(byId('calF'), params['cal.factory_present'] ? 'factory calibration stored' : 'no factory calibration',
    params['cal.factory_present'] ? 'good' : '');
}

registerPage('maintenance', maintPage);
