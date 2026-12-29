const $ = (id) => document.getElementById(id);
const narrow = () => matchMedia('(max-width:620px),(max-height:550px)').matches;
const bound = (x, a, b) => Math.max(a, Math.min(b, x));
const numberFormat = new Intl.NumberFormat('en-US');
const fmt = (x) => numberFormat.format(Math.round(x));
const p95 = (data) => [...data].sort((a, b) => a - b)[Math.ceil(data.length * 0.95) - 1];
const avg = (data) => data.reduce((x, y) => x + y, 0) / data.length;
const sleepFrame = () => new Promise((resolve) => requestAnimationFrame(resolve));

async function openPlaza() {
  const canvas = $('view');
  const gl = canvas.getContext('webgl2', {
    alpha: false,
    antialias: true,
    powerPreference: 'high-performance',
  });
  if (!gl)
    throw Error(
      'Paseo needs WebGL 2. Open this downloaded file in a browser with hardware acceleration enabled.',
    );
  canvas.addEventListener('webglcontextlost', () =>
    showFailure(Error('Graphics context lost. Reload this file to start again.')),
  );
  const bytes = Uint8Array.from(atob('{{BINARY}}'), (x) => x.charCodeAt(0));
  const { instance } = await WebAssembly.instantiate(bytes);
  const api = instance.exports;
  api._initialize();
  api.setup();
  const render = createRenderer(gl, api);
  let adaptive = true,
    population = 360,
    paused = matchMedia('(prefers-reduced-motion: reduce)').matches;
  let lag = 0,
    dirty = true,
    follow = -1,
    last = 0,
    hudLast = 0,
    pendingReset = false;
  let frameTimes = [],
    work = [],
    moving = false;
  const cull = $('cull'),
    tint = $('tint'),
    amount = $('amount');
  const metrics = $('graph').getContext('2d');
  const presets = {
    plaza: { x: -1.24, y: 1.49, z: 6.4, a: 0.258, e: 0.387, d: 10.3 },
    street: { x: 7.7, y: 1.22, z: 3, a: 0.29, e: 0.145, d: 6.4 },
    aerial: { x: 0, y: 0.7, z: 0, a: 0.06, e: 1.37, d: 51 },
  };
  let camera = { ...presets.plaza };
  function fit() {
    // Limit the backing store on high-DPI displays.
    const w = canvas.clientWidth,
      h = canvas.clientHeight;
    const pixelRatio = Math.min(devicePixelRatio || 1, 1.75, Math.sqrt(2800000 / Math.max(1, w * h)));
    canvas.width = Math.max(1, Math.round(w * pixelRatio));
    canvas.height = Math.max(1, Math.round(h * pixelRatio));
    dirty = true;
  }
  fit();
  new ResizeObserver(fit).observe(canvas);
  function collapse(button, panel, hide) {
    $(button).setAttribute('aria-expanded', String(!hide));
    $(panel).hidden = hide;
  }
  for (const [button, panel] of [
    ['togglePanel', 'settings'],
    ['toggleStats', 'metrics'],
  ]) {
    $(button).onclick = () => {
      if (narrow() && $(panel).hidden) {
        if (panel === 'settings') collapse('toggleStats', 'metrics', true);
        else collapse('togglePanel', 'settings', true);
      }
      collapse(button, panel, !$(panel).hidden);
    };
    if (narrow()) collapse(button, panel, true);
  }
  function resetStats() {
    frameTimes = [];
    work = [];
    hudLast = 0;
    $('fps').textContent = $('p95').textContent = $('samples').textContent = '—';
    metrics.clearRect(0, 0, 352, 70);
  }
  function target(id) {
    follow = id;
    $('note').style.opacity = 0;
    $('following').hidden = id < 0;
    if (id >= 0) {
      $('following').querySelector('span').textContent = 'Following #' + String(id + 1).padStart(3, '0');
      camera.e = 0.39;
      camera.d = 5.35;
      camera.y = 1.02;
      activeCamera('');
    }
    dirty = true;
  }
  $('following').onclick = () => target(-1);
  setTimeout(() => ($('note').style.opacity = 0), 6800);
  function reset() {
    api.reset(population);
    target(-1);
    lag = 0;
    last = 0;
    dirty = true;
    pendingReset = false;
    resetStats();
  }
  amount.oninput = () => {
    population = Number(amount.value);
    $('population').textContent = fmt(population);
    amount.style.setProperty('--amount', ((population - 1) / 999) * 100 + '%');
    pendingReset = true;
  };
  $('restart').onclick = reset;
  function updatePlayback() {
    $('playback')
      .querySelector('use')
      .setAttribute('href', paused ? '#play' : '#pause');
    $('playback').setAttribute('aria-label', paused ? 'Play' : 'Pause');
    $('status').textContent = paused ? 'Paused' : 'Running';
    $('status').classList.toggle('paused', paused);
    last = 0;
    if (!paused) resetStats();
    dirty = true;
  }
  $('playback').onclick = () => {
    paused = !paused;
    updatePlayback();
  };
  $('speed').onchange = () => {
    $('rate').textContent = $('speed').selectedOptions[0].textContent;
    if (paused) {
      paused = false;
      updatePlayback();
    }
  };
  function policy(enabled) {
    adaptive = enabled;
    $('base').setAttribute('aria-pressed', String(!enabled));
    $('adaptive').setAttribute('aria-pressed', String(enabled));
    dirty = true;
    resetStats();
  }
  $('base').onclick = () => policy(false);
  $('adaptive').onclick = () => policy(true);
  cull.onchange = () => {
    dirty = true;
    resetStats();
  };
  tint.onchange = () => (dirty = true);

  function activeCamera(name) {
    for (const k in presets) $(k).setAttribute('aria-pressed', String(k === name));
  }
  function setView(name) {
    target(-1);
    camera = { ...presets[name] };
    activeCamera(name);
  }
  for (const k in presets) $(k).onclick = () => setView(k);
  $('home').onclick = () => setView('plaza');
  function zoom(factor) {
    camera.d = bound(camera.d * factor, 2.45, 68);
    dirty = true;
    activeCamera('');
  }
  $('plusBtn').onclick = () => zoom(0.81);
  $('minusBtn').onclick = () => zoom(1.24);
  canvas.addEventListener(
    'wheel',
    (e) => {
      e.preventDefault();
      zoom(Math.exp(bound(e.deltaY * (e.deltaMode === 1 ? 0.025 : 0.0014), -0.38, 0.38)));
    },
    { passive: false },
  );
  const touches = new Map();
  let selectedStart = null,
    pinched = false,
    oldDistance = 0;
  const separation = () => Math.hypot(...V.sub(...touches.values()));
  canvas.oncontextmenu = (e) => e.preventDefault();
  canvas.onpointerdown = (e) => {
    canvas.setPointerCapture(e.pointerId);
    touches.set(e.pointerId, [e.clientX, e.clientY]);
    if (touches.size === 1) {
      selectedStart = [e.clientX, e.clientY];
      pinched = false;
      moving = false;
    } else if (touches.size === 2) {
      pinched = true;
      oldDistance = separation();
    }
  };
  canvas.onpointermove = (e) => {
    if (!touches.has(e.pointerId)) return;
    const prev = touches.get(e.pointerId);
    const pos = [e.clientX, e.clientY];
    touches.set(e.pointerId, pos);
    if (touches.size > 1) {
      if (touches.size === 2) {
        const dist = separation();
        if (dist > 1 && oldDistance > 1) zoom(oldDistance / dist);
        oldDistance = dist;
      }
      return;
    }
    if (!moving && Math.hypot(...V.sub(pos, selectedStart)) < 4) return;
    moving = true;
    const [dx, dy] = V.sub(pos, prev);
    const c = camera;
    if (e.shiftKey || e.buttons & 2) {
      target(-1);
      const r = (0.89 * c.d) / canvas.clientHeight;
      c.x += (-dx * Math.cos(c.a) - dy * Math.sin(c.a)) * r;
      c.z += (dx * Math.sin(c.a) - dy * Math.cos(c.a)) * r;
      const len = Math.max(1, Math.hypot(c.x, c.z) / 22);
      c.x /= len;
      c.z /= len;
    } else {
      c.a -= dx * 0.006;
      c.e = bound(c.e + dy * 0.005, 0.045, 1.562);
    }
    dirty = true;
    activeCamera('');
  };
  canvas.onpointerup = (e) => {
    touches.delete(e.pointerId);
    if (!moving && !pinched && e.button === 0) {
      const rect = canvas.getBoundingClientRect();
      target(
        api.pick(
          (2 * (e.clientX - rect.left)) / rect.width - 1,
          1 - (2 * (e.clientY - rect.top)) / rect.height,
        ),
      );
    }
  };
  canvas.onpointercancel = (e) => touches.delete(e.pointerId);

  function drawGraph() {
    const w = 352,
      h = 70,
      ctx = metrics;
    ctx.clearRect(0, 0, w, h);
    if (frameTimes.length < 2) return;
    const data = frameTimes.slice(-86);
    const scale = Math.max(25, p95(data) * 1.35);
    const path = new Path2D();
    data.forEach((v, i) =>
      path.lineTo((w * i) / (data.length - 1), h - 3 - bound(v / scale, 0, 1) * (h - 6)),
    );
    ctx.strokeStyle = '#bdf567';
    ctx.lineWidth = 3;
    ctx.lineJoin = 'round';
    ctx.stroke(path);
    path.lineTo(w, h);
    path.lineTo(0, h);
    const ramp = ctx.createLinearGradient(0, 0, 0, h);
    ramp.addColorStop(0, '#bdf56750');
    ramp.addColorStop(1, '#bdf56704');
    ctx.fillStyle = ramp;
    ctx.fill(path);
  }
  function updateHUD(data) {
    const shown = data[19];
    $('drawn').textContent = fmt(shown) + ' drawn';
    ['near', 'middle', 'far'].forEach((id, i) => {
      $(id).textContent = fmt(data[20 + i]);
      const style = document.querySelectorAll('.bands i')[i].style;
      style.width = (100 * data[20 + i]) / (shown || 1) + '%';
      style.display = data[20 + i] ? 'block' : 'none';
    });
    if (frameTimes.length >= 2) {
      $('fps').textContent = fmt(1000 / avg(frameTimes));
      $('p95').textContent = p95(frameTimes).toFixed(1) + ' ms';
      drawGraph();
    }
    if (work.length > 0) $('samples').textContent = fmt(avg(work));
  }
  function frame(now) {
    if ($('guide').open || $('lab').open || document.hidden) {
      last = 0;
      requestAnimationFrame(frame);
      return;
    }
    if (pendingReset) reset();
    const elapsed = last ? now - last : 0;
    if (!paused && last && elapsed > 0) {
      frameTimes.push(elapsed);
      if (frameTimes.length > 120) frameTimes.shift();
    }
    last = now;
    // Bound catch-up after a slow frame. Never change simulation dt.
    if (!paused) lag = Math.min(12, lag + Math.min(250, elapsed) * 0.06 * Number($('speed').value));
    let steps = paused ? 0 : Math.floor(lag);
    if (steps || dirty) {
      const c = camera;
      const aim = () => {
        if (follow >= 0) {
          const p = new Float32Array(api.memory.buffer, api.position(follow), 2);
          c.x = p[0];
          c.z = p[1];
        }
        api.aim(c.x, c.y, c.z, c.a, c.e, c.d, canvas.width / canvas.height);
      };
      if (!steps) {
        aim();
        api.animate(adaptive, cull.checked);
      }
      while (steps-- > 0) {
        api.moveOne();
        lag--;
        aim();
        work.push(api.animate(adaptive, cull.checked));
        if (work.length > 60) work.shift();
      }
      const data = new Float32Array(api.memory.buffer, api.compose(tint.checked, follow), 25);
      if (data[24]) throw Error('Instance capacity reached. Reduce the crowd and reload.');
      render(data, tint.checked);
      if (dirty || now - hudLast > 250) {
        hudLast = now;
        updateHUD(data);
      }
      dirty = false;
    }
    requestAnimationFrame(frame);
  }
  function full() {
    if (document.fullscreenElement) document.exitFullscreen();
    else document.documentElement.requestFullscreen().catch(() => $('clean').click());
  }
  $('fullScreen').hidden = !document.fullscreenEnabled;
  $('fullScreen').onclick = full;
  document.onfullscreenchange = () => {
    $('fullScreen')
      .querySelector('use')
      .setAttribute('href', document.fullscreenElement ? '#exitFull' : '#full');
  };
  let hint;
  $('clean').onclick = () => {
    document.body.classList.toggle('minimal');
    $('clean').classList.add('hint');
    clearTimeout(hint);
    hint = setTimeout(() => $('clean').classList.remove('hint'), 2000);
    fit();
  };
  $('help').onclick = () => $('guide').showModal();
  for (const b of document.querySelectorAll('.close')) b.onclick = () => b.closest('dialog').close();
  for (const dialog of document.querySelectorAll('dialog')) {
    dialog.addEventListener('close', () => {
      last = 0;
      dirty = true;
      resetStats();
    });
    dialog.onclick = (e) => {
      if (e.target === dialog) {
        const r = dialog.getBoundingClientRect();
        if (e.clientX < r.left || e.clientX > r.right || e.clientY < r.top || e.clientY > r.bottom)
          dialog.close();
      }
    };
  }
  document.addEventListener('keydown', (e) => {
    if (
      e.metaKey ||
      e.ctrlKey ||
      e.altKey ||
      e.target.tagName === 'SELECT' ||
      $('guide').open ||
      $('lab').open
    )
      return;
    const links = {
      ' ': 'playback',
      a: adaptive ? 'base' : 'adaptive',
      r: 'restart',
      b: 'compare',
      1: 'plaza',
      2: 'street',
      3: 'aerial',
      c: 'tint',
      h: 'clean',
      f: 'fullScreen',
      '?': 'help',
      '=': 'plusBtn',
      '+': 'plusBtn',
      '-': 'minusBtn',
      home: 'home',
      escape: 'following',
    };
    const key = e.key.toLowerCase();
    if (key === ' ' && e.target.matches('input,button') && e.target.matches(':focus-visible')) return;
    if (links[key]) {
      e.preventDefault();
      if (!e.repeat) $(links[key]).click();
    }
  });
  document.addEventListener('visibilitychange', () => {
    last = 0;
    dirty = true;
  });
  bindBench(api, () => [population, cull.checked]);
  reset();
  updatePlayback();
  $('startup').hidden = true;
  requestAnimationFrame(frame);
}

function bindBench(api, config) {
  let job = 0,
    csv = '',
    filename = '';
  const dialog = $('lab'),
    bar = document.querySelector('progress');
  async function compare() {
    const ticket = ++job,
      [count, cull] = config();
    $('findings').hidden = true;
    $('progress').hidden = false;
    bar.value = 0;
    $('labInfo').textContent =
      fmt(count) +
      ' avatars · Frustum culling ' +
      (cull ? 'on' : 'off') +
      '. Both modes use the same six-second camera path after a 45-tick warm-up.';
    $('runningLab').textContent = 'Warming up…';
    if (!dialog.open) dialog.showModal();
    await sleepFrame();
    if (ticket !== job || !dialog.open) return;
    api.labStart(count);
    let totals = [0, 0],
      times = [0, 0],
      error = -1;
    let records = [
      'tick,avatars,culling,full_samples,adaptive_samples,full_ms,adaptive_ms,near_max_joint_delta_m',
    ];
    const cost = [0, 0],
      samples = [0, 0];
    for (let i = 0; i < 405; i++) {
      if (ticket !== job || !dialog.open) return;
      api.labNext();
      for (let pass = 0; pass < 2; pass++) {
        const method = (i + pass) % 2;
        const start = performance.now();
        samples[method] = api.labEval(method, cull);
        cost[method] = performance.now() - start;
      }
      if (i >= 45) {
        const e = api.labError();
        error = Math.max(error, e);
        for (let m = 0; m < 2; m++) {
          totals[m] += samples[m];
          times[m] += cost[m];
        }
        records.push(
          [i + 1, count, Number(cull), ...samples, ...cost.map((x) => x.toFixed(5)), e < 0 ? '' : e].join(
            ',',
          ),
        );
      }
      if (i % 18 === 17) {
        bar.value = i + 1;
        $('runningLab').textContent = i < 45 ? 'Warming up…' : 'Comparing tick ' + (i - 44) + ' of 360';
        await sleepFrame();
      }
    }
    if (!dialog.open || ticket !== job) return;
    const saved = 100 * (1 - totals[1] / totals[0]);
    $('highlight').textContent =
      totals[0] === 0
        ? 'No visible avatars'
        : Math.abs(saved).toFixed(1) + '% ' + (saved < 0 ? 'more' : 'fewer') + ' pose samples';
    $('benchRows').replaceChildren();
    function row(label, values) {
      const tr = document.createElement('tr');
      for (const v of [label, ...values]) {
        const cell = document.createElement('td');
        cell.textContent = v;
        tr.append(cell);
      }
      $('benchRows').append(tr);
    }
    row(
      'Pose samples',
      totals.map((x) => (x / 360).toFixed(1)),
    );
    row(
      'Mean CPU time',
      times.map((x) => (x > 0 ? (x / 360).toFixed(3) + ' ms' : 'Below resolution')),
    );
    $('deviation').textContent =
      error < 0
        ? 'No near-field joints on this camera path.'
        : 'The largest difference in nearby joint positions was ' +
          (error * 1000).toFixed(3) +
          ' mm in rig space.';
    csv = records.join('\n') + '\n';
    filename = 'Paseo-' + count + '-avatars.csv';
    $('progress').hidden = true;
    $('findings').hidden = false;
  }
  dialog.addEventListener('close', () => ++job);
  $('compare').onclick = $('again').onclick = compare;
  $('export').onclick = () => {
    const link = document.createElement('a');
    link.download = filename;
    link.href = URL.createObjectURL(new Blob([csv], { type: 'text/csv' }));
    link.click();
    setTimeout(() => URL.revokeObjectURL(link.href), 2000);
  };
}
function showFailure(reason) {
  $('startup').hidden = false;
  $('startup').textContent = String(reason.message || reason);
  console.error(reason);
}
window.addEventListener('error', (event) => showFailure(event.error || event.message));
openPlaza().catch(showFailure);
