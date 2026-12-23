import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";

const bytes = await readFile(process.argv[2] || "simulator.wasm");
const { instance } = await WebAssembly.instantiate(bytes);
const sim = instance.exports;
sim._initialize();
const image = () => Array.from({length: 8}, (_, i) => sim.image_byte(i))
  .filter(v => v >= 0).map(v => String.fromCharCode(v)).join("");

for (const control of [0, 1]) {
  for (const [index, count] of [3, 2, 3, 3, 1].entries()) {
    assert.equal(sim.simulate(index, control, 0), count);
    assert.equal(image(), "");
    sim.simulate(index, control, 1);
    assert.equal(image(), "LAB-");
    sim.simulate(index, control, count);
    const expected = index === 4 ? "LAB-" : (index === 0 && control ? "LAB-BEAT" : "LAB-DEMO");
    assert.equal(image(), expected);
    assert.equal(sim.matches(), Number(expected === "LAB-DEMO"));
    assert.equal(sim.frame_id(count), -1);
    assert.equal(sim.frame_byte(0, 8), -1);
  }
}
assert.equal(sim.simulate(42, 0, 0), -1);
console.log("WebAssembly passed 5 traces in both modes.");
