const assert = require('assert');
const fs = require('fs');
const path = require('path');
const Engine = require('./huffman-engine.js');

function testDemoSentence() {
  const bytes = Engine.encodeUtf8('this is an example of a huffman tree');
  const res = Engine.analyze(bytes);

  assert.strictEqual(res.originalBytes, 36);
  assert.strictEqual(res.distinctSymbols, 16);
  assert.strictEqual(res.payloadBits, 135);
  assert.strictEqual(res.payloadBytes, 17);
  assert.strictEqual(res.headerSize, 94);
  assert.strictEqual(res.totalCompressedBytes, 111);
  assert(Math.abs(res.entropy - 3.714) < 0.002, `Expected entropy ~3.714, got ${res.entropy}`);
  assert(Math.abs(res.avgCodeLength - 3.750) < 0.001, `Expected avg length 3.750, got ${res.avgCodeLength}`);
  assert.strictEqual(res.roundTripOk, true);
}

function testEdgeCases() {
  // Empty input
  const empty = Engine.analyze(new Uint8Array(0));
  assert.strictEqual(empty.originalBytes, 0);
  assert.strictEqual(empty.totalCompressedBytes, 14);
  assert.strictEqual(empty.roundTripOk, true);

  // Single repeated character
  const single = Engine.analyze(Engine.encodeUtf8('aaaa'));
  assert.strictEqual(single.distinctSymbols, 1);
  assert.strictEqual(single.codes['a'.charCodeAt(0)], '0');
  assert.strictEqual(single.payloadBits, 4);
  assert.strictEqual(single.roundTripOk, true);

  // All 256 byte values
  const allBytes = new Uint8Array(256);
  for (let i = 0; i < 256; i++) allBytes[i] = i;
  const full = Engine.analyze(allBytes);
  assert.strictEqual(full.distinctSymbols, 256);
  assert.strictEqual(full.roundTripOk, true);

  // Prefix-free check across active codes
  const activeCodes = full.symbols.map((s) => s.code);
  for (let i = 0; i < activeCodes.length; i++) {
    for (let j = 0; j < activeCodes.length; j++) {
      if (i !== j) {
        assert(!activeCodes[j].startsWith(activeCodes[i]), 'Prefix-free property violated');
      }
    }
  }
}

function testInputTxtAndLayout() {
  const inputPath = path.join(__dirname, '..', 'input.txt');
  const fileBytes = new Uint8Array(fs.readFileSync(inputPath));
  const res = Engine.analyze(fileBytes);
  assert.strictEqual(res.roundTripOk, true);
  assert(res.avgCodeLength >= res.entropy - 1e-9);
  assert(res.avgCodeLength < res.entropy + 1 + 1e-9);

  const layout = Engine.layoutTree(res.root);
  assert(layout.nodes.length === res.nodeCount);
  assert(layout.edges.length === res.nodeCount - 1);
}

function testCorruptHuf1Rejected() {
  assert.throws(() => Engine.decompressBytes(new Uint8Array([1, 2, 3, 4])), /HUF1/);
  const valid = Engine.compressBytes(Engine.encodeUtf8('huffman test')).compressed;
  const truncated = valid.slice(0, valid.length - 3);
  assert.throws(() => Engine.decompressBytes(truncated), /HUF1/);
}

function testVisualizerDomIds() {
  const html = fs.readFileSync(path.join(__dirname, 'index.html'), 'utf8');
  const app = fs.readFileSync(path.join(__dirname, 'app.js'), 'utf8');
  const ids = [...app.matchAll(/getElementById\('([^']+)'\)/g)].map((m) => m[1]);
  assert(ids.length > 0, 'Expected DOM IDs in app.js');
  for (const id of ids) {
    assert(html.includes(`id="${id}"`), `Missing DOM element id="${id}" in index.html`);
  }
}

testDemoSentence();
testEdgeCases();
testInputTxtAndLayout();
testCorruptHuf1Rejected();
testVisualizerDomIds();
console.log('All visualizer engine, DOM ID, and HUF1 compatibility tests passed.');
