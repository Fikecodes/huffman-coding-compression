/**
 * Huffman Coding Engine & HUF1 Binary Codec
 * Matches the algorithm, deterministic tie-breaking (`order`), single-symbol rule,
 * and HUF1 file format implemented in ../huffman.cpp.
 * Works both in browser (window.HuffmanEngine) and Node.js (module.exports).
 */
(function (rootScope, factory) {
  if (typeof module === 'object' && module.exports) {
    module.exports = factory();
  } else {
    rootScope.HuffmanEngine = factory();
  }
})(typeof globalThis !== 'undefined' ? globalThis : this, function () {
  'use strict';

  class MinHeap {
    constructor(compare) {
      this.items = [];
      this.compare = compare;
    }

    size() {
      return this.items.length;
    }

    isEmpty() {
      return this.items.length === 0;
    }

    peek() {
      return this.items[0] || null;
    }

    push(item) {
      this.items.push(item);
      this._siftUp(this.items.length - 1);
    }

    pop() {
      if (this.items.length === 0) return null;
      const top = this.items[0];
      const last = this.items.pop();
      if (this.items.length > 0) {
        this.items[0] = last;
        this._siftDown(0);
      }
      return top;
    }

    toSortedArray() {
      return [...this.items].sort(this.compare);
    }

    _siftUp(idx) {
      while (idx > 0) {
        const parent = (idx - 1) >> 1;
        if (this.compare(this.items[idx], this.items[parent]) < 0) {
          const tmp = this.items[idx];
          this.items[idx] = this.items[parent];
          this.items[parent] = tmp;
          idx = parent;
        } else {
          break;
        }
      }
    }

    _siftDown(idx) {
      const n = this.items.length;
      while (true) {
        let smallest = idx;
        const left = idx * 2 + 1;
        const right = idx * 2 + 2;
        if (left < n && this.compare(this.items[left], this.items[smallest]) < 0) {
          smallest = left;
        }
        if (right < n && this.compare(this.items[right], this.items[smallest]) < 0) {
          smallest = right;
        }
        if (smallest === idx) break;
        const tmp = this.items[idx];
        this.items[idx] = this.items[smallest];
        this.items[smallest] = tmp;
        idx = smallest;
      }
    }
  }

  function compareNodes(a, b) {
    if (a.freq !== b.freq) return a.freq < b.freq ? -1 : 1;
    return a.order - b.order;
  }

  function formatByteLabel(byteVal) {
    if (byteVal === 32) return "' ' (Space)";
    if (byteVal === 10) return '\\n (LF)';
    if (byteVal === 13) return '\\r (CR)';
    if (byteVal === 9) return '\\t (Tab)';
    if (byteVal < 32 || byteVal > 126) {
      return '0x' + byteVal.toString(16).padStart(2, '0').toUpperCase();
    }
    return "'" + String.fromCharCode(byteVal) + "'";
  }

  function formatShortByte(byteVal) {
    if (byteVal === 32) return 'SPC';
    if (byteVal === 10) return '\\n';
    if (byteVal === 13) return '\\r';
    if (byteVal === 9) return '\\t';
    if (byteVal < 32 || byteVal > 126) {
      return '0x' + byteVal.toString(16).padStart(2, '0').toUpperCase();
    }
    return String.fromCharCode(byteVal);
  }

  function encodeUtf8(text) {
    if (typeof TextEncoder !== 'undefined') {
      return new TextEncoder().encode(text);
    }
    return Uint8Array.from(Buffer.from(text, 'utf8'));
  }

  function decodeUtf8(bytes) {
    if (typeof TextDecoder !== 'undefined') {
      return new TextDecoder('utf-8', { fatal: false }).decode(bytes);
    }
    return Buffer.from(bytes).toString('utf8');
  }

  function countFrequencies(bytes) {
    const freq = new Array(256).fill(0);
    for (let i = 0; i < bytes.length; i++) {
      freq[bytes[i]]++;
    }
    return freq;
  }

  function cloneSubtreeSummary(node) {
    if (!node) return null;
    return {
      id: node.id,
      freq: node.freq,
      symbol: node.symbol,
      order: node.order,
      label: node.symbol >= 0 ? formatShortByte(node.symbol) : 'SUM',
    };
  }

  function buildHuffmanTree(freq) {
    const pq = new MinHeap(compareNodes);
    let order = 0;
    const allNodes = [];
    const steps = [];

    for (let s = 0; s < 256; s++) {
      if (freq[s] > 0) {
        const leaf = {
          id: 'n' + order,
          freq: freq[s],
          symbol: s,
          order: order++,
          left: null,
          right: null,
        };
        allNodes.push(leaf);
        pq.push(leaf);
      }
    }

    if (pq.isEmpty()) {
      steps.push({
        stepIndex: 0,
        action: 'empty',
        description: 'Empty input: no symbols found, tree is empty.',
        popped: [],
        created: null,
        queue: [],
      });
      return { root: null, codes: new Array(256).fill(''), steps, nodeCount: 0 };
    }

    steps.push({
      stepIndex: 0,
      action: 'init',
      description: `Inserted ${pq.size()} distinct symbol leaf node(s) into the min-priority queue.`,
      popped: [],
      created: null,
      queue: pq.toSortedArray().map(cloneSubtreeSummary),
    });

    let root = null;
    if (pq.size() === 1) {
      const only = pq.pop();
      const parent = {
        id: 'n' + order,
        freq: only.freq,
        symbol: -1,
        order: order++,
        left: only,
        right: null,
      };
      allNodes.push(parent);
      pq.push(parent);
      root = parent;
      steps.push({
        stepIndex: 1,
        action: 'single',
        description: `Only 1 symbol (${formatByteLabel(only.symbol)}): wrapped with a parent node so it gets a 1-bit code ("0").`,
        popped: [cloneSubtreeSummary(only)],
        created: cloneSubtreeSummary(parent),
        queue: pq.toSortedArray().map(cloneSubtreeSummary),
      });
    } else {
      let stepIndex = 1;
      while (pq.size() > 1) {
        const a = pq.pop();
        const b = pq.pop();
        const parent = {
          id: 'n' + order,
          freq: a.freq + b.freq,
          symbol: -1,
          order: order++,
          left: a,
          right: b,
        };
        allNodes.push(parent);
        pq.push(parent);
        steps.push({
          stepIndex: stepIndex++,
          action: 'merge',
          description: `Popped ${cloneSubtreeSummary(a).label} (${a.freq}) and ${cloneSubtreeSummary(b).label} (${b.freq}) -> merged into internal node (${parent.freq}) and pushed back.`,
          popped: [cloneSubtreeSummary(a), cloneSubtreeSummary(b)],
          created: cloneSubtreeSummary(parent),
          queue: pq.toSortedArray().map(cloneSubtreeSummary),
        });
      }
      root = pq.pop();
    }

    const codes = new Array(256).fill('');
    function assignCodes(node, path) {
      if (!node) return;
      if (!node.left && !node.right) {
        codes[node.symbol] = path;
        return;
      }
      if (node.left) assignCodes(node.left, path + '0');
      if (node.right) assignCodes(node.right, path + '1');
    }
    assignCodes(root, '');

    return { root, codes, steps, nodeCount: allNodes.length };
  }

  function putLittleEndian(out, value, nBytes) {
    let v = BigInt(value);
    for (let i = 0; i < nBytes; i++) {
      out.push(Number((v >> BigInt(8 * i)) & 0xffn));
    }
  }

  function getLittleEndian(bytes, posObj, nBytes) {
    if (posObj.pos + nBytes > bytes.length) {
      throw new Error('Truncated HUF1 file');
    }
    let v = 0n;
    for (let i = 0; i < nBytes; i++) {
      v |= BigInt(bytes[posObj.pos++]) << BigInt(8 * i);
    }
    return Number(v);
  }

  function compressBytes(bytes) {
    const data = bytes instanceof Uint8Array ? bytes : Uint8Array.from(bytes);
    const freq = countFrequencies(data);
    const { root, codes, steps, nodeCount } = buildHuffmanTree(freq);

    const out = [0x48, 0x55, 0x46, 0x31]; // "HUF1"
    putLittleEndian(out, data.length, 8);

    let distinct = 0;
    for (let s = 0; s < 256; s++) {
      if (freq[s] > 0) distinct++;
    }
    putLittleEndian(out, distinct, 2);

    for (let s = 0; s < 256; s++) {
      if (freq[s] === 0) continue;
      if (freq[s] > 0xffffffff) {
        throw new Error('Symbol frequency exceeds 32-bit HUF1 limit');
      }
      out.push(s);
      putLittleEndian(out, freq[s], 4);
    }

    const headerSize = out.length;
    let cur = 0;
    let nbits = 0;
    let payloadBits = 0;
    const tokenStream = [];

    for (let i = 0; i < data.length; i++) {
      const b = data[i];
      const code = codes[b];
      payloadBits += code.length;
      if (i < 512) {
        tokenStream.push({ index: i, byte: b, label: formatShortByte(b), code });
      }
      for (let j = 0; j < code.length; j++) {
        cur = ((cur << 1) | (code[j] === '1' ? 1 : 0)) & 0xff;
        if (++nbits === 8) {
          out.push(cur);
          cur = 0;
          nbits = 0;
        }
      }
    }
    const paddingBits = nbits === 0 ? 0 : 8 - nbits;
    if (nbits > 0) {
      out.push((cur << paddingBits) & 0xff);
    }

    return {
      compressed: Uint8Array.from(out),
      freq,
      root,
      codes,
      steps,
      nodeCount,
      distinct,
      headerSize,
      payloadBits,
      payloadBytes: out.length - headerSize,
      paddingBits,
      tokenStream,
    };
  }

  function decompressBytes(input) {
    const bytes = input instanceof Uint8Array ? input : Uint8Array.from(input);
    if (
      bytes.length < 14 ||
      bytes[0] !== 0x48 ||
      bytes[1] !== 0x55 ||
      bytes[2] !== 0x46 ||
      bytes[3] !== 0x31
    ) {
      throw new Error('Not a valid HUF1 file (bad magic header)');
    }

    const posObj = { pos: 4 };
    const originalSize = getLittleEndian(bytes, posObj, 8);
    const distinct = getLittleEndian(bytes, posObj, 2);
    if (distinct > 256) {
      throw new Error('Corrupt HUF1 header (invalid symbol count)');
    }

    const freq = new Array(256).fill(0);
    const seen = new Array(256).fill(false);
    let totalFreq = 0;

    for (let i = 0; i < distinct; i++) {
      const s = getLittleEndian(bytes, posObj, 1);
      if (seen[s]) throw new Error('Corrupt HUF1 header (duplicate symbol)');
      seen[s] = true;
      const f = getLittleEndian(bytes, posObj, 4);
      if (f === 0) throw new Error('Corrupt HUF1 header (zero frequency)');
      freq[s] = f;
      totalFreq += f;
    }

    if (totalFreq !== originalSize) {
      throw new Error('Corrupt HUF1 header (frequency sum does not match original size)');
    }

    const headerSize = posObj.pos;
    if (originalSize === 0) {
      return {
        decompressed: new Uint8Array(0),
        originalSize,
        distinct,
        headerSize,
        freq,
        trailingBytes: bytes.length - posObj.pos,
      };
    }

    const minPayloadBytes = Math.ceil(originalSize / 8);
    if (bytes.length - posObj.pos < minPayloadBytes) {
      throw new Error('Corrupt HUF1 data (payload too short)');
    }

    const { root } = buildHuffmanTree(freq);
    if (!root) {
      throw new Error('Corrupt HUF1 header (empty tree)');
    }

    const out = new Uint8Array(originalSize);
    let outLen = 0;
    let node = root;
    let p = posObj.pos;

    for (; p < bytes.length && outLen < originalSize; p++) {
      for (let bit = 7; bit >= 0 && outLen < originalSize; bit--) {
        node = (bytes[p] >> bit) & 1 ? node.right : node.left;
        if (!node) throw new Error('Corrupt HUF1 bitstream (invalid tree path)');
        if (!node.left && !node.right) {
          out[outLen++] = node.symbol;
          node = root;
        }
      }
    }

    if (outLen !== originalSize) {
      throw new Error('Corrupt HUF1 data (unexpected end of bitstream)');
    }

    return {
      decompressed: out,
      originalSize,
      distinct,
      headerSize,
      freq,
      trailingBytes: bytes.length - p,
    };
  }

  function analyze(bytes) {
    const data = bytes instanceof Uint8Array ? bytes : Uint8Array.from(bytes);
    const enc = compressBytes(data);
    const dec = decompressBytes(enc.compressed);

    let roundTripOk = dec.decompressed.length === data.length;
    if (roundTripOk) {
      for (let i = 0; i < data.length; i++) {
        if (dec.decompressed[i] !== data[i]) {
          roundTripOk = false;
          break;
        }
      }
    }

    const n = data.length;
    const symbols = [];
    let entropy = 0;

    for (let s = 0; s < 256; s++) {
      if (enc.freq[s] > 0) {
        const count = enc.freq[s];
        const probability = n > 0 ? count / n : 0;
        const code = enc.codes[s];
        entropy -= probability * Math.log2(probability);
        symbols.push({
          symbol: s,
          label: formatByteLabel(s),
          shortLabel: formatShortByte(s),
          freq: count,
          probability,
          code,
          codeLen: code.length,
          totalBits: count * code.length,
        });
      }
    }

    symbols.sort((a, b) => {
      if (b.freq !== a.freq) return b.freq - a.freq;
      return a.symbol - b.symbol;
    });

    const avgCodeLength = n > 0 ? enc.payloadBits / n : 0;
    const originalBits = n * 8;
    const payloadRatioPct = originalBits > 0 ? (enc.payloadBits / originalBits) * 100 : 0;
    const totalRatioPct = n > 0 ? (enc.compressed.length / n) * 100 : 0;
    const payloadSavingsPct = originalBits > 0 ? (1 - enc.payloadBits / originalBits) * 100 : 0;
    const totalSavingsPct = n > 0 ? (1 - enc.compressed.length / n) * 100 : 0;

    return {
      originalBytes: n,
      originalBits,
      compressed: enc.compressed,
      headerSize: enc.headerSize,
      payloadBits: enc.payloadBits,
      payloadBytes: enc.payloadBytes,
      paddingBits: enc.paddingBits,
      totalCompressedBytes: enc.compressed.length,
      distinctSymbols: enc.distinct,
      nodeCount: enc.nodeCount,
      entropy,
      avgCodeLength,
      payloadRatioPct,
      totalRatioPct,
      payloadSavingsPct,
      totalSavingsPct,
      roundTripOk,
      symbols,
      root: enc.root,
      codes: enc.codes,
      steps: enc.steps,
      tokenStream: enc.tokenStream,
    };
  }

  /**
   * Computes clean (x, y) coordinates for SVG tree rendering using leaf spacing.
   */
  function layoutTree(root) {
    if (!root) return { nodes: [], edges: [], width: 400, height: 180 };

    let leafCounter = 0;
    let maxDepth = 0;
    const nodes = [];
    const edges = [];

    function assignCoords(node, depth) {
      if (!node) return 0;
      if (depth > maxDepth) maxDepth = depth;

      if (!node.left && !node.right) {
        const x = leafCounter++;
        const entry = {
          id: node.id,
          freq: node.freq,
          symbol: node.symbol,
          label: formatShortByte(node.symbol),
          isLeaf: true,
          depth,
          gridX: x,
        };
        nodes.push(entry);
        return x;
      }

      const childXs = [];
      if (node.left) {
        const lx = assignCoords(node.left, depth + 1);
        childXs.push(lx);
      }
      if (node.right) {
        const rx = assignCoords(node.right, depth + 1);
        childXs.push(rx);
      }
      const x =
        childXs.length === 2
          ? (childXs[0] + childXs[1]) / 2
          : childXs[0];

      const entry = {
        id: node.id,
        freq: node.freq,
        symbol: node.symbol,
        label: String(node.freq),
        isLeaf: false,
        depth,
        gridX: x,
      };
      nodes.push(entry);

      if (node.left) {
        edges.push({ fromId: node.id, toId: node.left.id, bit: '0' });
      }
      if (node.right) {
        edges.push({ fromId: node.id, toId: node.right.id, bit: '1' });
      }
      return x;
    }

    assignCoords(root, 0);

    const colSpacing = Math.max(46, Math.min(78, 900 / Math.max(1, leafCounter)));
    const rowSpacing = 68;
    const padX = 48;
    const padY = 42;

    const byId = new Map();
    for (const n of nodes) {
      n.x = padX + n.gridX * colSpacing;
      n.y = padY + n.depth * rowSpacing;
      byId.set(n.id, n);
    }

    const resolvedEdges = edges.map((e) => {
      const from = byId.get(e.fromId);
      const to = byId.get(e.toId);
      return {
        fromId: e.fromId,
        toId: e.toId,
        bit: e.bit,
        x1: from.x,
        y1: from.y,
        x2: to.x,
        y2: to.y,
      };
    });

    const width = Math.max(420, padX * 2 + Math.max(0, leafCounter - 1) * colSpacing);
    const height = Math.max(200, padY * 2 + maxDepth * rowSpacing);

    return { nodes, edges: resolvedEdges, width, height };
  }

  return {
    MinHeap,
    compareNodes,
    formatByteLabel,
    formatShortByte,
    encodeUtf8,
    decodeUtf8,
    countFrequencies,
    buildHuffmanTree,
    compressBytes,
    decompressBytes,
    analyze,
    layoutTree,
  };
});
