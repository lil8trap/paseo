// Run with Node.js to check the actual C++ module shipped inside the offline viewer.
import { readFileSync } from 'node:fs';
import assert from 'node:assert/strict';

const html = readFileSync(new URL('../Paseo.html', import.meta.url), 'utf8');
const encoded = html.match(/atob\(\s*['"]([A-Za-z0-9+/=]+)['"]\s*\)/);
assert(encoded, 'viewer is missing the embedded module');
const { instance } = await WebAssembly.instantiate(Buffer.from(encoded[1], 'base64'));
const api = instance.exports;
api._initialize();
api.setup();
api.reset(1000);
api.aim(0, 0.7, 0, 0.06, 1.37, 51, 16/9);
for (let n = 0; n < 15; n++) {
  api.moveOne();
  api.animate(1, 1);
}
const frame = new Float32Array(api.memory.buffer, api.compose(1, -1), 25);
assert(frame.every(Number.isFinite));
assert.equal(frame[23], 15);
assert.equal(frame[24], 0);
assert.equal(frame[19], 1000);
assert.equal(frame[22], 1000);
assert.equal(api.sizeOfBatch(0, 5), 1000);
assert.equal(api.sizeOfBatch(1, 6), 1);
const avatar = new Float32Array(api.memory.buffer, api.position(0), 2);
const [x, z] = avatar;
api.aim(x, 1, z, 0, 1.56, 4, 16/9);
assert.equal(api.pick(0, 0), 0);
api.labStart(1000);
let full=0, reduced=0, worst=-1;
for (let t=0; t<405; ++t) {
  api.labNext();
  const a=api.labEval(0,1), b=api.labEval(1,1);
  if (t>=45) {
    full+=a; reduced+=b; worst=Math.max(worst,api.labError());
  }
}
assert.equal(worst,0);
assert(reduced<full/2);
console.log('Embedded C++ checks passed. Full and adaptive sample totals:',full,reduced);
