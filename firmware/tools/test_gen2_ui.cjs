/* Isolated settings-page regression test. Requires Playwright and a Chromium browser. */
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {chromium} = require('playwright');

async function main() {
  const executablePath = [chromium.executablePath(), 'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe',
    'C:/Program Files/Google/Chrome/Application/chrome.exe'].find(fs.existsSync);
  const browser = await chromium.launch({executablePath});
  try {
    const page = await browser.newPage({viewport: {width: 390, height: 844}});
    const errors = [];
    page.on('pageerror', error => errors.push(error.message));
    const source = fs.readFileSync(path.join(__dirname, '../src/device_page.h'), 'utf8');
    const html = source.split('R"HTML(')[1].split(')HTML"')[0];
    await page.setContent(html.replace(/<script\b[^>]*>[\s\S]*?<\/script>/g, ''));
    await page.evaluate(() => {
      window.$ = id => document.getElementById(id);
      window.hardware = {imu: {valid: true, accel_g: [0, 0, 1], gyro_deg_s: [0, 0, 0], inclination_deg: 0},
        external_i2c_ready: true, external_i2c_errors: 0, hub_resets: 0,
        pressure_banks: [{address: 72}, {address: 73}]};
      window.tool = async (name, input) => {
        if (name !== 'set_gen2_pressure_banks') throw Error('Unexpected settings call');
        window.savedBanks = input.banks;
        hardware.pressure_banks = input.banks;
        return hardware;
      };
      window.actions = [];
      window.capacity = 0x640000;
      window.api = async (url, request) => {
        if (url === '/api/status') return {boot_id: actions.includes('finish') ? 'after' : 'before',
          firmware: 'doll-lab-0.1.4', ota: {supported: true, capacity_bytes: capacity, pending_verification: false}};
        actions.push(request.action);
        if (request.action === 'start') return {ticket: 'fixture'};
        if (request.action === 'chunk') return {received_bytes: request.offset + atob(request.data).length};
        if (request.action !== 'finish') throw Error('Unexpected OTA call');
      };
    });
    for (const name of ['channel_editor.js', 'ota_manager.js']) {
      await page.addScriptTag({path: path.join(__dirname, name)});
    }
    await page.evaluate(() => { installGen2Hardware(); renderGen2Hardware(hardware); });
    assert.match(await page.textContent('#accelValue'), /0\.00 \/ 0\.00 \/ 1\.00/);
    assert.equal(await page.textContent('#tiltValue'), '0.0');
    await page.evaluate(() => renderGen2Hardware({...hardware, imu: {valid: false}}));
    assert.match(await page.textContent('#gen2Imu'), /暂无有效姿态读数/);
    await page.evaluate(() => renderDiagnostics({values: [{
      channel: 0, name: '左手', type: 'pressure', quality: 'not_sampled', source: '', value: null
    }]}));
    assert.equal(await page.textContent('#diagnosticSummary'), '等待读数');
    await page.evaluate(() => { $('inputsPanel').hidden=false; });
    await page.getByText('两块体感板的接线配置', {exact: true}).click();
    assert.equal(await page.locator('#gen2HubPort0').isDisabled(), true);
    await page.selectOption('#gen2Hub0', '112');
    await page.selectOption('#gen2Hub1', '112');
    await page.selectOption('#gen2Address1', '72');
    await page.selectOption('#gen2HubPort1', '1');
    await page.evaluate(() => renderGen2Hardware(hardware));
    await page.getByRole('button', {name: '保存体感板接线'}).click();
    assert.deepEqual(await page.evaluate(() => savedBanks), [
      {address: 72, mux_address: 112, channel: 0}, {address: 72, mux_address: 112, channel: 1},
    ]);
    assert.match(await page.textContent('#gen2BankResult'), /已保存/);

    await page.evaluate(() => { $('systemPanel').hidden=false; });
    const image = Buffer.alloc(1400000);
    image[0] = 0xe9;
    Buffer.from('3254cdab', 'hex').copy(image, 32);
    const manifest = {target: 'ai-doll-gen2-reva', chip: 'esp32s3', firmware: 'doll-lab-0.1.4',
      images: [{file: 'firmware.bin', bytes: image.length, sha256: 'a'.repeat(64)}]};
    await page.setInputFiles('#otaManifest', {name: 'FLASH_MANIFEST.json', mimeType: 'application/json',
      buffer: Buffer.from(JSON.stringify(manifest))});
    const selectImage = async chip => {
      image[12] = chip;
      await page.setInputFiles('#otaFile', {name: 'firmware.bin', mimeType: 'application/octet-stream', buffer: image});
    };
    const attempt = async expected => {
      await page.click('#upgradeFirmware');
      await page.waitForFunction(text => document.getElementById('otaResult').textContent.includes(text), expected);
    };
    await selectImage(5);
    await attempt('请选择交付包中的 ESP32-S3');
    await selectImage(9);
    await page.evaluate(() => { capacity = 1399999; });
    await attempt('超过设备升级分区容量');
    await page.evaluate(() => { capacity = 0x640000; });
    page.once('dialog', dialog => dialog.dismiss());
    await attempt('已取消');
    assert.deepEqual(await page.evaluate(() => actions), []);
    page.once('dialog', dialog => dialog.accept());
    await attempt('升级完成');
    const actions = await page.evaluate(() => window.actions);
    assert.equal(actions[0], 'start');
    assert.equal(actions.filter(action => action === 'chunk').length, Math.ceil(image.length / 3072));
    assert.equal(actions.at(-1), 'finish');
    assert.deepEqual(errors, []);
    console.log('PASS: Gen2 hardware panel, same-address bank binding, S3 OTA, wrong chip, capacity and cancellation');
  } finally {
    await browser.close();
  }
}

main().catch(error => { console.error(error); process.exitCode = 1; });
