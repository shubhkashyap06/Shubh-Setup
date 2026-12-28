/* The slow sky: a few of the photo's own stars twinkle, and its green light drifts a little.
   Without a graphics chip, any change in the sky makes the browser blur every glass card again, so what counts is how often it changes:
   - the light is one small picture, redrawn ten times a second. It moves so slowly that a step cannot be seen. Stars change thirty times a second
   - on a computer that draws slowly, the light and the stars change together, five times a second
   - if that is still slow, the sky steps down to the light version phones get, and then to a still sky. Nothing jumps, nothing is said
   Star spots are made by tools/sky.py: left %, top %, size %, seconds, start, color of the sky behind when it goes faint. LIGHT is where the green light is: left, top, width, height. */
(function () {
  'use strict';
  var WIDE = [[80.058,30.798,0.85,6.58,-7.27,0],[98.972,57.454,0.3,5.36,-2.57,"#2e4253"],[70.754,12.119,0.68,3.43,-3.45,0],[87.157,1.562,0.3,4.92,-0.41,"#1c2b3f"],[90.202,20.058,0.595,3.4,-8.99,0],[55.748,52.184,0.595,5.94,-2.11,0],[75.638,46.134,0.3,5.03,-8.77,"#333e57"],[55.282,16.636,0.595,6.97,-7.6,0],[73.379,7.906,0.188,4.85,-4.44,"#212b40"],[95.992,42.68,0.51,6.04,-0.55,0],[61.443,41.347,0.51,5.53,-2.44,0],[43.368,48.396,0.225,6.89,-0.58,"#17a04c"],[55.73,34.873,0.425,6.05,-7.83,0],[75.421,69.396,0.225,4.15,-8.06,"#314e5b"],[83.103,5.035,0.425,6.86,-0.17,0],[51.697,3.78,0.425,6.17,-0.01,0],[67.348,40.86,0.188,5.31,-3.93,"#233947"],[64.945,27.907,0.425,4.05,-2.92,0],[83.022,20.375,0.188,6.59,-2.85,"#273648"],[91.748,11.543,0.425,3.83,-6.29,0],[59.197,45.44,0.425,5.08,-7.19,0],[87.866,45.868,0.225,4.19,-2.88,"#2c4255"],[71.3,32.503,0.425,6.56,-4.56,0],[81.21,11.534,0.15,5.33,-2.13,"#202b3d"],[66.952,47.062,0.425,3.26,-8.4,0],[78.248,23.162,0.425,3.56,-7.6,0],[77.243,51.559,0.188,4.75,-8.56,"#2f3f52"],[60.765,8.235,0.34,4.88,-8.43,0],[79.084,44.783,0.188,5.54,-2.16,"#363e52"],[73.925,55.399,0.425,6.31,-6.07,0],[63.466,58.294,0.425,6.07,-4.17,0],[85.192,58.672,0.225,4.13,-5.77,"#324553"],[90.381,63.736,0.425,3.65,-6.23,0],[37.104,43.935,0.188,5.87,-3.39,"#0d8447"]];
  var TALL = [[17.315,32.572,2.092,5.46,-3.09,0],[67.849,25.889,0.692,4.75,-3.37,"#1f2f3f"],[14.304,39.93,1.569,7.35,-5.69,0],[34.407,35.414,0.577,6.03,-2.97,"#0b713f"],[86.733,51.15,1.569,6.06,-1.11,0],[69.238,44.537,1.308,3.42,-7.65,0],[94.308,51.635,0.577,3.24,-8.81,"#263b47"],[73.247,0.54,1.308,6.67,-7.07,0],[24.517,36.036,0.692,3.4,-1.87,"#088c42"],[34.162,47.504,1.308,6.77,-3.89,0],[85.376,7.93,1.308,5.84,-1.1,0],[84.01,2.887,0.577,3.98,-4.48,"#162032"]];
  var LIGHT = { wide: [0.0,0.0,0.66,0.7121], tall: [0.0,0.174,1.0,0.642] };
  var WP = window.WP = window.WP || {}, sky = document.getElementById('sky'), small = window.matchMedia('(max-width: 760px)'), calm = window.matchMedia('(prefers-reduced-motion: reduce)');
  var FULL = 2, LITE = 1, STILL = 0, tier = FULL, quick = true, clock = 0, starClock = 0, beatAt = -1e9, last = 0, raf = 0, stars = [], lightAt = -1e9, dimFrom = 0;
  var cv = sky.querySelector('canvas'), cx = cv.getContext('2d'), mask = null, drift = null, ready = false, painted = false, box = null;

  /* the same soft start and stop as "ease-in-out" */
  var EASE = [0]; (function () { var i = 1, k, x; for (k = 0; k <= 400; k++) { var t = k / 400, u = 1 - t; x = 3 * u * u * t * .42 + 3 * u * t * t * .58 + t * t * t; while (i <= 50 && x >= i / 50) { EASE[i] = 3 * u * t * t + t * t * t; i++; } } EASE[50] = EASE[51] = 1; })();
  function ease(x) { var p = x * 50, i = p | 0; return EASE[i] + (EASE[i + 1] - EASE[i]) * (p - i); }
  var BEAT = [[0, 0], [.34, 0], [.5, .95], [.6, .35], [.72, .8], [1, 0]];
  function twinkle(p) { for (var i = 1; p > BEAT[i][0]; i++); var a = BEAT[i - 1], b = BEAT[i]; return a[1] === b[1] ? a[1] : a[1] + (b[1] - a[1]) * ease((p - a[0]) / (b[0] - a[0])); }

  /* ---- the light ---- */
  function picture(name, done) { var m = /url\(["']?(.*?)["']?\)/.exec(getComputedStyle(sky).getPropertyValue(name)), i = new Image(); if (!m) return i; i.onload = done; i.src = m[1]; return i; }
  function load() {
    var a, b; ready = false; box = small.matches ? LIGHT.tall : LIGHT.wide;
    function done() { if (a !== mask || !a.naturalWidth || !b.naturalWidth) return; ready = true; painted = false; cv.width = Math.round(a.naturalWidth * box[2]); cv.height = Math.round(a.naturalHeight * box[3]); light(clock); }
    cv.style.cssText = 'left:' + box[0] * 100 + '%;top:' + box[1] * 100 + '%;width:' + box[2] * 100 + '%;height:' + box[3] * 100 + '%';
    mask = a = picture('--light', done); drift = b = picture('--drift', done);
  }
  function lay(w, h, x, y, alpha) { var p = cx.createPattern(drift, 'repeat'); p.setTransform(new DOMMatrix([w / drift.naturalWidth, 0, 0, h / drift.naturalHeight, x, y])); cx.globalAlpha = alpha; cx.fillStyle = p; cx.fillRect(0, 0, cv.width, cv.height); }
  function drawLight(t) {
    var W = mask.naturalWidth, H = mask.naturalHeight, u = W * Math.min(1, window.innerWidth / (sky.offsetWidth || 1)), x = -box[0] * W, y = -box[1] * H, p = t / 46000 % 1, q = t / 74000 % 1;
    cx.globalCompositeOperation = 'copy'; 
    if (small.matches) lay(W, H / 2, x, y, 1);
    else { lay(u * .45, u * .45, x + u * .45 * p, y + u * .45 * p, .5); cx.globalCompositeOperation = 'source-over'; lay(u * .7, u * .7, x - u * .7 * q, y, .55); }
    cx.globalAlpha = 1; cx.globalCompositeOperation = 'destination-in'; cx.drawImage(mask, x, y);
  }
  function breathe(t) { var p = t / 9000 % 2; return ease(p > 1 ? 2 - p : p); }
  function light(t) {
    if (!ready) return;
    if (small.matches) { if (tier === STILL) return; if (!painted) { drawLight(t); painted = true; } cv.style.opacity = (.7 * breathe(t)).toFixed(3); }
    else if (tier === FULL) drawLight(t);
    else if (tier === LITE) cv.style.opacity = (1 - .6 * breathe(t - dimFrom)).toFixed(3);
  }

  /* ---- the stars ---- */
  function hang() {
    stars.forEach(function (s) { s.el.remove(); });
    stars = (small.matches ? TALL : WIDE).map(function (s, i) {
      var b = document.createElement('b'); b.style.cssText = 'left:' + s[0] + '%;top:' + s[1] + '%;width:' + s[2] + '%' + (s[5] ? ';--sky:' + s[5] : ''); if (s[5]) b.className = 'faint-star';
      sky.appendChild(b); return { el: b, d: s[3] * 1000, at: -s[4] * 1000, v: 0, rest: false, i: i };
    });
  }
  function shine(s, t) {
    var v = twinkle((t + s.at) / s.d % 1);
    /* a star only stops or starts while it is not shining, so nothing blinks off */
    if (v < .004) { v = 0; s.rest = tier === STILL || (tier === LITE && s.i >= 12); } else if (s.rest) v = 0;
    if (Math.abs(v - s.v) > .002 || (!v && s.v)) { s.v = v; s.el.style.opacity = v.toFixed(3); }
  }

  /* everything at one moment */
  function draw(t) { clock = starClock = lightAt = t; light(t); stars.forEach(function (s) { shine(s, t); }); }
  function step(now) {
    var dt = now - last, beat = tier === STILL ? 200 : quick ? 30 : tier === LITE ? 333 : 200; raf = requestAnimationFrame(step); last = now;
    watch(now, dt); dt = Math.min(dt, 250); clock += dt; starClock += tier === LITE && !quick ? dt / 2 : dt;   /* fewer steps, so a calmer twinkle */
    if (clock - beatAt < beat) return;
    beatAt = clock; if (tier !== STILL && clock - lightAt >= 95) { light(clock); lightAt = clock; }
    stars.forEach(function (s) { shine(s, starClock); });
    if (tier === STILL && stars.every(function (s) { return s.rest; })) { cancelAnimationFrame(raf); raf = 0; }
  }

  /* ---- slow computers ----
     Slow means: a third of the time goes into long waits between pictures, several stretches in a row and never because of one long wait.
     Nothing counts while the page opens or just after the tab comes back. A quick computer that was only busy for a moment goes back to smooth. */
  var from = 0, busy = 0, worst = 0, bad = 0, good = 0, returns = 0;
  function fresh(at) { from = at; busy = worst = bad = good = 0; }
  function watch(now, dt) {
    if (dt > 1000) { fresh(now + 1000); return; }
    if (now < from) return;
    if (dt > 45) { busy += dt; worst = Math.max(worst, dt); }
    if (now - from < 750) return;
    var all = busy / (now - from), often = (busy - worst) / (now - from); from = now; busy = worst = 0;
    bad = often > .33 ? bad + 1 : 0; good = all < .08 ? good + 1 : 0;
    if (quick) { if (bad > 1) { quick = false; fresh(now + 500); } }
    else if (good > 1 && returns < 3) { returns++; quick = true; }
    else if (bad > 3 && tier > STILL) { lower(tier - 1); fresh(now + 500); }
  }
  function lower(to) { tier = to; quick = false; returns = 3; if (to === LITE) dimFrom = clock; }

  function run() {
    var on = !document.hidden && !calm.matches && (tier !== STILL || stars.some(function (s) { return !s.rest; }));
    if (on && !raf) { last = performance.now(); fresh(last + 1500); raf = requestAnimationFrame(step); } else if (!on && raf) { cancelAnimationFrame(raf); raf = 0; }
  }
  function begin() { if (tier !== STILL) tier = small.matches ? LITE : FULL; cv.style.opacity = ''; hang(); load(); run(); }
  if (small.addEventListener) { small.addEventListener('change', begin); calm.addEventListener('change', run); }
  document.addEventListener('visibilitychange', run);
  begin();
  WP.sky = { tier: function () { return tier + (quick ? ' quick' : ''); }, lower: lower, at: function (t) { if (raf) cancelAnimationFrame(raf); raf = 1; stars.forEach(function (s) { s.rest = false; }); draw(t); } };
})();
