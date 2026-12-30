/* Run with Node.js: node tools/tests/test_studio.cjs
 * Exercise the inline studio script without a browser or external dependencies.
 * DOM drawing and directory handles are mocked; this does not test browser
 * rendering or real File System Access API permission dialogs.
 */
'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const app = path.resolve(__dirname, '../..');
const html = fs.readFileSync(path.join(app, 'tools/led_matrix_preview.html'), 'utf8');
const script = html.match(/<script>([\s\S]*?)<\/script>/)[1];
const noop = () => {};
const ctx = new Proxy({}, {get: (_, k) => k === 'createRadialGradient' ? () => ({addColorStop: noop}) : noop});
class Element {
  constructor(value = '') {
    this.value = value;
    this.options = [];
    this.style = {};
    this.dataset = {};
    this.classList = {toggle: noop, remove: noop};
    this.width = 612;
    this.height = 612;
  }
  append(...items) {this.options.push(...items);}
  replaceChildren(...items) {this.options = items;}
  setAttribute() {}
  getContext() {return ctx;}
}
class Option {
  constructor(text, value) {this.text = text; this.value = String(value);}
}
const elements = new Map();
for (const match of html.matchAll(/<[^>]*\bid="([^"]+)"[^>]*>/g)) {
  const value = match[0].match(/\bvalue="([^"]*)"/)?.[1] ?? '';
  elements.set(match[1], new Element(value));
}
const el = id => elements.get(id);
for (const [id, value] of Object.entries({
  scrollText: 'Frohe Weihnachten!', textScale: 'bmfont', textImage: 'none',
  textLayer: 'front', textDir: 'left', textColor: '#ffd030', textBg: '#000000',
})) el(id).value = value;

function missing() {return Object.assign(new Error('Missing file'), {name: 'NotFoundError'});}
class Directory {
  constructor(name) {this.name = name; this.kind = 'directory'; this.children = new Map();}
  async getDirectoryHandle(name, {create = false} = {}) {
    if (!this.children.has(name) && create) this.children.set(name, new Directory(name));
    const child = this.children.get(name);
    if (!child || child.kind !== 'directory') throw missing();
    return child;
  }
  async getFileHandle(name, {create = false} = {}) {
    if (!this.children.has(name) && create) this.put(name, '');
    const child = this.children.get(name);
    if (!child || child.kind !== 'file') throw missing();
    return child;
  }
  put(name, data) {
    const file = {
      kind: 'file', data,
      async getFile() {return {name, text: async () => file.data};},
      async createWritable() {
        let pending;
        return {write: async value => {pending = value;}, close: async () => {file.data = pending;}, abort: async () => {}};
      }
    };
    this.children.set(name, file);
    return file;
  }
  async *entries() {yield* this.children.entries();}
}

async function test() {
  const project = new Directory('led_ws2812');
  project.put('CMakeLists.txt', 'project(led_ws2812)');
  const config = project.put('prj.conf', 'CONFIG_LED_DESIGN_CUSTOM=y\n');
  const src = await project.getDirectoryHandle('src', {create: true});
  const headers = await src.getDirectoryHandle('designs', {create: true});
  headers.put('custom.c', '/* player */');
  const header = headers.put('custom.h', 'original header');
  const library = await project.getDirectoryHandle('designs', {create: true});
  for (const name of fs.readdirSync(path.join(app, 'designs')).filter(n => n.endsWith('.json'))) {
    library.put(name, fs.readFileSync(path.join(app, 'designs', name), 'utf8'));
  }
  let approve = true;
  const sandbox = vm.createContext({
    document: {getElementById: el, createElement: () => new Element(), querySelectorAll: () => []},
    window: {showDirectoryPicker: async () => project},
    Option, performance: {now: () => 0}, requestAnimationFrame: noop, atob,
    confirm: () => approve, console
  });
  const run = code => vm.runInContext(code, sandbox);
  run(script);
  assert.equal(run('currentDesign().frames.length'), 40);
  const choosePreset = name => {
    const index = run(`DESIGNS.findIndex(d => d.name === ${JSON.stringify(name)})`);
    assert.ok(index >= 0, `Missing preset: ${name}`);
    el('designs').options[index].onclick();
  };
  choosePreset('Winter Breeze');
  const breeze = run('currentDesign()');
  assert.equal(breeze.name, 'Winter Breeze');
  assert.equal(breeze.frames.length, 96);
  assert.ok(breeze.frames.every(f => f.duration_ms === 80));
  assert.deepEqual(run('drawFrame(selected, 7.68)'), breeze.frames[0].pixels);
  // The star moves to the right in the first gust, while the trunk stays put.
  const starTip = frame => frame.pixels.slice(0, 17).findIndex(([r]) => r > 128);
  assert.equal(starTip(breeze.frames[0]), 8);
  assert.equal(starTip(breeze.frames[19]), 10);
  assert.deepEqual(breeze.frames[19].pixels.slice(15 * 17), breeze.frames[0].pixels.slice(15 * 17));
  assert.ok(el('textImage').options.some(option => option.text === 'Winter Breeze'));
  choosePreset('Fireworks 2027');
  const fireworks = run('currentDesign()');
  assert.equal(fireworks.frames.length, 500);
  assert.ok(fireworks.frames.every(f => f.duration_ms === 60));
  assert.deepEqual(run('drawFrame(selected, 30)'), fireworks.frames[0].pixels);
  const at = (seconds, x, y) => run(`drawFrame(selected, ${seconds})`)[17 * y + x].join(',');
  assert.equal(at(4.85, 8, 5), '255,250,255');
  assert.equal(at(5, 8, 5), '0,0,0');
  assert.notEqual(at(5, 10, 5), '0,0,0');
  assert.equal(at(5, 11, 5), '0,0,0');
  // The large burst holds its final positions while brightness falls.
  const sparks = seconds => run(`drawFrame(selected, ${seconds})`)
    .flatMap((rgb, i) => (i < 6 * 17 || i >= 11 * 17) && rgb.some(Boolean) ? [i] : []);
  assert.ok(sparks(5.8).length > 0);
  assert.deepEqual(sparks(5.8), sparks(6.7));
  assert.equal(sparks(7.05).length, 0);
  assert.equal(at(5, 1, 6), '255,229,61');
  assert.equal(at(6, 1, 6), '255,56,56');
  choosePreset('Adventskerzen');
  assert.equal(el('presetCount').value, '200');
  assert.equal(el('presetPeriod').value, '100');
  choosePreset('Weihnachtsbaum');
  assert.equal(el('presetCount').value, '40');
  const picker = sandbox.window.showDirectoryPicker;
  delete sandbox.window.showDirectoryPicker;
  run('syncLibraryUI()');
  assert.equal(el('connectProject').disabled, true);
  await el('connectProject').onclick();
  assert.match(el('connectionStatus').textContent, /nicht verfügbar/);
  sandbox.window.showDirectoryPicker = async () => {throw Object.assign(new Error('Picker cancelled'), {name:'AbortError'});};
  run('syncLibraryUI()');
  await el('connectProject').onclick();
  assert.match(el('connectionStatus').textContent, /AbortError/);
  assert.equal(el('activateDesign').disabled, true);
  sandbox.window.showDirectoryPicker = async () => {throw Object.assign(new Error('Blocked picker'), {name:'SecurityError'});};
  await el('connectProject').onclick();
  assert.match(el('connectionStatus').textContent, /SecurityError/);
  sandbox.window.showDirectoryPicker = async () => new Directory('wrong-folder');
  await el('connectProject').onclick();
  assert.match(el('connectionStatus').textContent, /led_ws2812/);
  assert.equal(el('activateDesign').disabled, true);
  sandbox.window.showDirectoryPicker = picker;
  await el('connectProject').onclick();
  assert.match(el('connectionStatus').textContent, /Verbunden/);
  assert.equal(el('librarySelect').options.length, 6);
  assert.equal(el('activateDesign').disabled, false);
  // All migrated designs validate and round-trip with the current format.
  for (const [name, file] of library.children) {
    const d = JSON.parse(file.data);
    sandbox.input = d;
    assert.equal(run('validateDesign(input).frames.length'), d.frames.length);
    assert.deepEqual(JSON.parse(run('serializeDesign(validateDesign(input))')), d);
  }
  el('librarySelect').value = 'manami.json';
  await el('openDesign').onclick();
  assert.equal(run('frames.length'), 344);
  assert.equal(el('designName').value, 'Manami');
  el('speed').value = '2';
  el('outputBrightness').value = '18';
  el('designName').value = 'Test Design';
  await el('saveDesign').onclick();
  const saved = JSON.parse(library.children.get('test_design.json').data);
  assert.equal(saved.brightness_percent, 18);
  assert.equal(saved.frames.length, 344);
  assert.equal(saved.frames[0].duration_ms, 63);
  assert.equal(header.data, 'original header');
  await el('activateDesign').onclick();
  assert.match(header.data, /#define DESIGN_BRIGHTNESS_PERCENT 18/);
  assert.match(header.data, /#define DESIGN_WIDTH 17/);
  assert.equal([...header.data.matchAll(/\{\.r=\d+,\.g=\d+,\.b=\d+\}/g)].length, 344 * 289);
  assert.deepEqual([...header.data.matchAll(/\{\.r=(\d+),\.g=(\d+),\.b=(\d+)\}/g)].map(m => m.slice(1).map(Number)), saved.frames.flatMap(f => f.pixels));
  assert.equal(config.data, 'CONFIG_LED_DESIGN_CUSTOM=y\n');
  const activated = header.data;
  el('designName').value = 'Test Design';
  approve = false;
  el('outputBrightness').value = '99';
  await el('saveDesign').onclick();
  assert.equal(JSON.parse(library.children.get('test_design.json').data).brightness_percent, 18);
  approve = true;
  await el('openDesign').onclick();
  assert.equal(el('speed').value, '1');
  assert.equal(el('outputBrightness').value, '18');
  assert.equal(run('frames[0].duration_ms'), 63);
  assert.throws(() => run('validateDesign({version:2,width:16,height:17})'));
  assert.throws(() => run('validateDesign({...currentDesign(),brightness_percent:101})'));
  config.data = 'CONFIG_LED_DESIGN_CHRISTMAS_TREE=y\n';
  await el('activateDesign').onclick();
  assert.equal(header.data, activated);
  assert.match(el('libraryStatus').textContent, /CONFIG_LED_DESIGN_CUSTOM/);
  console.log('Studio validation, preset export, library round-trips, save/activate separation and config guard passed.');
}
test().catch(error => {console.error(error); process.exitCode = 1;});
