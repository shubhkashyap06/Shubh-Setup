/* Draws a QR code: text in, rows of black (1) and white (0) out. Up to 213 letters, medium error correction. Browser and Node. */
(function (root, factory) {
  if (typeof module === 'object' && module.exports) module.exports = factory();
  else (root.WP = root.WP || {}).qr = factory();
})(typeof self !== 'undefined' ? self : this, function () {
  'use strict';
  /* for each size: check bytes in a block, then the data bytes of every block */
  var SIZES = [[10, [16]], [16, [28]], [26, [44]], [18, [32, 32]], [24, [43, 43]], [16, [27, 27, 27, 27]], [18, [31, 31, 31, 31]], [22, [38, 38, 39, 39]], [22, [36, 36, 36, 37, 37]], [26, [43, 43, 43, 43, 44]]];
  var ALIGN = [[], [6, 18], [6, 22], [6, 26], [6, 30], [6, 34], [6, 22, 38], [6, 24, 42], [6, 26, 46], [6, 28, 50]];
  var EXP = [], LOG = []; (function () { for (var i = 0, x = 1; i < 255; i++) { EXP[i] = x; LOG[x] = i; x <<= 1; if (x > 255) x ^= 285; } })();
  function mul(a, b) { return a && b ? EXP[(LOG[a] + LOG[b]) % 255] : 0; }
  function checkBytes(data, n) {
    var g = [1], r = data.concat(new Array(n).fill(0)), i, j;
    for (i = 0; i < n; i++) { g.push(0); for (j = g.length - 1; j > 0; j--) g[j] ^= mul(g[j - 1], EXP[i]); }
    for (i = 0; i < data.length; i++) { var q = r[i]; if (q) for (j = 0; j <= n; j++) r[i + j] ^= mul(g[j], q); }
    return r.slice(data.length);
  }
  function rest(v, poly, bits) { for (var i = 31; i >= bits; i--) if (v >>> i & 1) v ^= poly << (i - bits); return v; }
  var MASKS = [function (r, c) { return (r + c) % 2; }, function (r) { return r % 2; }, function (r, c) { return c % 3; }, function (r, c) { return (r + c) % 3; }, function (r, c) { return ((r >> 1) + Math.floor(c / 3)) % 2; }, function (r, c) { return r * c % 2 + r * c % 3; }, function (r, c) { return (r * c % 2 + r * c % 3) % 2; }, function (r, c) { return ((r + c) % 2 + r * c % 3) % 2; }];

  return function (text) {
    var b = Array.from(new TextEncoder().encode(text)), v = 0, room, i, j, k;
    for (; v < 10; v++) { room = SIZES[v][1].reduce(function (a, x) { return a + x; }, 0); if (b.length + (v > 8 ? 3 : 2) <= room) break; }
    if (v === 10) return null;
    /* the bytes, with their number in front and filler behind */
    var bits = [], add = function (x, n) { while (n--) bits.push(x >> n & 1); }, data = [];
    add(4, 4); add(b.length, v > 8 ? 16 : 8); b.forEach(function (x) { add(x, 8); }); add(0, Math.min(4, room * 8 - bits.length)); while (bits.length % 8) bits.push(0);
    for (i = 0; i < bits.length; i += 8) data.push(parseInt(bits.slice(i, i + 8).join(''), 2)); for (i = 0; data.length < room; i++) data.push(i % 2 ? 17 : 236);
    var ec = SIZES[v][0], blocks = [], at = 0, all = []; SIZES[v][1].forEach(function (n) { var d = data.slice(at, at += n); blocks.push([d, checkBytes(d, ec)]); });
    for (i = 0; i < 50; i++) blocks.forEach(function (x) { if (i < x[0].length) all.push(x[0][i]); }); for (i = 0; i < ec; i++) blocks.forEach(function (x) { all.push(x[1][i]); });
    /* the fixed parts */
    var n = 21 + v * 4, m = [], fixed = []; for (i = 0; i < n; i++) { m.push(new Array(n).fill(0)); fixed.push(new Array(n).fill(0)); }
    function set(r, c, on) { if (r >= 0 && c >= 0 && r < n && c < n) { m[r][c] = on ? 1 : 0; fixed[r][c] = 1; } }
    function eye(r, c) { for (var y = -4; y < 5; y++) for (var x = -4; x < 5; x++) { var d = Math.max(Math.abs(x), Math.abs(y)); set(r + y, c + x, d < 4 && d !== 2); } }
    eye(3, 3); eye(3, n - 4); eye(n - 4, 3);
    ALIGN[v].forEach(function (r) { ALIGN[v].forEach(function (c) { if (fixed[r][c]) return; for (var y = -2; y < 3; y++) for (var x = -2; x < 3; x++) set(r + y, c + x, Math.max(Math.abs(x), Math.abs(y)) !== 1); }); });
    for (i = 8; i < n - 8; i++) { if (!fixed[6][i]) set(6, i, i % 2 === 0); if (!fixed[i][6]) set(i, 6, i % 2 === 0); }
    function facts(mask) { /* which mask and error level this is, twice */
      var f = (mask << 10 | rest(mask << 10, 0x537, 10)) ^ 0x5412, q;
      for (var i = 0; i < 15; i++) { q = f >> i & 1; if (i < 6) set(i, 8, q); else if (i < 8) set(i + 1, 8, q); else set(n - 15 + i, 8, q); if (i < 8) set(8, n - 1 - i, q); else if (i < 9) set(8, 7, q); else set(8, 14 - i, q); }
      set(n - 8, 8, 1);
    }
    facts(0);
    if (v > 5) { k = (v + 1) << 12 | rest((v + 1) << 12, 0x1f25, 12); for (i = 0; i < 18; i++) { set(Math.floor(i / 3), n - 11 + i % 3, k >> i & 1); set(n - 11 + i % 3, Math.floor(i / 3), k >> i & 1); } }
    /* the data runs up and down in pairs of columns, from the right */
    var bit = 0, up = true; for (var c = n - 1; c > 0; c -= 2) { if (c === 6) c--; for (i = 0; i < n; i++) { var r = up ? n - 1 - i : i; for (j = 0; j < 2; j++) if (!fixed[r][c - j]) { m[r][c - j] = bit < all.length * 8 ? all[bit >> 3] >> (7 - bit % 8) & 1 : 0; bit++; } } up = !up; }
    /* the mask that is easiest to read */
    var best = null, low = 1e9, plain = m.map(function (x) { return x.slice(); });
    for (k = 0; k < 8; k++) {
      m = plain.map(function (row, r) { return row.map(function (x, c) { return fixed[r][c] ? x : x ^ (MASKS[k](r, c) === 0 ? 1 : 0); }); }); facts(k);
      var bad = 0, dark = 0; for (var turn = 0; turn < 2; turn++) for (i = 0; i < n; i++) { var run = 0, was = -1, line = ''; for (j = 0; j < n; j++) { var x = turn ? m[j][i] : m[i][j]; line += x; if (x === was) { run++; if (run === 5) bad += 3; else if (run > 5) bad++; } else { was = x; run = 1; } if (!turn) { dark += x; if (i && j && x === m[i - 1][j] && x === m[i][j - 1] && x === m[i - 1][j - 1]) bad += 3; } } for (j = 0; j + 11 <= n; j++) { var p = line.slice(j, j + 11); if (p === '10111010000' || p === '00001011101') bad += 40; } }
      bad += Math.floor(Math.abs(dark * 20 / (n * n) - 10)) * 10; if (bad < low) { low = bad; best = m; }
    }
    return best;
  };
});
