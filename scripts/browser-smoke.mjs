import { spawn } from 'node:child_process';
import { readFile, mkdtemp } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { chromium } from 'playwright';

const server = spawn(process.execPath, ['node_modules/vite/bin/vite.js', '--host', '127.0.0.1', '--port', '5187', '--strictPort'], { stdio: 'ignore' });
let browser;
try {
  let ready = false;
  for (let i = 0; i < 50; i++) {
    try { const response = await fetch('http://127.0.0.1:5187'); if (response.ok) { ready = true; break; } } catch {}
    await new Promise(resolve => setTimeout(resolve, 100));
  }
  if (!ready) throw new Error('Vite did not start');
  browser = await chromium.launch({ channel: 'msedge', headless: true });
  const page = await browser.newPage({ acceptDownloads: true });
  await page.goto('http://127.0.0.1:5187');
  await page.getByRole('button', { name: /PID$/ }).click();
  await page.getByLabel('Proportional Kp').fill('0.27');
  await page.getByRole('button', { name: /Profiles$/ }).click();
  const downloadPromise = page.waitForEvent('download');
  await page.getByRole('button', { name: 'Export JSON' }).click();
  const download = await downloadPromise;
  const folder = await mkdtemp(join(tmpdir(), 'mazelab-smoke-'));
  const profile = join(folder, 'profile.json');
  await download.saveAs(profile);
  const exported = JSON.parse(await readFile(profile, 'utf8'));
  if (exported.kp !== 0.27) throw new Error('Exported Kp mismatch');
  await page.getByRole('button', { name: 'Reset local' }).click();
  await page.locator('input[type=file]').setInputFiles(profile);
  await page.getByRole('button', { name: /PID$/ }).click();
  if (await page.getByLabel('Proportional Kp').inputValue() !== '0.27') throw new Error('Import did not restore Kp');
  await page.reload();
  await page.getByRole('button', { name: /PID$/ }).click();
  if (await page.getByLabel('Proportional Kp').inputValue() !== '0.27') throw new Error('localStorage did not persist Kp');
  await page.getByRole('button', { name: /Telemetry$/ }).click();
  await page.getByLabel('Track event').selectOption('curve');
  await page.waitForTimeout(250);
  if (!await page.getByText('Position', { exact: true }).count()) throw new Error('Simulation telemetry missing');
  console.log('PASS browser smoke: profile export, reset, import, persistence, simulation');
} finally {
  if (browser) await browser.close();
  server.kill();
}
