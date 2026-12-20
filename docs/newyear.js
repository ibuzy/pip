/* The New Year's look of the pages (the panel, the emotions list): snow, a garland over the keychain's card, a hat on Pip.
   Decoration only: nothing of the pages' workings is touched. On by itself from 1 December to 31 January by the
   computer's own date; ?ny=1 shows it any day, ?ny=0 hides it. Removing the script tag takes it all away.
   The snow is one canvas over everything (pointer-events none): under the glass it would have every pane's blur redrawn
   each frame. Few flakes, ~30 frames a second, stopped while the tab is hidden; with reduced motion it lies still. */
(() => {
  const q = new URLSearchParams(location.search).get('ny');
  const m = new Date().getMonth() + 1;
  const season = m === 12 || m === 1; /* 1 December .. 31 January, by the computer's own date */
  if (q === '0' || (q !== '1' && !season)) return;
  const still = matchMedia('(prefers-reduced-motion: reduce)').matches;
  document.documentElement.classList.add('ny');

  const css = `
.ny-snow{position:fixed;inset:0;width:100%;height:100%;z-index:60;pointer-events:none}
.ny .hero{position:relative}
.ny-garland{position:absolute;left:22px;top:-1px;width:calc(100% - 44px);height:30px;pointer-events:none;z-index:2;overflow:visible}
.ny-garland path{fill:none;stroke:rgba(255,255,255,.34);stroke-width:1.3}
.ny-garland .b{transform-box:fill-box;transform-origin:50% 0;animation:ny-sway 4.8s ease-in-out infinite}
.ny-garland .b ellipse{opacity:.55;animation:ny-lit 3.6s ease-in-out infinite}
.ny-garland .b rect{fill:rgba(255,255,255,.35)}
@keyframes ny-lit{0%,100%{opacity:.5}50%{opacity:1}}
@keyframes ny-sway{0%,100%{transform:rotate(-4deg)}50%{transform:rotate(4deg)}}
.ny-hat{position:absolute;width:62%;left:44%;top:-30%;transform:rotate(18deg);pointer-events:none;z-index:3;
  filter:drop-shadow(0 6px 8px rgba(0,0,0,.45))}
.ny-hat-logo{width:30px;left:16px;top:-15px}
.ny .logo{position:relative;overflow:visible}
.ny-facewrap{position:relative;display:block;flex:none;align-self:center;line-height:0}
.ny-balls{position:absolute;left:0;top:0;width:100%;height:0;pointer-events:none;z-index:1}
.ny-ball{position:absolute;top:0;display:flex;flex-direction:column;align-items:center;transform-origin:50% 0;animation:ny-swing var(--t,6s) ease-in-out infinite;animation-delay:var(--d,0s)}
.ny-ball i{display:block;flex:none;width:1px;background:linear-gradient(rgba(255,255,255,0),rgba(255,255,255,.32))}
.ny-ball svg{display:block;filter:drop-shadow(0 10px 14px rgba(0,0,0,.5))}
@keyframes ny-swing{0%,100%{transform:rotate(-3deg)}50%{transform:rotate(3deg)}}
.ny-drift{display:block;width:100%;height:120px;margin-top:-30px;pointer-events:none;position:relative;z-index:-1;overflow-x:clip}
/* on a wide screen the picture is cut by its height: what stands over its top (the fir, the shovel) is drawn anyway,
   tucked under the panes above (z-index -1: over the page's light, under its content) */
.ny-drift svg{display:block;width:100%;height:100%;overflow:visible}
@media (max-width:700px){.ny-drift{height:120px}}
/* the phone's floating tab bar lies over the page's foot: the snow goes on under it, the fir and the shovel stay above it */
@media (max-width:1000px){.ny-drift{height:auto;margin-top:-92px;padding-bottom:calc(78px + env(safe-area-inset-bottom));background:linear-gradient(to top,#9aa5c8 calc(78px + env(safe-area-inset-bottom)),transparent 0)}
  .ny-drift svg{height:120px}}
@media (prefers-reduced-motion:reduce){.ny-garland .b,.ny-garland .b ellipse,.ny-ball{animation:none}}`;
  const st = document.createElement('style');
  st.textContent = css;
  document.head.appendChild(st);

  /* a soft red hat with a white brim and pom-pom: drawn, no picture to load */
  const HAT = `<svg viewBox="0 0 64 52" aria-hidden="true">
    <defs><linearGradient id="nyHat" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ff5d6c"/><stop offset="1" stop-color="#c7253a"/></linearGradient></defs>
    <path d="M8 40 C14 22 24 8 42 5 C50 4 56 9 58 16 C52 13 47 14 45 20 C43 27 48 34 52 40 Z" fill="url(#nyHat)"/>
    <path d="M14 21 C22 12 32 8 42 7" stroke="rgba(255,255,255,.28)" stroke-width="2.2" fill="none" stroke-linecap="round"/>
    <rect x="4" y="36" width="52" height="12" rx="6" fill="#f4f2ee"/>
    <circle cx="57" cy="18" r="6" fill="#f4f2ee"/></svg>`;
  const hat = (parent, cls) => {
    if (!parent || parent.querySelector('.ny-hat')) return;
    const h = document.createElement('div');
    h.className = 'ny-hat' + (cls ? ' ' + cls : '');
    h.innerHTML = HAT;
    parent.appendChild(h);
  };

  /* lights on a sagging wire along the top of the keychain's card */
  const garland = card => {
    if (!card || card.querySelector('.ny-garland')) return;
    const NS = 'http://www.w3.org/2000/svg', svg = document.createElementNS(NS, 'svg');
    svg.setAttribute('class', 'ny-garland');
    svg.setAttribute('aria-hidden', 'true');
    card.appendChild(svg);
    const inks = ['#ff8a8a', '#ffd27a', '#8fe3a8', '#8cc8ff', '#f4a6ff'];
    const draw = () => {
      const w = Math.round(svg.getBoundingClientRect().width);
      if (!w) return;
      svg.setAttribute('viewBox', `0 0 ${w} 30`);
      const n = Math.max(6, Math.round(w / 46)), loops = Math.max(2, Math.round(w / 260)), span = w / loops;
      const sag = x => 3 + 9 * Math.sin(Math.PI * ((x % span) / span)); /* each loop dips between its two hooks */
      let path = '';
      for (let x = 0; x <= w; x += 4) path += (x ? 'L' : 'M') + x + ' ' + sag(x).toFixed(1);
      let html = `<path d="${path}"/>`;
      for (let i = 0; i < n; i++) {
        const x = (i + 0.5) * w / n, y = sag(x), c = inks[i % inks.length];
        html += `<g class="b" style="animation-delay:${(-i * 0.37).toFixed(2)}s">
          <rect x="${(x - 2).toFixed(1)}" y="${(y - 1).toFixed(1)}" width="4" height="3" rx="1"/>
          <ellipse cx="${x.toFixed(1)}" cy="${(y + 6).toFixed(1)}" rx="3.4" ry="4.6" fill="${c}" style="animation-delay:${(-i * 0.71).toFixed(2)}s"/></g>`;
      }
      svg.innerHTML = html;
    };
    new ResizeObserver(draw).observe(svg);
    draw();
  };

  /* snow: one canvas, flakes falling and drifting, the nearer ones bigger, brighter and faster */
  const snow = () => {
    const cv = document.createElement('canvas');
    cv.className = 'ny-snow';
    cv.setAttribute('aria-hidden', 'true');
    document.body.appendChild(cv);
    const ctx = cv.getContext('2d');
    let w = 0, h = 0, dpr = 1, flakes = [];
    /* over a pane (a card, the tab bar, an emotion's card) a flake is a soft blur and faint, so it never stands in the
       way of what is read or pressed; between the panes it is a sharp little dot */
    const BLOCKS = '.card,.hero,.tabs,.mood,.bar,.applybar,#toast,dialog[open]';
    let panes = [], panesAt = -1e9;
    const soft = document.createElement('canvas');
    soft.width = soft.height = 32;
    { const g = soft.getContext('2d'), r = g.createRadialGradient(16, 16, 0, 16, 16, 16);
      r.addColorStop(0, 'rgba(255,255,255,1)'), r.addColorStop(.35, 'rgba(255,255,255,.55)'), r.addColorStop(1, 'rgba(255,255,255,0)');
      g.fillStyle = r, g.fillRect(0, 0, 32, 32); }
    const findPanes = () => {
      panes = [];
      for (const e of document.querySelectorAll(BLOCKS)) {
        const r = e.getBoundingClientRect();
        if (r.width && r.bottom > 0 && r.top < h) panes.push(r);
      }
    };
    const inPane = (x, y) => { for (const r of panes) if (x >= r.left && x <= r.right && y >= r.top && y <= r.bottom) return true; return false; };
    addEventListener('scroll', () => panesAt = -1e9, {passive: true});
    /* three kinds, by depth: far specks (small, slow, faint), near soft bokeh (big, blurred, quick) and now and then a
       real six-armed crystal turning slowly; the near ones drift with the wind more */
    const crystal = document.createElement('canvas');
    crystal.width = crystal.height = 48;
    { const g = crystal.getContext('2d');
      g.translate(24, 24), g.strokeStyle = '#fff', g.lineCap = 'round';
      for (let k = 0; k < 6; k++) {
        g.rotate(Math.PI / 3);
        g.lineWidth = 2.2, g.beginPath(), g.moveTo(0, 0), g.lineTo(0, -20), g.stroke();
        g.lineWidth = 1.6, g.beginPath();
        g.moveTo(0, -8), g.lineTo(-5, -13), g.moveTo(0, -8), g.lineTo(5, -13);
        g.moveTo(0, -14), g.lineTo(-3.5, -17.5), g.moveTo(0, -14), g.lineTo(3.5, -17.5), g.stroke();
      }
      g.fillStyle = '#fff', g.beginPath(), g.arc(0, 0, 2.6, 0, 6.283), g.fill(); }
    const make = top => {
      const z = Math.random(), k = Math.random();
      const kind = k < 0.07 ? 2 : z > 0.82 ? 1 : 0; /* 2 a crystal, 1 bokeh, 0 a speck */
      const r = kind === 2 ? 5 + Math.random() * 4 : kind === 1 ? 2.6 + Math.random() * 2.2 : 0.6 + z * 1.6;
      return {kind, x: Math.random() * w, y: top ? -20 : Math.random() * h, r, z,
              v: kind === 2 ? 22 + z * 18 : kind === 1 ? 46 + z * 24 : 14 + z * 30,
              a: kind === 2 ? 0.5 + z * 0.3 : kind === 1 ? 0.22 + z * 0.2 : 0.3 + z * 0.5,
              ph: Math.random() * 6.28, sw: 6 + Math.random() * (kind ? 26 : 14), rot: Math.random() * 6.28,
              spin: (Math.random() - 0.5) * 0.9};
    };
    let wind = 0, windT = Math.random() * 100;
    const fit = () => {
      dpr = Math.min(devicePixelRatio || 1, 1.5), panesAt = -1e9;
      w = innerWidth, h = innerHeight;
      cv.width = Math.round(w * dpr), cv.height = Math.round(h * dpr);
      const want = Math.round(Math.min(90, Math.max(28, w * h / 22000)));
      while (flakes.length < want) flakes.push(make(false));
      flakes.length = want;
    };
    const paint = () => {
      ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
      ctx.clearRect(0, 0, w, h);
      ctx.fillStyle = '#fff';
      const now = performance.now();
      if (now - panesAt > 400) findPanes(), panesAt = now; /* folded, opened, scrolled: the panes looked up again */
      for (const f of flakes) {
        const x = f.x + Math.sin(f.ph) * f.sw, over = inPane(x, f.y);
        if (over || f.kind === 1) { /* over a pane blurred and faint; a near bokeh flake always soft */
          const d = f.r * (over ? 4.5 : 3.4);
          ctx.globalAlpha = f.a * (over ? 0.36 : 1);
          ctx.drawImage(soft, x - d / 2, f.y - d / 2, d, d);
          continue;
        }
        ctx.globalAlpha = f.a;
        if (f.kind === 2) { /* a crystal, turning */
          const d = f.r * 2;
          ctx.save(), ctx.translate(x, f.y), ctx.rotate(f.rot), ctx.drawImage(crystal, -d / 2, -d / 2, d, d), ctx.restore();
          continue;
        }
        ctx.beginPath();
        ctx.arc(x, f.y, f.r, 0, 6.283);
        ctx.fill();
      }
    };
    fit();
    addEventListener('resize', fit);
    if (still) { paint(); return; }
    let last = 0, raf = 0;
    const step = t => {
      raf = requestAnimationFrame(step);
      if (t - last < 32) return; /* ~30 a second is plenty for snow */
      const dt = Math.min(0.1, (t - last) / 1000 || 0.03);
      last = t;
      windT += dt; /* the wind: slow gusts one way and the other */
      wind = 14 * Math.sin(windT * 0.13) + 7 * Math.sin(windT * 0.37 + 1.3);
      for (let i = 0; i < flakes.length; i++) {
        const f = flakes[i];
        f.y += f.v * dt, f.x += wind * (0.4 + f.z) * dt, f.ph += dt * (0.5 + f.r * 0.1), f.rot += f.spin * dt;
        if (f.y > h + 20) flakes[i] = make(true);
        else if (f.x < -40) f.x += w + 80; else if (f.x > w + 40) f.x -= w + 80;
      }
      paint();
    };
    const go = () => { cancelAnimationFrame(raf); if (!document.hidden) last = 0, raf = requestAnimationFrame(step); };
    document.addEventListener('visibilitychange', go);
    go();
  };

  /* glass baubles hanging from the top of the page in the margins beside the content (none where there is no room:
     they never lie over a pane), each on its own thread, swinging a little */
  const BALL = (c1, c2, band) => `<svg viewBox="0 0 40 50" width="${band ? 36 : 30}" aria-hidden="true">
    <defs><radialGradient id="g${c1.slice(1)}" cx=".35" cy=".35" r=".75"><stop offset="0" stop-color="#fff" stop-opacity=".85"/>
      <stop offset=".18" stop-color="${c1}"/><stop offset="1" stop-color="${c2}"/></radialGradient></defs>
    <rect x="15" y="0" width="10" height="7" rx="2" fill="#d9d2c4"/><rect x="15" y="5" width="10" height="2" fill="#a89f8f"/>
    <circle cx="20" cy="28" r="18" fill="url(#g${c1.slice(1)})"/>
    ${band ? `<path d="M3 26 Q20 33 37 26" stroke="rgba(255,255,255,.55)" stroke-width="2.2" fill="none"/>
      <path d="M4 31 Q20 38 36 31" stroke="rgba(255,255,255,.3)" stroke-width="1.2" fill="none"/>` : ''}
    <ellipse cx="13" cy="20" rx="4" ry="2.6" fill="#fff" opacity=".45" transform="rotate(-35 13 20)"/></svg>`;
  const balls = () => {
    if (document.querySelector('.ny-balls')) return;
    const box = document.createElement('div');
    box.className = 'ny-balls';
    box.setAttribute('aria-hidden', 'true');
    document.body.appendChild(box);
    const set = [ /* side, where across the margin (0..1), the thread, colours, a band, how long a swing */
      ['l', .34, 64, '#e8546a', '#7a1426', 0, 6.2], ['l', .74, 132, '#e9c46a', '#8a5a12', 1, 7.1],
      ['r', .3, 118, '#6fb6ff', '#173f7a', 1, 6.6], ['r', .7, 58, '#c98cff', '#4a1a7a', 0, 5.8]];
    const lay = () => {
      const ref = document.querySelector('.hero');
      const gap = ref ? ref.getBoundingClientRect().left : 0, w = document.documentElement.clientWidth;
      box.style.display = gap >= 64 ? '' : 'none';
      if (gap < 64) return;
      box.innerHTML = set.map(([side, at, len, c1, c2, band, t], i) => {
        const x = side === 'l' ? gap * at : w - gap * at;
        return `<div class="ny-ball" style="left:${Math.round(x - 18)}px;width:36px;--t:${t}s;--d:${-i * 1.3}s">
          <i style="height:${len}px"></i>${BALL(c1, c2, band)}</div>`;
      }).join('');
    };
    addEventListener('resize', lay);
    lay();
  };

  /* the very end of the page: snowdrifts, a little fir and a shovel stuck in the snow. One picture as wide as the page,
     cut at its sides (not stretched) on a narrow screen: the shovel and the fir stay near the middle, always in sight */
  /* the drifts' crests: gentle waves far past both sides, so the picture is always cut by its height and the fir and
     the shovel keep one size on any screen (by the width they grew huge on a wide one) */
  const crest = (y, a, k) => { let d = ''; for (let x = -1400; x <= 3000; x += 20)
    d += (d ? 'L' : 'M') + x + ' ' + (y + a * Math.sin(x / 260 + k) + a * 0.55 * Math.sin(x / 113 + 2 * k)).toFixed(1); return d; };
  const TOP1 = crest(46, 13, 0.6), TOP2 = crest(84, 9, 2.1);
  const DRIFT = `<svg viewBox="-1400 -40 4400 180" preserveAspectRatio="xMidYMax slice" aria-hidden="true">
    <defs>
      <linearGradient id="nyF" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#b9c4e6" stop-opacity=".55"/><stop offset="1" stop-color="#4a5478" stop-opacity=".35"/></linearGradient>
      <radialGradient id="nyN" cx=".5" cy="0" r="1.1"><stop offset="0" stop-color="#ffffff"/><stop offset=".3" stop-color="#eef2fb"/><stop offset=".75" stop-color="#c9d2ea"/><stop offset="1" stop-color="#9aa5c8"/></radialGradient>
      <radialGradient id="nyShade" cx=".5" cy="1" r=".9"><stop offset="0" stop-color="#7c86b0" stop-opacity=".45"/><stop offset="1" stop-color="#7c86b0" stop-opacity="0"/></radialGradient>
      <linearGradient id="nyBlade" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#6d7a96"/><stop offset=".35" stop-color="#e4e9f3"/><stop offset=".6" stop-color="#a9b4c8"/><stop offset="1" stop-color="#5c6780"/></linearGradient>
      <linearGradient id="nyWood" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#5e361d"/><stop offset=".45" stop-color="#b07a50"/><stop offset="1" stop-color="#5a321b"/></linearGradient>
      <linearGradient id="nyFir" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#3f7a5f"/><stop offset=".5" stop-color="#2c5c46"/><stop offset="1" stop-color="#1d3f30"/></linearGradient>
      <filter id="nySoft" x="-5%" y="-50%" width="110%" height="200%"><feGaussianBlur stdDeviation="2.4"/></filter>
      <filter id="nyDrop" x="-30%" y="-30%" width="160%" height="160%"><feDropShadow dx="0" dy="6" stdDeviation="6" flood-color="#000" flood-opacity=".45"/></filter>
    </defs>
    <path fill="url(#nyF)" d="${TOP1} V140 H-1400 Z"/>
    <path d="${TOP1}" fill="none" stroke="#fff" stroke-opacity=".35" stroke-width="3" filter="url(#nySoft)"/>
    <g transform="translate(700 -14)" filter="url(#nyDrop)">
      <path d="M24 0 L40 28 H31 L47 52 H36 L54 80 H-6 L12 52 H1 L17 28 H8 Z" fill="url(#nyFir)"/>
      <path d="M8 27 Q24 33 40 26 M1 51 Q24 58 47 50 M-6 79 Q24 86 54 79" stroke="#f6f8fd" stroke-width="3.2" fill="none" stroke-linecap="round" opacity=".9"/>
      <path d="M24 -9 L26.4 -3.4 L32 -2.8 L27.7 1 L29 6.6 L24 3.7 L19 6.6 L20.3 1 L16 -2.8 L21.6 -3.4 Z" fill="#ffd27a"/>
      <circle cx="18" cy="38" r="3.6" fill="#e8546a"/><circle cx="33" cy="44" r="3.2" fill="#6fb6ff"/>
      <circle cx="12" cy="66" r="3.6" fill="#e9c46a"/><circle cx="38" cy="70" r="3.6" fill="#c98cff"/><circle cx="25" cy="61" r="3" fill="#e8546a"/>
      <g fill="#fff" opacity=".6"><circle cx="17" cy="37" r="1.1"/><circle cx="32" cy="43" r="1"/><circle cx="11" cy="65" r="1.1"/><circle cx="37" cy="69" r="1.1"/></g>
      <rect x="21" y="78" width="7" height="12" rx="1.5" fill="#5a3a24"/>
    </g>
    <g transform="translate(946 -28) rotate(14)" filter="url(#nyDrop)">
      <path d="M-11 0 C-11 -1 -9 -12 0 -12 C9 -12 11 -1 11 0 Z" fill="none" stroke="#4a2c18" stroke-width="5.5" stroke-linejoin="round"/>
      <rect x="-4.5" y="0" width="9" height="64" rx="3.5" fill="url(#nyWood)"/>
      <path d="M-2 4 V58" stroke="rgba(255,255,255,.25)" stroke-width="1.5" stroke-linecap="round"/>
      <path d="M-5 60 H5 L7 71 H-7 Z" fill="#5c6678"/>
      <path d="M-20 70 H20 L22 120 Q0 131 -22 120 Z" fill="url(#nyBlade)"/>
      <path d="M-14 76 L-15 114" stroke="rgba(255,255,255,.55)" stroke-width="2.2" stroke-linecap="round"/>
      <path d="M-21 71 Q-6 62 4 69 Q14 62 21 71 Q8 78 -21 74 Z" fill="#fbfcff"/>
    </g>
    <ellipse cx="960" cy="78" rx="44" ry="9" fill="url(#nyShade)"/>
    <ellipse cx="724" cy="70" rx="46" ry="9" fill="url(#nyShade)"/>
    <path fill="url(#nyN)" d="${TOP2} V140 H-1400 Z"/>
    <path d="${TOP2}" fill="none" stroke="#fff" stroke-width="5" stroke-opacity=".9" filter="url(#nySoft)"/>
    <path d="${TOP2}" fill="none" stroke="#fff" stroke-width="1.4"/>
  </svg>`;
  const drift = () => {
    if (document.querySelector('.ny-drift')) return;
    const d = document.createElement('div');
    d.className = 'ny-drift';
    d.setAttribute('aria-hidden', 'true');
    d.innerHTML = DRIFT;
    document.body.appendChild(d);
  };

  const start = () => {
    drift();
    snow();
    balls();
    document.querySelectorAll('.hero').forEach(garland);
    document.querySelectorAll('.hero .screen').forEach(s => hat(s));
    /* the debug page's face clips what sticks out of it: the hat goes on a wrapper of the same size */
    document.querySelectorAll('.hero > .face').forEach(f => {
      const w = document.createElement('span');
      w.className = 'ny-facewrap';
      f.before(w), w.append(f), hat(w);
    });
    document.querySelectorAll('.logo').forEach(l => hat(l, 'ny-hat-logo'));
  };
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', start);
  else start();
})();
