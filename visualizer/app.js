(function () {
  'use strict';

  const Engine = window.HuffmanEngine;

  const PRESETS = {
    demo: 'this is an example of a huffman tree',
    prose:
      'Huffman coding is an optimal prefix-free lossless data compression algorithm. Frequently occurring characters receive shorter binary codes, while rare characters receive longer codes.',
    repetitive:
      'aaaaaaaabbbbbbbbccccccdddddeeeffghaaaaaaaabbbbbbbbccccccdddddeeeffghaaaaaaaabbbbbbbbccccccdddddeeeffgh',
    single: 'aaaaaaaaaaaa',
    uniform: 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!@#$%^&*()',
    empty: '',
  };

  const els = {
    inputText: document.getElementById('inputText'),
    loadRawFile: document.getElementById('loadRawFile'),
    loadHufFile: document.getElementById('loadHufFile'),
    downloadHufBtn: document.getElementById('downloadHufBtn'),
    statusNotice: document.getElementById('statusNotice'),
    roundTripBadge: document.getElementById('roundTripBadge'),

    metricOriginal: document.getElementById('metricOriginal'),
    metricOriginalSub: document.getElementById('metricOriginalSub'),
    metricPayload: document.getElementById('metricPayload'),
    metricPayloadSub: document.getElementById('metricPayloadSub'),
    metricTotal: document.getElementById('metricTotal'),
    metricTotalSub: document.getElementById('metricTotalSub'),
    metricEntropy: document.getElementById('metricEntropy'),
    metricEntropySub: document.getElementById('metricEntropySub'),

    efficiencySummary: document.getElementById('efficiencySummary'),
    efficiencyBars: document.getElementById('efficiencyBars'),

    stepCounter: document.getElementById('stepCounter'),
    stepResetBtn: document.getElementById('stepResetBtn'),
    stepPrevBtn: document.getElementById('stepPrevBtn'),
    stepPlayBtn: document.getElementById('stepPlayBtn'),
    stepNextBtn: document.getElementById('stepNextBtn'),
    stepEndBtn: document.getElementById('stepEndBtn'),
    animSpeed: document.getElementById('animSpeed'),
    stepDescription: document.getElementById('stepDescription'),
    pqList: document.getElementById('pqList'),

    treeViewport: document.getElementById('treeViewport'),
    treeSvg: document.getElementById('treeSvg'),
    selectedPathInfo: document.getElementById('selectedPathInfo'),
    zoomOutBtn: document.getElementById('zoomOutBtn'),
    zoomResetBtn: document.getElementById('zoomResetBtn'),
    zoomInBtn: document.getElementById('zoomInBtn'),

    symbolCountBadge: document.getElementById('symbolCountBadge'),
    codeTableBody: document.getElementById('codeTableBody'),
    paddingBadge: document.getElementById('paddingBadge'),
    hufFormatBar: document.getElementById('hufFormatBar'),
    bitstreamTokens: document.getElementById('bitstreamTokens'),
    hexPreview: document.getElementById('hexPreview'),
    decodedPreview: document.getElementById('decodedPreview'),
  };

  let state = {
    rawBytes: Engine.encodeUtf8(PRESETS.demo),
    analysis: null,
    stepIdx: 0,
    timerId: null,
    highlightedSymbol: null,
    zoom: 1,
    activePreset: 'demo',
  };

  function setStatus(message, isError) {
    els.statusNotice.textContent = message || '';
    els.statusNotice.classList.toggle('error', Boolean(isError));
  }

  function stopPlayback() {
    if (state.timerId !== null) {
      clearInterval(state.timerId);
      state.timerId = null;
    }
    els.stepPlayBtn.textContent = 'Play';
  }

  function escapeHtml(text) {
    return String(text)
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;');
  }

  function analyzeAndRender(bytes, statusMsg) {
    stopPlayback();
    state.rawBytes = bytes;
    state.analysis = Engine.analyze(bytes);
    state.stepIdx = Math.max(0, state.analysis.steps.length - 1);
    state.highlightedSymbol = null;

    setStatus(statusMsg || '', false);
    renderMetrics();
    renderEfficiencyBars();
    renderStep();
    renderTree();
    renderCodeTable();
    renderBitstreamAndHex();
  }

  function renderMetrics() {
    const a = state.analysis;
    els.roundTripBadge.textContent = a.roundTripOk ? 'Round-Trip: OK' : 'Round-Trip: FAILED';
    els.roundTripBadge.className = 'badge ' + (a.roundTripOk ? 'badge-ok' : 'badge-err');

    els.metricOriginal.textContent = `${a.originalBytes} B`;
    els.metricOriginalSub.textContent = `${a.originalBits} bits (${a.distinctSymbols} distinct symbols)`;

    els.metricPayload.textContent = `${a.payloadBytes} B`;
    els.metricPayloadSub.textContent = `${a.payloadBits} bits (${a.payloadRatioPct.toFixed(1)}% of original)`;

    els.metricTotal.textContent = `${a.totalCompressedBytes} B`;
    els.metricTotalSub.textContent = `Header: ${a.headerSize} B + Payload: ${a.payloadBytes} B (${a.totalRatioPct.toFixed(1)}%)`;

    els.metricEntropy.textContent = `${a.entropy.toFixed(3)} / ${a.avgCodeLength.toFixed(3)}`;
    if (a.distinctSymbols === 0) {
      els.metricEntropySub.textContent = 'Empty input (0 bits/symbol)';
    } else if (a.distinctSymbols === 1) {
      els.metricEntropySub.textContent = 'Single symbol: H = 0, code length = 1.000 bit';
    } else {
      const withinBounds = a.avgCodeLength >= a.entropy - 1e-9 && a.avgCodeLength < a.entropy + 1 + 1e-9;
      els.metricEntropySub.textContent = withinBounds
        ? 'Satisfies H <= L < H + 1 (optimal prefix code)'
        : 'Out of bound';
    }
  }

  function renderEfficiencyBars() {
    const a = state.analysis;
    const maxBytes = Math.max(1, a.originalBytes, a.totalCompressedBytes, a.payloadBytes);
    const theoreticalMinBytes = Math.ceil((a.entropy * a.originalBytes) / 8);

    if (a.originalBytes === 0) {
      els.efficiencySummary.textContent = 'Empty input produces a 14-byte HUF1 header.';
    } else if (a.totalCompressedBytes < a.originalBytes) {
      els.efficiencySummary.textContent = `Saved ${a.totalSavingsPct.toFixed(1)}% overall (${a.payloadSavingsPct.toFixed(1)}% payload-only).`;
    } else {
      els.efficiencySummary.textContent = `Payload saved ${a.payloadSavingsPct.toFixed(1)}%, but ${a.headerSize}-byte header makes total archive larger on small/uniform input.`;
    }

    const rows = [
      { label: 'Original Input', bytes: a.originalBytes, color: '#64748b' },
      { label: 'Entropy Lower Bound', bytes: theoreticalMinBytes, color: '#2dd4bf' },
      { label: 'Huffman Payload Only', bytes: a.payloadBytes, color: '#4f8cff' },
      { label: 'Total HUF1 Archive', bytes: a.totalCompressedBytes, color: a.totalCompressedBytes <= a.originalBytes ? '#38bdf8' : '#f59e0b' },
    ];

    els.efficiencyBars.innerHTML = rows
      .map((r) => {
        const widthPct = a.originalBytes === 0 && r.bytes === 0 ? 0 : Math.max(2, (r.bytes / maxBytes) * 100);
        return `
          <div class="bar-row">
            <span>${r.label}</span>
            <div class="bar-track">
              <div class="bar-fill" style="width:${widthPct.toFixed(1)}%;background:${r.color}"></div>
            </div>
            <span class="bar-value">${r.bytes} B</span>
          </div>
        `;
      })
      .join('');
  }

  function renderStep() {
    const steps = state.analysis.steps;
    const total = Math.max(0, steps.length - 1);
    const idx = Math.min(Math.max(0, state.stepIdx), total);
    state.stepIdx = idx;

    const step = steps[idx];
    els.stepCounter.textContent = `Step ${idx} / ${total}`;
    els.stepDescription.textContent = step ? step.description : '';

    els.stepResetBtn.disabled = idx === 0;
    els.stepPrevBtn.disabled = idx === 0;
    els.stepNextBtn.disabled = idx >= total;
    els.stepEndBtn.disabled = idx >= total;

    if (!step || step.queue.length === 0) {
      els.pqList.innerHTML = '<span class="muted-note">Priority queue is empty.</span>';
    } else {
      const createdId = step.created ? step.created.id : null;
      els.pqList.innerHTML = step.queue
        .map((item) => {
          const isNew = item.id === createdId;
          const isInternal = item.symbol < 0;
          return `
            <div class="pq-chip ${isNew ? 'is-new' : ''} ${isInternal ? 'is-internal' : ''}" title="order=${item.order}">
              <span class="pq-chip-sym">${escapeHtml(item.label)}</span>
              <span class="pq-chip-freq">freq: ${item.freq}</span>
            </div>
          `;
        })
        .join('');
    }
  }

  function findActivePathNodeIds(root, targetSymbol) {
    const nodeIds = new Set();
    const edgeKeys = new Set();
    if (!root || targetSymbol === null) return { nodeIds, edgeKeys };

    function dfs(node) {
      if (!node) return false;
      if (!node.left && !node.right) {
        if (node.symbol === targetSymbol) {
          nodeIds.add(node.id);
          return true;
        }
        return false;
      }
      if (node.left && dfs(node.left)) {
        nodeIds.add(node.id);
        edgeKeys.add(node.id + '->' + node.left.id);
        return true;
      }
      if (node.right && dfs(node.right)) {
        nodeIds.add(node.id);
        edgeKeys.add(node.id + '->' + node.right.id);
        return true;
      }
      return false;
    }

    dfs(root);
    return { nodeIds, edgeKeys };
  }

  function renderTree() {
    const a = state.analysis;
    const svg = els.treeSvg;

    if (!a.root) {
      svg.setAttribute('viewBox', '0 0 420 180');
      svg.setAttribute('width', '420');
      svg.setAttribute('height', '180');
      svg.innerHTML =
        '<text x="210" y="95" text-anchor="middle" fill="#98a6cc" font-size="14">Empty input — no Huffman tree built.</text>';
      els.selectedPathInfo.textContent = 'No symbol highlighted.';
      return;
    }

    const layout = Engine.layoutTree(a.root);
    const { nodeIds, edgeKeys } = findActivePathNodeIds(a.root, state.highlightedSymbol);

    const w = Math.round(layout.width * state.zoom);
    const h = Math.round(layout.height * state.zoom);
    svg.setAttribute('viewBox', `0 0 ${layout.width} ${layout.height}`);
    svg.setAttribute('width', String(w));
    svg.setAttribute('height', String(h));

    const edgeMarkup = layout.edges
      .map((e) => {
        const isActive = edgeKeys.has(e.fromId + '->' + e.toId);
        const stroke = isActive ? '#2dd4bf' : e.bit === '0' ? '#38bdf8' : '#f59e0b';
        const opacity = state.highlightedSymbol === null || isActive ? 0.9 : 0.25;
        const midX = (e.x1 + e.x2) / 2 + (e.bit === '0' ? -9 : 9);
        const midY = (e.y1 + e.y2) / 2 - 4;
        return `
          <line x1="${e.x1}" y1="${e.y1}" x2="${e.x2}" y2="${e.y2}"
                stroke="${stroke}" stroke-width="${isActive ? 3.2 : 1.8}" stroke-opacity="${opacity}" />
          <text x="${midX}" y="${midY}" text-anchor="middle"
                fill="${stroke}" font-size="11" font-weight="700" opacity="${opacity}">${e.bit}</text>
        `;
      })
      .join('');

    const nodeMarkup = layout.nodes
      .map((n) => {
        const isActive = nodeIds.has(n.id);
        const dimmed = state.highlightedSymbol !== null && !isActive;
        const opacity = dimmed ? 0.3 : 1;
        if (n.isLeaf) {
          const fill = isActive ? '#12403c' : '#1a233d';
          const stroke = isActive ? '#2dd4bf' : '#4f8cff';
          return `
            <g class="svg-leaf" data-symbol="${n.symbol}" style="cursor:pointer;opacity:${opacity}">
              <rect x="${n.x - 22}" y="${n.y - 18}" width="44" height="36" rx="8"
                    fill="${fill}" stroke="${stroke}" stroke-width="${isActive ? 2.5 : 1.5}" />
              <text x="${n.x}" y="${n.y - 2}" text-anchor="middle" fill="#e6ecff"
                    font-size="11" font-weight="700" font-family="Consolas, monospace">${escapeHtml(n.label)}</text>
              <text x="${n.x}" y="${n.y + 12}" text-anchor="middle" fill="#98a6cc" font-size="10">${n.freq}</text>
            </g>
          `;
        }
        const fill = isActive ? '#1e3a5f' : '#131a2e';
        const stroke = isActive ? '#2dd4bf' : '#64748b';
        return `
          <g style="opacity:${opacity}">
            <circle cx="${n.x}" cy="${n.y}" r="16" fill="${fill}" stroke="${stroke}" stroke-width="${isActive ? 2.4 : 1.4}" />
            <text x="${n.x}" y="${n.y + 4}" text-anchor="middle" fill="#e6ecff"
                  font-size="11" font-weight="600">${n.freq}</text>
          </g>
        `;
      })
      .join('');

    svg.innerHTML = edgeMarkup + nodeMarkup;

    svg.querySelectorAll('.svg-leaf').forEach((el) => {
      el.addEventListener('click', () => {
        const sym = Number(el.getAttribute('data-symbol'));
        highlightSymbol(state.highlightedSymbol === sym ? null : sym);
      });
    });

    if (state.highlightedSymbol === null) {
      els.selectedPathInfo.textContent = 'No symbol highlighted.';
    } else {
      const code = a.codes[state.highlightedSymbol];
      els.selectedPathInfo.textContent = `Highlighted ${Engine.formatByteLabel(state.highlightedSymbol)} -> Code: ${code} (${code.length} bit${code.length === 1 ? '' : 's'})`;
    }
  }

  function highlightSymbol(sym) {
    state.highlightedSymbol = sym;
    renderTree();
    els.codeTableBody.querySelectorAll('tr').forEach((tr) => {
      tr.classList.toggle('active-row', Number(tr.dataset.symbol) === sym);
    });
  }

  function renderCodeTable() {
    const a = state.analysis;
    els.symbolCountBadge.textContent = `${a.distinctSymbols} symbol${a.distinctSymbols === 1 ? '' : 's'}`;

    if (a.symbols.length === 0) {
      els.codeTableBody.innerHTML =
        '<tr><td colspan="6" class="muted-note">No symbols to display.</td></tr>';
      return;
    }

    els.codeTableBody.innerHTML = a.symbols
      .map((s) => {
        const hex = '0x' + s.symbol.toString(16).padStart(2, '0').toUpperCase();
        return `
          <tr data-symbol="${s.symbol}">
            <td><code>${escapeHtml(s.label)}</code></td>
            <td><code>${hex}</code></td>
            <td>${s.freq}</td>
            <td>${(s.probability * 100).toFixed(1)}%</td>
            <td><span class="code-pill">${escapeHtml(s.code)}</span></td>
            <td>${s.totalBits}</td>
          </tr>
        `;
      })
      .join('');

    els.codeTableBody.querySelectorAll('tr').forEach((tr) => {
      const sym = Number(tr.dataset.symbol);
      tr.addEventListener('mouseenter', () => highlightSymbol(sym));
      tr.addEventListener('mouseleave', () => highlightSymbol(null));
      tr.addEventListener('click', () => highlightSymbol(state.highlightedSymbol === sym ? null : sym));
    });
  }

  function renderBitstreamAndHex() {
    const a = state.analysis;
    els.paddingBadge.textContent = `Last-byte padding: ${a.paddingBits} zero bit(s)`;

    const tableBytes = a.distinctSymbols * 5;
    els.hufFormatBar.innerHTML = `
      <span class="huf-seg">Magic "HUF1" (4 B)</span>
      <span class="huf-seg">Orig Size (8 B)</span>
      <span class="huf-seg">Distinct k=${a.distinctSymbols} (2 B)</span>
      <span class="huf-seg">Freq Table (${tableBytes} B)</span>
      <span class="huf-seg">Packed Payload (${a.payloadBytes} B)</span>
    `;

    if (a.tokenStream.length === 0) {
      els.bitstreamTokens.innerHTML = '<span class="muted-note">No encoded bits.</span>';
    } else {
      const shown = a.tokenStream.slice(0, 200);
      els.bitstreamTokens.innerHTML = shown
        .map(
          (t) =>
            `<span class="bit-token"><span class="sym">${escapeHtml(t.label)}</span><span class="bits">${escapeHtml(t.code)}</span></span>`
        )
        .join('');
    }

    const previewBytes = Array.from(a.compressed.slice(0, 96))
      .map((b) => b.toString(16).padStart(2, '0').toUpperCase())
      .join(' ');
    els.hexPreview.textContent =
      previewBytes + (a.compressed.length > 96 ? ` ... (${a.compressed.length} bytes total)` : '');

    const decoded = Engine.decompressBytes(a.compressed).decompressed;
    const textPreview = Engine.decodeUtf8(decoded.slice(0, 1000));
    els.decodedPreview.textContent =
      decoded.length === 0
        ? '(empty output - 0 bytes)'
        : textPreview + (decoded.length > 1000 ? `\n... (${decoded.length} bytes total)` : '');
  }

  // Event wiring
  document.querySelectorAll('.chip[data-preset]').forEach((btn) => {
    btn.addEventListener('click', () => {
      const key = btn.getAttribute('data-preset');
      state.activePreset = key;
      document.querySelectorAll('.chip[data-preset]').forEach((b) => b.classList.remove('active'));
      btn.classList.add('active');
      const text = PRESETS[key] ?? '';
      els.inputText.value = text;
      analyzeAndRender(Engine.encodeUtf8(text), `Loaded preset: ${btn.textContent}`);
    });
  });

  els.inputText.addEventListener('input', () => {
    document.querySelectorAll('.chip[data-preset]').forEach((b) => b.classList.remove('active'));
    analyzeAndRender(Engine.encodeUtf8(els.inputText.value), '');
  });

  els.loadRawFile.addEventListener('change', async (e) => {
    const file = e.target.files && e.target.files[0];
    if (!file) return;
    const buf = await file.arrayBuffer();
    const bytes = new Uint8Array(buf);
    els.inputText.value = Engine.decodeUtf8(bytes.slice(0, 4000));
    analyzeAndRender(bytes, `Loaded raw file "${file.name}" (${bytes.length} bytes).`);
    e.target.value = '';
  });

  els.loadHufFile.addEventListener('change', async (e) => {
    const file = e.target.files && e.target.files[0];
    if (!file) return;
    try {
      const buf = await file.arrayBuffer();
      const hufBytes = new Uint8Array(buf);
      const dec = Engine.decompressBytes(hufBytes);
      els.inputText.value = Engine.decodeUtf8(dec.decompressed.slice(0, 4000));
      analyzeAndRender(
        dec.decompressed,
        `Decompressed HUF1 archive "${file.name}" (${hufBytes.length} B -> ${dec.originalSize} B).`
      );
    } catch (err) {
      setStatus(`Failed to inspect HUF1 file: ${err.message}`, true);
    }
    e.target.value = '';
  });

  els.downloadHufBtn.addEventListener('click', () => {
    const blob = new Blob([state.analysis.compressed], { type: 'application/octet-stream' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = 'output.huf';
    a.click();
    URL.revokeObjectURL(url);
    setStatus(`Downloaded output.huf (${state.analysis.compressed.length} bytes, HUF1 format).`, false);
  });

  els.stepResetBtn.addEventListener('click', () => {
    stopPlayback();
    state.stepIdx = 0;
    renderStep();
  });

  els.stepPrevBtn.addEventListener('click', () => {
    stopPlayback();
    if (state.stepIdx > 0) state.stepIdx--;
    renderStep();
  });

  els.stepNextBtn.addEventListener('click', () => {
    stopPlayback();
    if (state.stepIdx < state.analysis.steps.length - 1) state.stepIdx++;
    renderStep();
  });

  els.stepEndBtn.addEventListener('click', () => {
    stopPlayback();
    state.stepIdx = Math.max(0, state.analysis.steps.length - 1);
    renderStep();
  });

  els.stepPlayBtn.addEventListener('click', () => {
    if (state.timerId !== null) {
      stopPlayback();
      return;
    }
    const maxStep = Math.max(0, state.analysis.steps.length - 1);
    if (state.stepIdx >= maxStep) state.stepIdx = 0;
    els.stepPlayBtn.textContent = 'Pause';
    renderStep();
    const delay = Number(els.animSpeed.value) || 650;
    state.timerId = setInterval(() => {
      if (state.stepIdx >= maxStep) {
        stopPlayback();
        return;
      }
      state.stepIdx++;
      renderStep();
    }, delay);
  });

  els.zoomInBtn.addEventListener('click', () => {
    state.zoom = Math.min(2.2, +(state.zoom + 0.2).toFixed(2));
    els.zoomResetBtn.textContent = `${Math.round(state.zoom * 100)}%`;
    renderTree();
  });

  els.zoomOutBtn.addEventListener('click', () => {
    state.zoom = Math.max(0.5, +(state.zoom - 0.2).toFixed(2));
    els.zoomResetBtn.textContent = `${Math.round(state.zoom * 100)}%`;
    renderTree();
  });

  els.zoomResetBtn.addEventListener('click', () => {
    state.zoom = 1;
    els.zoomResetBtn.textContent = '100%';
    renderTree();
  });

  // Initial load
  els.inputText.value = PRESETS.demo;
  document.querySelector('.chip[data-preset="demo"]').classList.add('active');
  analyzeAndRender(Engine.encodeUtf8(PRESETS.demo), 'Ready — try editing text, stepping through the min-heap, or loading input.txt.');
})();
