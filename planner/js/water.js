/* The water glass: a real tumbler drawn on a canvas, with a liquid surface that
   sways and settles when water is poured in. Still when nothing is moving. */
(function () {
  'use strict';
  /* the colors named at the top of styles.css */
  var tones = {};
  function tone(name, a) {
    var c = tones[name], v;
    if (!c) { v = getComputedStyle(document.documentElement).getPropertyValue('--' + name).trim().replace('#', ''); c = tones[name] = [0, 2, 4].map(function (i) { return parseInt(v.slice(i, i + 2), 16) || 0; }).join(','); }
    return 'rgba(' + c + ',' + a + ')';
  }
  var WP = window.WP = window.WP || {};
  var calm = window.matchMedia('(prefers-reduced-motion: reduce)');
  var N = 46, STEP = 1000 / 60, K = 0.018, SPREAD = 0.22, DAMP = 0.034;

  function create() {
    var c = document.createElement('canvas'), x = c.getContext('2d');
    c.className = 'water-canvas'; c.setAttribute('aria-hidden', 'true');
    var W = 0, H = 0, dpr = 1, g = null;
    var h = new Float32Array(N), v = new Float32Array(N);
    var level = 0, target = 0, raf = 0, last = 0, acc = 0, clock = 0;
    var pour = null, bubbles = [], glow = -1, spawn = 0;

    function measure() {
      var w = c.clientWidth, hh = c.clientHeight;
      if (!w || !hh) return false;
      dpr = Math.min(window.devicePixelRatio || 1, 2);
      if (w === W && hh === H && c.width === Math.round(w * dpr)) return true;
      W = w; H = hh; c.width = Math.round(W * dpr); c.height = Math.round(H * dpr);
      var a = W * 0.4, b = W * 0.305, top = H * 0.085, bot = H * 0.955;
      g = { cx: W / 2, a: a, b: b, top: top, bot: bot, wall: Math.max(1.5, W * 0.02), floor: bot - H * 0.07, ry: W * 0.034, rc: W * 0.09, s: W / 160 };
      g.full = top + (g.floor - top) * 0.11;
      return true;
    }
    function half(y) { return g.b + (g.a - g.b) * ((g.bot - y) / (g.bot - g.top)); }
    function inner(y) { return half(y) - g.wall; }
    function surfaceY(l) { return g.floor - Math.max(0, Math.min(1, l)) * (g.floor - g.full); }

    function cavity() {
      var t = g.top - g.ry, f = g.floor, wi = inner(f), r = g.rc * 0.72;
      x.beginPath();
      x.moveTo(g.cx - inner(t), t); x.lineTo(g.cx - inner(f - r), f - r);
      x.quadraticCurveTo(g.cx - wi, f + g.ry * 0.5, g.cx - wi + r, f + g.ry * 0.55);
      x.quadraticCurveTo(g.cx, f + g.ry * 0.95, g.cx + wi - r, f + g.ry * 0.55);
      x.quadraticCurveTo(g.cx + wi, f + g.ry * 0.5, g.cx + inner(f - r), f - r);
      x.lineTo(g.cx + inner(t), t); x.closePath();
    }
    function curve(pts, start) {
      var i, mx, my;
      if (start) x.moveTo(pts[0][0], pts[0][1]); else x.lineTo(pts[0][0], pts[0][1]);
      for (i = 1; i < pts.length - 1; i++) { mx = (pts[i][0] + pts[i + 1][0]) / 2; my = (pts[i][1] + pts[i + 1][1]) / 2; x.quadraticCurveTo(pts[i][0], pts[i][1], mx, my); }
      x.lineTo(pts[pts.length - 1][0], pts[pts.length - 1][1]);
    }

    function draw() {
      if (!g) return;
      var i, u, gr, ys = surfaceY(level), cx = g.cx;
      x.setTransform(dpr, 0, 0, dpr, 0, 0); x.clearRect(0, 0, W, H);
      x.lineCap = 'round'; x.lineJoin = 'round';

      /* back of the rim */
      x.beginPath(); x.ellipse(cx, g.top, g.a, g.ry, 0, Math.PI, Math.PI * 2);
      x.strokeStyle = 'rgba(255,255,255,.26)'; x.lineWidth = 1; x.stroke();

      /* stream of water while pouring */
      if (pour) {
        var p = Math.min(1, pour.t / 140), q = Math.max(0, 1 - Math.max(0, pour.t - pour.dur + 160) / 160), sw = W * 0.034 * q;
        var sx = pour.x, y0 = -4, y1 = y0 + (ys + 6 - y0) * p, wob = Math.sin(clock / 70) * W * 0.004;
        gr = x.createLinearGradient(sx - sw / 2, 0, sx + sw / 2, 0);
        gr.addColorStop(0, tone('w0', .8)); gr.addColorStop(0.3, tone('w1', .4)); gr.addColorStop(0.72, tone('w1', .36)); gr.addColorStop(1, tone('w0', .7));
        x.beginPath(); x.moveTo(sx - sw / 2, y0);
        x.quadraticCurveTo(sx - sw * 0.4 + wob, (y0 + y1) / 2, sx - sw * 0.27, y1);
        x.lineTo(sx + sw * 0.27, y1); x.quadraticCurveTo(sx + sw * 0.4 + wob, (y0 + y1) / 2, sx + sw / 2, y0);
        x.closePath(); x.fillStyle = gr; x.fill();
        if (q > 0.2) {
          x.beginPath(); x.moveTo(sx - sw * 0.2, y0); x.quadraticCurveTo(sx - sw * 0.16 + wob, (y0 + y1) / 2, sx - sw * 0.1, y1);
          x.strokeStyle = 'rgba(255,255,255,' + (0.5 * q) + ')'; x.lineWidth = Math.max(0.8, sw * 0.12); x.stroke();
        }
      }

      /* the liquid */
      if (level > 0.003) {
        var lw = inner(ys) + 3, front = [], back = [], bow, off;
        for (i = 0; i < N; i++) {
          u = i / (N - 1); bow = Math.sin(Math.PI * u) * g.ry * (lw / g.a); off = h[i] * g.s + Math.pow(Math.abs(u - 0.5) * 2, 7) * g.s * 2.4;
          front.push([cx - lw + 2 * lw * u, ys + bow * 0.9 - off]);
          back.push([cx - lw + 2 * lw * u, ys - bow * 0.9 - off * 0.45]);
        }
        x.save(); cavity(); x.clip();
        x.beginPath(); curve(front, true); x.lineTo(cx + lw, g.bot); x.lineTo(cx - lw, g.bot); x.closePath();
        gr = x.createLinearGradient(0, ys, 0, g.floor + g.ry);
        gr.addColorStop(0, tone('w1', .86)); gr.addColorStop(0.5, tone('w1', .62)); gr.addColorStop(1, tone('w2', .9));
        x.fillStyle = gr; x.fill();
        gr = x.createLinearGradient(cx - lw, 0, cx + lw, 0);
        gr.addColorStop(0, 'rgba(255,255,255,.22)'); gr.addColorStop(0.2, 'rgba(255,255,255,0)'); gr.addColorStop(0.7, 'rgba(6,18,40,0)'); gr.addColorStop(1, 'rgba(6,18,40,.26)');
        x.fillStyle = gr; x.fill();
        gr = x.createLinearGradient(0, ys, 0, ys + H * 0.11);
        gr.addColorStop(0, 'rgba(255,255,255,.2)'); gr.addColorStop(1, 'rgba(255,255,255,0)');
        x.fillStyle = gr; x.fill();
        if (glow >= 0) {
          var e = Math.sin(Math.PI * glow), rad = H * (0.25 + glow * 0.9);
          gr = x.createRadialGradient(cx, g.floor, 0, cx, g.floor, rad);
          gr.addColorStop(0, tone('ac', 0.6 * e)); gr.addColorStop(0.7, tone('ac', 0.28 * e)); gr.addColorStop(1, tone('ac', 0));
          x.globalCompositeOperation = 'lighter'; x.fillStyle = gr; x.fill(); x.globalCompositeOperation = 'source-over';
        }
        /* bubbles */
        for (i = 0; i < bubbles.length; i++) {
          var bb = bubbles[i];
          x.beginPath(); x.arc(bb.x, bb.y, bb.r, 0, 6.3);
          x.fillStyle = 'rgba(255,255,255,' + (0.1 * bb.a) + ')'; x.fill();
          x.strokeStyle = 'rgba(255,255,255,' + (0.5 * bb.a) + ')'; x.lineWidth = 0.8; x.stroke();
        }
        /* the top of the water, seen slightly from above */
        x.beginPath(); curve(front, true); curve(back.slice().reverse(), false); x.closePath();
        gr = x.createLinearGradient(cx - lw, 0, cx + lw, 0);
        gr.addColorStop(0, tone('w0', .95)); gr.addColorStop(0.55, tone('w0', .6)); gr.addColorStop(1, tone('w0', .75));
        x.fillStyle = gr; x.fill();
        x.beginPath(); curve(back, true); x.strokeStyle = 'rgba(255,255,255,.3)'; x.lineWidth = 0.8; x.stroke();
        if (pour && pour.t > 140 && pour.t < pour.dur - 100) {
          for (i = 0; i < 2; i++) {
            var ph = ((clock + i * 170) % 340) / 340;
            x.beginPath(); x.ellipse(pour.x, ys - h[Math.round(N / 2)] * g.s * 0.5, W * (0.02 + ph * 0.085), g.ry * (0.12 + ph * 0.42), 0, 0, 6.3);
            x.strokeStyle = 'rgba(255,255,255,' + (0.55 * (1 - ph)) + ')'; x.lineWidth = 1; x.stroke();
          }
        }
        x.beginPath(); curve(front, true); x.strokeStyle = glow >= 0 ? tone('ac', .95) : 'rgba(255,255,255,.82)'; x.lineWidth = 1.3; x.stroke();
        x.restore();
      }

      /* the glass itself */
      var ti = g.top, bo = g.bot, r = g.rc;
      x.beginPath(); x.moveTo(cx - g.a, ti); x.lineTo(cx - half(bo - r), bo - r);
      x.quadraticCurveTo(cx - g.b, bo + g.ry * 0.3, cx - g.b + r, bo + g.ry * 0.38);
      x.quadraticCurveTo(cx, bo + g.ry * 0.8, cx + g.b - r, bo + g.ry * 0.38);
      x.quadraticCurveTo(cx + g.b, bo + g.ry * 0.3, cx + half(bo - r), bo - r);
      x.lineTo(cx + g.a, ti);
      gr = x.createLinearGradient(cx - g.a, 0, cx + g.a, 0);
      gr.addColorStop(0, 'rgba(255,255,255,.7)'); gr.addColorStop(0.5, 'rgba(255,255,255,.2)'); gr.addColorStop(1, 'rgba(255,255,255,.46)');
      x.strokeStyle = gr; x.lineWidth = 1.5; x.stroke();
      /* thick base */
      var wi = inner(g.floor);
      x.beginPath(); x.moveTo(cx - wi, g.floor - r * 0.3);
      x.quadraticCurveTo(cx - wi, g.floor + g.ry * 0.5, cx - wi + r * 0.7, g.floor + g.ry * 0.55);
      x.quadraticCurveTo(cx, g.floor + g.ry * 0.95, cx + wi - r * 0.7, g.floor + g.ry * 0.55);
      x.quadraticCurveTo(cx + wi, g.floor + g.ry * 0.5, cx + wi, g.floor - r * 0.3);
      x.strokeStyle = 'rgba(255,255,255,.34)'; x.lineWidth = 1; x.stroke();
      x.lineTo(cx + half(bo - r), bo - r); x.quadraticCurveTo(cx + g.b, bo + g.ry * 0.3, cx + g.b - r, bo + g.ry * 0.38);
      x.quadraticCurveTo(cx, bo + g.ry * 0.8, cx - g.b + r, bo + g.ry * 0.38); x.quadraticCurveTo(cx - g.b, bo + g.ry * 0.3, cx - half(bo - r), bo - r);
      x.closePath();
      gr = x.createLinearGradient(0, g.floor, 0, bo + g.ry);
      gr.addColorStop(0, 'rgba(255,255,255,.05)'); gr.addColorStop(1, 'rgba(255,255,255,.2)');
      x.fillStyle = gr; x.fill();
      /* long reflections on the sides */
      function streak(side, inset, width, y0, y1, alpha) {
        var xa = cx + side * (half(y0) - inset), xb = cx + side * (half(y1) - inset);
        gr = x.createLinearGradient(0, y0, 0, y1);
        gr.addColorStop(0, 'rgba(255,255,255,0)'); gr.addColorStop(0.25, 'rgba(255,255,255,' + alpha + ')'); gr.addColorStop(0.8, 'rgba(255,255,255,' + alpha * 0.6 + ')'); gr.addColorStop(1, 'rgba(255,255,255,0)');
        x.beginPath(); x.moveTo(xa, y0); x.lineTo(xb, y1); x.strokeStyle = gr; x.lineWidth = width; x.stroke();
      }
      streak(-1, W * 0.065, W * 0.03, ti + H * 0.07, g.floor - H * 0.1, 0.3);
      streak(-1, W * 0.115, W * 0.01, ti + H * 0.12, g.floor - H * 0.2, 0.2);
      streak(1, W * 0.05, W * 0.012, ti + H * 0.1, g.floor - H * 0.16, 0.2);
      /* quarter marks on the right wall; the top one is the daily target */
      for (i = 1; i <= 4; i++) {
        var ty = surfaceY(i / 4), tx = cx + inner(ty) - W * 0.012;
        x.beginPath(); x.moveTo(tx, ty); x.lineTo(tx - W * (i === 4 ? 0.085 : 0.045), ty);
        x.strokeStyle = 'rgba(255,255,255,' + (i === 4 ? 0.5 : 0.24) + ')'; x.lineWidth = 1; x.stroke();
      }
      /* front of the rim */
      x.beginPath(); x.ellipse(cx, ti, g.a, g.ry, 0, 0, Math.PI);
      x.strokeStyle = glow >= 0 ? tone('ac', 0.62 + 0.3 * Math.sin(Math.PI * glow)) : 'rgba(255,255,255,.62)'; x.lineWidth = 1.4; x.stroke();
    }

    function step() {
      var i, l, r, mean = 0, ys;
      clock += STEP;
      level += (target - level) * 0.07;
      if (pour) {
        pour.t += STEP;
        var idx = Math.round(((pour.x - (g.cx - inner(surfaceY(level)))) / (2 * inner(surfaceY(level)))) * (N - 1));
        if (pour.t < pour.dur - 120) {
          for (i = Math.max(0, idx - 4); i <= Math.min(N - 1, idx + 4); i++) v[i] += (-0.5 * Math.exp(-Math.pow(i - idx, 2) / 3) + (Math.random() - 0.5) * 0.3);
          spawn += STEP;
          if (spawn > 46 && bubbles.length < 26 && level > 0.02) {
            spawn = 0; ys = surfaceY(level);
            bubbles.push({ x: pour.x + (Math.random() - 0.5) * W * 0.09, y: ys + 6 + Math.random() * Math.min(H * 0.16, g.floor - ys - 6), r: (0.9 + Math.random() * 2.2) * g.s, vy: 0.25 + Math.random() * 0.5, ph: Math.random() * 6, a: 1 });
          }
        }
        if (pour.t >= pour.dur) pour = null;
      }
      for (i = 0; i < N; i++) {
        l = h[i > 0 ? i - 1 : i]; r = h[i < N - 1 ? i + 1 : i];
        v[i] += -K * h[i] + SPREAD * (l + r - 2 * h[i]) - DAMP * v[i];
      }
      for (i = 0; i < N; i++) { h[i] += v[i]; mean += h[i]; }
      mean /= N;
      for (i = 0; i < N; i++) { h[i] -= mean * 0.2; if (h[i] > 14) h[i] = 14; else if (h[i] < -14) h[i] = -14; }
      ys = surfaceY(level);
      for (i = bubbles.length - 1; i >= 0; i--) {
        var b = bubbles[i];
        b.y -= b.vy * g.s; b.x += Math.sin(clock / 160 + b.ph) * 0.18;
        if (b.y - b.r < ys + 3) b.a -= 0.2;
        if (b.a <= 0) bubbles.splice(i, 1);
      }
      if (glow >= 0) { glow += STEP / 1900; if (glow >= 1) glow = -1; }
    }
    function settled() {
      if (pour || bubbles.length || glow >= 0 || Math.abs(target - level) > 0.0006) return false;
      for (var i = 0; i < N; i++) if (Math.abs(h[i]) > 0.06 || Math.abs(v[i]) > 0.012) return false;
      return true;
    }
    function rest() { level = target; pour = null; bubbles = []; glow = -1; for (var i = 0; i < N; i++) { h[i] = 0; v[i] = 0; } }
    function frame(t) {
      raf = 0;
      if (!measure()) return;
      acc += Math.min(60, t - (last || t)); last = t;
      while (acc >= STEP) { step(); acc -= STEP; }
      if (settled()) { rest(); draw(); last = 0; acc = 0; return; }
      draw();
      raf = requestAnimationFrame(frame);
    }
    function kick() {
      if (!measure()) return;
      if (calm.matches) { rest(); draw(); return; }
      if (!raf && !document.hidden) { last = 0; raf = requestAnimationFrame(frame); }
    }
    document.addEventListener('visibilitychange', function () {
      if (document.hidden) { cancelAnimationFrame(raf); raf = 0; }
      else if (!settled()) kick(); else if (measure()) draw();
    });
    if (window.ResizeObserver) new ResizeObserver(function () { if (measure()) { if (raf) return; draw(); } }).observe(c);

    return {
      el: c,
      /* frac: 0 to 1 of the daily target. how: 'pour', 'drain' or 'still' */
      set: function (frac, how) {
        frac = Math.max(0, Math.min(1, frac || 0));
        var delta = frac - target, i;
        target = frac;
        if (!measure()) { level = target; return; }
        if (how === 'still' || calm.matches) { rest(); draw(); return; }
        var dir = Math.random() < 0.5 ? -1 : 1;
        if (how === 'pour') {
          pour = { t: 0, dur: 620 + Math.min(700, Math.abs(delta) * 2600), x: g.cx + W * 0.07 * dir };
          for (i = 0; i < N; i++) v[i] += 1.15 * (i / (N - 1) - 0.5) * 2 * dir;
        } else if (delta) {
          for (i = 0; i < N; i++) v[i] += 0.8 * (i / (N - 1) - 0.5) * 2 * dir;
        }
        kick();
      },
      celebrate: function () { if (calm.matches) return; glow = 0; kick(); },
      moving: function () { return !!raf; },
      redraw: function () { if (measure() && !raf) draw(); }
    };
  }

  WP.water = { create: create };
})();
