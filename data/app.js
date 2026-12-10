const $ = (s, r = document) => r.querySelector(s);
const $$ = (s, r = document) => [...r.querySelectorAll(s)];
const api = (p, o) => fetch('/api/' + p, o).then(r => r.json());
const fmt = (n, d = 1) => (n == null || isNaN(n)) ? '–' : Number(n).toFixed(d);
const fmtTs = t => t ? new Date(t * 1000).toLocaleString() : '–';

// ---- Tabs ----
$$('.tab').forEach(b => b.onclick = () => {
  $$('.tab').forEach(x => x.classList.toggle('active', x === b));
  $$('.panel').forEach(p => p.classList.toggle('active', p.id === b.dataset.tab));
  if (b.dataset.tab === 'history') loadHistory();
  if (b.dataset.tab === 'config') loadConfig();
});

// ---- Status ----
let lastState = 'idle';
async function refreshStatus() {
  try {
    const s = await api('status');
    $('#conn').textContent = s.ap ? 'AP mode' : (s.wifi ? 'online' : 'offline');
    $('#totalL').textContent = s.valid ? fmt(s.total_liters, 0) : '–';
    $('#fillPct').textContent = s.valid ? fmt(s.fill_percentage, 1) : '–';
    $('#singleL').textContent = s.valid ? fmt(s.single_tank_liters, 0) : '–';
    $('#heightCm').textContent = s.valid ? fmt(s.height_cm, 1) : '–';
    $('#lastTs').textContent = fmtTs(s.timestamp);
    $('#sysInfo').textContent = `IP ${s.ip} · MQTT ${s.mqtt ? 'connected' : 'disconnected'} · heap ${s.heap} B`;
    const running = s.state === 'running';
    $('#scanBtn').disabled = running;
    $('#scanProg').hidden = !running;
    $('#scanProg').value = s.ledCount ? s.progress * 100 / s.ledCount : 0;
    $('#scanInfo').textContent = running ? `Scanning LED ${s.progress}/${s.ledCount}…`
      : s.state === 'no_transition' ? 'No oil/air transition found – adjust threshold' : '';
    if (running || lastState === 'running') drawDiag();
    lastState = s.state;
    setTimeout(refreshStatus, running ? 1000 : 5000);
  } catch (e) {
    $('#conn').textContent = 'no connection';
    setTimeout(refreshStatus, 5000);
  }
}
$('#scanBtn').onclick = async () => {
  await api('scan', { method: 'POST' });
  setTimeout(refreshStatus, 300);
};

async function drawDiag() {
  const r = await api('readings');
  const box = $('#diag');
  let cv = $('canvas', box);
  if (!cv) { cv = document.createElement('canvas'); box.appendChild(cv); }
  cv.width = box.clientWidth * 2; cv.height = box.clientHeight * 2;
  const g = cv.getContext('2d'), W = cv.width, H = cv.height, n = r.data.length;
  g.clearRect(0, 0, W, H);
  if (!n) return;
  const bw = W / n;
  r.data.forEach((v, i) => {
    const hgt = v / 1023 * H;
    g.fillStyle = v - r.ambient > r.threshold ? '#ffd77a' : '#3aa0ff';
    g.fillRect(i * bw, H - hgt, Math.max(bw - 0.5, 1), hgt);
  });
  const ty = H - Math.min(1023, r.ambient + r.threshold) / 1023 * H;
  g.strokeStyle = '#3ecf8e'; g.lineWidth = 2;
  g.beginPath(); g.moveTo(0, ty); g.lineTo(W, ty); g.stroke();
  if (r.index >= 0) {
    g.strokeStyle = '#ff5c5c';
    g.beginPath(); g.moveTo(r.index * bw, 0); g.lineTo(r.index * bw, H); g.stroke();
  }
}

// ---- History ----
let range = '1W', chart = null, chartJsState = 'idle';
$$('.range button').forEach(b => b.onclick = () => {
  range = b.dataset.r;
  $$('.range button').forEach(x => x.classList.toggle('active', x === b));
  loadHistory();
});
function loadChartJs() {
  if (chartJsState !== 'idle') return;
  chartJsState = 'loading';
  const s = document.createElement('script');
  s.src = 'https://cdn.jsdelivr.net/npm/chart.js@4.4.1/dist/chart.umd.min.js';
  s.onload = () => { chartJsState = 'ok'; loadHistory(); };
  s.onerror = () => { chartJsState = 'failed'; loadHistory(); };
  document.head.appendChild(s);
  setTimeout(() => { if (chartJsState === 'loading') { chartJsState = 'failed'; loadHistory(); } }, 5000);
}
async function loadHistory() {
  const data = await api('history?range=' + range);
  const tb = $('#histTable tbody');
  tb.innerHTML = [...data].reverse().map(p =>
    `<tr><td>${new Date(p.t * 1000).toLocaleDateString()}</td><td>${fmt(p.h)}</td><td>${fmt(p.s, 0)}</td><td>${fmt(p.l, 0)}</td><td>${fmt(p.p)}</td></tr>`).join('');
  loadChartJs();
  if (chartJsState === 'loading') { $('#chart').hidden = true; $('#svgChart').hidden = false; drawSvg(data); return; }
  const labels = data.map(p => new Date(p.t * 1000).toLocaleDateString());
  const vals = data.map(p => p.l);
  if (chartJsState === 'ok' && window.Chart) {
    $('#svgChart').hidden = true; $('#chart').hidden = false;
    if (chart) chart.destroy();
    chart = new Chart($('#chart'), {
      type: 'line',
      data: { labels, datasets: [{ label: 'Total liters', data: vals, borderColor: '#3aa0ff', tension: 0.3, fill: false }] },
      options: { responsive: true, maintainAspectRatio: false, scales: { y: { beginAtZero: true } } }
    });
  } else {
    $('#chart').hidden = true; $('#svgChart').hidden = false;
    drawSvg(data);
  }
}
function drawSvg(data) {
  const svg = $('#svgChart'), W = 600, H = 260, P = 36;
  svg.setAttribute('viewBox', `0 0 ${W} ${H}`);
  if (!data.length) { svg.innerHTML = `<text x="${W / 2}" y="${H / 2}" fill="#8aa0b3" text-anchor="middle">No data</text>`; return; }
  const max = Math.max(1, ...data.map(p => p.l)) * 1.05;
  const x = i => P + (data.length === 1 ? (W - 2 * P) / 2 : i * (W - 2 * P) / (data.length - 1));
  const y = v => H - P - v / max * (H - 2 * P);
  const pts = data.map((p, i) => `${x(i)},${y(p.l)}`).join(' ');
  let out = `<line x1="${P}" y1="${H - P}" x2="${W - P}" y2="${H - P}" stroke="#2a3642"/>
    <line x1="${P}" y1="${P}" x2="${P}" y2="${H - P}" stroke="#2a3642"/>
    <text x="4" y="${P}" fill="#8aa0b3" font-size="11">${Math.round(max)} L</text>
    <text x="4" y="${H - P}" fill="#8aa0b3" font-size="11">0</text>
    <polyline fill="none" stroke="#3aa0ff" stroke-width="2" points="${pts}"/>`;
  data.forEach((p, i) => out += `<circle cx="${x(i)}" cy="${y(p.l)}" r="3" fill="#3aa0ff"/>`);
  const f = new Date(data[0].t * 1000).toLocaleDateString(), l = new Date(data[data.length - 1].t * 1000).toLocaleDateString();
  out += `<text x="${P}" y="${H - 10}" fill="#8aa0b3" font-size="11">${f}</text><text x="${W - P}" y="${H - 10}" fill="#8aa0b3" font-size="11" text-anchor="end">${l}</text>`;
  svg.innerHTML = out;
}
$('#clearHist').onclick = async () => {
  if (confirm('Delete all history?')) { await api('history', { method: 'DELETE' }); loadHistory(); }
};

// ---- Config ----
const form = $('#cfgForm');
const RESERVED = [4, 12, 13, 15];
async function loadConfig() {
  const c = await api('config');
  for (const el of form.elements) {
    if (!el.name || !(el.name in c)) continue;
    if (el.type === 'checkbox') el.checked = !!c[el.name]; else el.value = c[el.name];
  }
  checkPin();
}
function checkPin() {
  $('#pinWarn').hidden = !RESERVED.includes(+form.ledPin.value);
}
form.ledPin.oninput = checkPin;
form.onsubmit = async e => {
  e.preventDefault();
  const body = {};
  for (const el of form.elements) {
    if (!el.name) continue;
    if (el.type === 'checkbox') body[el.name] = el.checked;
    else if (el.type === 'number') body[el.name] = parseFloat(el.value);
    else body[el.name] = el.value;
  }
  const r = await api('config', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(body) });
  $('#saveMsg').textContent = r.ok ? 'Saved ✔ (Wi-Fi may reconnect)' : 'Error: ' + (r.error || '');
  $('#saveMsg').style.color = r.ok ? '#3ecf8e' : '#ff5c5c';
};

refreshStatus();
drawDiag();
loadConfig();
