/* The body: a dark figure, and the same figure lit in the look's color inside the trained muscles only.
   Drawn once, then only its light changes, so nothing jumps when a screen is redrawn. */
(function () {
  'use strict';
  var A = window.WP.app, h = A.h, T = window.WP.train, BODY = window.BODY, uid = 0;
  var PICS = { front: ['img/front.webp', 'img/front-lit.webp'], back: ['img/back.webp', 'img/back-lit.webp'], 'front-big': ['img/front-big.webp', 'img/front-big-lit.webp'], 'back-big': ['img/back-big.webp', 'img/back-big-lit.webp'] };
  function figure(side, lit, big, label) { return h('div.fig', { key: 'fig-' + (big ? side : 'one'), 'data-own': 1, 'data-fig': side + (big ? '-big' : ''), 'data-lit': JSON.stringify(lit), role: 'img', 'aria-label': label }); }
  function light(el) {
    var kind = el.getAttribute('data-fig'), raw = el.getAttribute('data-lit'), side = kind.replace('-big', ''), big = kind !== side, lit = JSON.parse(raw), B = BODY[side], ox = side === 'back' ? 724 : 0, box = 'x="' + (36 + ox) + '" y="72" width="652" height="1298"', id, fresh = false;
    if (el._kind !== kind) {
      el._kind = kind; id = 'b' + (++uid) + '-'; fresh = true;
      el.innerHTML = '<svg viewBox="' + (36 + ox) + ' 72 652 1298" aria-hidden="true"><image href="' + PICS[kind][0] + '" ' + box + '/><g class="lit">' + Object.keys(B).filter(function (m) { return T.MUSCLES[m]; }).map(function (m) { return '<clipPath id="' + id + m + '"><path d="' + B[m] + '"/></clipPath><g class="m" data-m="' + m + '"><image href="' + PICS[kind][1] + '" ' + box + ' clip-path="url(#' + id + m + ')"/><path class="tint" d="' + B[m] + '"/></g>'; }).join('') + '</g>' + (big ? '<g class="hits">' + Object.keys(B).filter(function (m) { return T.MUSCLES[m]; }).map(function (m) { return '<path data-m="' + m + '" d="' + B[m] + '"><title>Add an exercise for ' + T.MUSCLES[m] + '</title></path>'; }).join('') + '</g>' : '') + '</svg>';
    }
    if (el._raw === raw && !fresh) return;
    el._raw = raw;
    Array.prototype.forEach.call(el.querySelectorAll('.m'), function (g) { var v = lit[g.getAttribute('data-m')] || 0; g.style.opacity = v; g.style.visibility = v ? '' : 'hidden'; });
  }
  A.figure = figure;
  A.lightUp = function (box) { Array.prototype.forEach.call(box.querySelectorAll('[data-fig]'), light); };
})();
