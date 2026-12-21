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

  const phone = () => document.documentElement.clientWidth <= 700;

  const css = `
.ny-snow{position:fixed;inset:0;width:100%;height:100%;min-height:0;max-height:none;flex:none;margin:0;padding:0;border:0;border-radius:0;background:none;box-shadow:none;z-index:60;pointer-events:none}
.ny .hero{position:relative}
/* the garland: the wire and dim bulbs drawn once; the lit bulbs are two layers fading in turn (opacity only: the
   compositor does it, nothing is painted again) */
.ny-garland{position:absolute;left:22px;top:-1px;width:calc(100% - 44px);height:30px;pointer-events:none;z-index:2}
.ny-garland svg{position:absolute;inset:0;width:100%;height:100%;overflow:visible}
.ny-garland path{fill:none;stroke:rgba(255,255,255,.34);stroke-width:1.3}
.ny-garland rect{fill:rgba(255,255,255,.35)}
.ny-garland .lit{will-change:opacity;animation:ny-lit 3.2s ease-in-out infinite}
.ny-garland .lit.ny-lb{animation-delay:-1.6s} /* ny-la/ny-lb: a page's own .a/.b (the list's red dot of the bad ones) must not paint them */
@keyframes ny-lit{0%,100%{opacity:.15}50%{opacity:1}}
.ny-hat{position:absolute;width:62%;left:44%;top:-30%;transform:rotate(18deg);pointer-events:none;z-index:3;
  filter:drop-shadow(0 6px 8px rgba(0,0,0,.45))}
.ny-hat-logo{width:30px;left:16px;top:-15px}
.ny .logo{position:relative;overflow:visible}
.ny-facewrap{position:relative;display:block;flex:none;align-self:center;line-height:0}
.ny-balls{position:absolute;left:0;top:0;width:100%;height:0;pointer-events:none;z-index:1;overflow-x:clip} /* a bauble past the page's edge: no sideways scrollbar */
.ny-ball{position:absolute;top:0;display:flex;flex-direction:column;align-items:center;transform-origin:50% 0;will-change:transform;animation:ny-swing var(--t,6s) ease-in-out infinite;animation-delay:var(--d,0s)}
.ny-ball i{display:block;flex:none;width:1px;background:linear-gradient(rgba(255,255,255,0),rgba(255,255,255,.32))}
.ny-ball svg{display:block;filter:drop-shadow(0 10px 14px rgba(0,0,0,.5))}
@keyframes ny-swing{0%,100%{transform:rotate(-3deg)}50%{transform:rotate(3deg)}}
/* the page's foot: two drifts, and between them what stands in the snow (in the margins beside the content where there
   is room); it lies under the content (z-index -1), so what reaches behind a pane is hidden by it */
.ny-drift{--gh:70px;display:block;width:100%;pointer-events:none;position:relative;z-index:-1;overflow-x:clip;margin-top:-26px}
.ny-gr{position:relative;height:var(--gh)}
.ny-gr>svg{position:absolute;left:0;top:0;width:100%;height:100%;overflow:visible}
.ny-p{position:absolute;display:block;transform-origin:50% 100%}
.ny-p svg{display:block;width:100%;height:100%;overflow:visible}
/* the phone's floating tab bar lies over the page's foot: the snow goes on under it */
@media (max-width:1000px){.ny-drift{--gh:64px;margin-top:-84px;padding-bottom:calc(78px + env(safe-area-inset-bottom));background:linear-gradient(to top,#9aa5c8 calc(78px + env(safe-area-inset-bottom)),transparent 0)}}
@media (prefers-reduced-motion:reduce){.ny-garland .lit,.ny-ball{animation:none}.ny-garland .lit{opacity:.8}}`;
  const st = document.createElement('style');
  st.textContent = css;
  document.head.appendChild(st);

  /* a soft red hat with a white brim and pom-pom: drawn, no picture to load (its sheen kept inside the hat) */
  const HAT = `<svg viewBox="0 0 64 52" aria-hidden="true">
    <defs><linearGradient id="nyHat" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ff5d6c"/><stop offset="1" stop-color="#c7253a"/></linearGradient></defs>
    <path d="M8 40 C14 22 24 8 42 5 C50 4 56 9 58 16 C52 13 47 14 45 20 C43 27 48 34 52 40 Z" fill="url(#nyHat)"/>
    <path d="M18 31 C23 21 30 14 40 10.5" stroke="rgba(255,255,255,.26)" stroke-width="2.2" fill="none" stroke-linecap="round"/>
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
    const box = document.createElement('div');
    box.className = 'ny-garland';
    box.setAttribute('aria-hidden', 'true');
    card.appendChild(box);
    const inks = ['#ff8a8a', '#ffd27a', '#8fe3a8', '#8cc8ff', '#f4a6ff'];
    let drawn = 0;
    const draw = () => {
      const w = Math.round(box.getBoundingClientRect().width);
      if (!w || w === drawn) return;
      drawn = w;
      const n = Math.max(6, Math.round(w / 46)), loops = Math.max(2, Math.round(w / 260)), span = w / loops;
      const sag = x => 3 + 9 * Math.sin(Math.PI * ((x % span) / span)); /* each loop dips between its two hooks */
      let path = '';
      for (let x = 0; x <= w; x += 4) path += (x ? 'L' : 'M') + x + ' ' + sag(x).toFixed(1);
      let base = `<path d="${path}"/>`, lit = ['', ''];
      for (let i = 0; i < n; i++) {
        const x = (i + 0.5) * w / n, y = sag(x), c = inks[i % inks.length], cx = x.toFixed(1), cy = (y + 6).toFixed(1);
        base += `<rect x="${(x - 2).toFixed(1)}" y="${(y - 1).toFixed(1)}" width="4" height="3" rx="1"/>
          <ellipse cx="${cx}" cy="${cy}" rx="3.4" ry="4.6" fill="${c}" opacity=".38"/>`;
        lit[i & 1] += `<ellipse cx="${cx}" cy="${cy}" rx="9" ry="10" fill="${c}" opacity=".18"/>
          <ellipse cx="${cx}" cy="${cy}" rx="3.4" ry="4.6" fill="${c}"/>`;
      }
      const sv = (cls, inner) => `<svg${cls ? ` class="${cls}"` : ''} viewBox="0 0 ${w} 30">${inner}</svg>`;
      box.innerHTML = sv('', base) + sv('lit ny-la', lit[0]) + sv('lit ny-lb', lit[1]);
    };
    new ResizeObserver(draw).observe(box);
    draw();
  };

  /* snow: one canvas, flakes falling and drifting, the nearer ones bigger, brighter and faster */
  const snow = () => {
    const cv = document.createElement('canvas');
    cv.className = 'ny-snow';
    cv.setAttribute('aria-hidden', 'true');
    document.body.appendChild(cv);
    const ctx = cv.getContext('2d');
    let w = 0, h = 0, dpr = 1, flakes = [], small = false;
    /* over a pane (a card, a section of the guide, the tab bar, an emotion's card) a flake is soft and faint, so it
       never stands in the way of what is read or pressed; between the panes it is sharp */
    const BLOCKS = '.card,.hero,.dsec,.toc,.tabs,.nav,.mood,.bar,.applybar,.toast,#toast,.wnets,#linking .box,#tip,dialog[open]';
    let els = [], elsAt = -1e9, panes = [], panesAt = -1e9;
    const sprite = (size, fn) => { const c = document.createElement('canvas'); c.width = c.height = size; fn(c.getContext('2d')); return c; };
    const soft = sprite(32, g => { const r = g.createRadialGradient(16, 16, 0, 16, 16, 16);
      r.addColorStop(0, 'rgba(255,255,255,1)'), r.addColorStop(.35, 'rgba(255,255,255,.55)'), r.addColorStop(1, 'rgba(255,255,255,0)');
      g.fillStyle = r, g.fillRect(0, 0, 32, 32); });
    const findPanes = now => {
      if (now - elsAt > 2500) els = document.querySelectorAll(BLOCKS), elsAt = now; /* the list itself now and then */
      panes = [];
      for (const e of els) {
        const r = e.getBoundingClientRect();
        if (r.width && r.bottom > 0 && r.top < h) panes.push(r);
      }
    };
    const inPane = (x, y) => { for (const r of panes) if (x >= r.left && x <= r.right && y >= r.top && y <= r.bottom) return true; return false; };
    const again = () => { panesAt = -1e9; };
    addEventListener('scroll', again, {passive: true});
    addEventListener('click', () => { elsAt = panesAt = -1e9; }, {passive: true, capture: true});
    /* three kinds, by depth: far specks (small, slow, faint), near soft bokeh (big, blurred, quick) and now and then a
       real six-armed crystal turning slowly; the near ones drift with the wind more */
    const crystal = sprite(48, g => {
      g.translate(24, 24), g.strokeStyle = '#fff', g.lineCap = 'round';
      for (let k = 0; k < 6; k++) {
        g.rotate(Math.PI / 3);
        g.lineWidth = 2.2, g.beginPath(), g.moveTo(0, 0), g.lineTo(0, -20), g.stroke();
        g.lineWidth = 1.6, g.beginPath();
        g.moveTo(0, -8), g.lineTo(-5, -13), g.moveTo(0, -8), g.lineTo(5, -13);
        g.moveTo(0, -14), g.lineTo(-3.5, -17.5), g.moveTo(0, -14), g.lineTo(3.5, -17.5), g.stroke();
      }
      g.fillStyle = '#fff', g.beginPath(), g.arc(0, 0, 2.6, 0, 6.283), g.fill(); });
    /* the same crystal out of focus for over the panes: well blurred, its six arms still seen (the sprite is drawn ~3x
       smaller, so up to 8 px here is ~2.5 px on the screen); rings of copies, no canvas filter (Safari lacks it) */
    const hazy = sprite(64, g => {
      for (const [rad, n, a] of [[0, 1, .22], [2.5, 8, .09], [5, 12, .06], [8, 16, .04]])
        for (let i = 0; i < n; i++) {
          const t = (i + rad * .3) / n * 6.283;
          g.globalAlpha = a, g.drawImage(crystal, 8 + rad * Math.cos(t), 8 + rad * Math.sin(t));
        } });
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
      w = innerWidth, h = innerHeight, small = phone() || matchMedia('(pointer:coarse)').matches;
      dpr = Math.min(devicePixelRatio || 1, small ? 1.25 : 1.5), panesAt = -1e9;
      cv.width = Math.round(w * dpr), cv.height = Math.round(h * dpr);
      /* a phone gets fewer flakes and fewer frames: it is the one that heats up */
      const want = Math.round(small ? Math.min(36, Math.max(18, w * h / 16000)) : Math.min(90, Math.max(28, w * h / 22000)));
      while (flakes.length < want) flakes.push(make(false));
      flakes.length = want;
    };
    const paint = now => {
      ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
      ctx.clearRect(0, 0, w, h);
      ctx.fillStyle = '#fff';
      if (now - panesAt > 500) findPanes(now), panesAt = now; /* folded, opened, scrolled: the panes looked up again */
      for (const f of flakes) {
        const x = f.x + Math.sin(f.ph) * f.sw, over = panes.length && inPane(x, f.y);
        if (f.kind === 2) { /* a crystal, turning; over a pane a little out of focus and faint */
          const d = f.r * 2, img = over ? hazy : crystal, s = over ? d * 64 / 48 : d;
          ctx.globalAlpha = f.a * (over ? 0.6 : 1);
          ctx.setTransform(dpr, 0, 0, dpr, x * dpr, f.y * dpr), ctx.rotate(f.rot);
          ctx.drawImage(img, -s / 2, -s / 2, s, s);
          ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
          continue;
        }
        if (over || f.kind === 1) { /* a soft dot: a near bokeh flake always, any flake over a pane */
          const d = f.r * (over ? (f.kind === 1 ? 4.6 : 4.4) : 3.4);
          ctx.globalAlpha = f.a * (over ? 0.32 : 1);
          ctx.drawImage(soft, x - d / 2, f.y - d / 2, d, d);
          continue;
        }
        ctx.globalAlpha = f.a;
        ctx.beginPath();
        ctx.arc(x, f.y, f.r, 0, 6.283);
        ctx.fill();
      }
    };
    fit();
    addEventListener('resize', fit);
    if (still) { paint(performance.now()); return; }
    let last = 0, raf = 0;
    const step = t => {
      raf = requestAnimationFrame(step);
      if (t - last < (small ? 40 : 32)) return; /* ~30 a second is plenty for snow, ~24 on a phone */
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
      paint(t);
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
    let was = '';
    const lay = () => {
      const ref = document.querySelector('.hero');
      const gap = ref ? ref.getBoundingClientRect().left : 0, w = document.documentElement.clientWidth;
      if (was === gap + ',' + w) return;
      was = gap + ',' + w;
      box.style.display = gap >= 64 ? '' : 'none';
      if (gap < 64) { box.innerHTML = ''; return; }
      box.innerHTML = set.map(([side, at, len, c1, c2, band, t], i) => {
        const x = side === 'l' ? gap * at : w - gap * at;
        return `<div class="ny-ball" style="left:${Math.round(x - 18)}px;width:36px;--t:${t}s;--d:${-i * 1.3}s">
          <i style="height:${len}px"></i>${BALL(c1, c2, band)}</div>`;
      }).join('');
    };
    addEventListener('resize', lay);
    lay();
  };

  /* the very end of the page: two drifts, and set into the front one a few firs, an old fence, presents and a shovel.
     The drifts are wide pictures cut at their sides (never stretched). Plain shapes and gradients, no SVG filters:
     drawn once, nothing moves */
  const crestAt = (x, y, a, k) => y + a * Math.sin(x / 230 + k) + a * 0.5 * Math.sin(x / 97 + 2 * k);
  const FRONT = [46, 4.5, 2.1]; /* the front drift's crest: what stands is set into it */
  const crest = (y, a, k) => { let d = ''; for (let x = 0; x <= 8000; x += 25)
    d += (d ? 'L' : 'M') + x + ' ' + crestAt(x, y, a, k).toFixed(1); return d; };
  const GROUND = (back) => {
    const top = back ? crest(22, 7, 0.6) : crest(...FRONT);
    return `<svg viewBox="0 0 8000 100" preserveAspectRatio="xMidYMin slice" aria-hidden="true">
    <defs>${back
      ? `<linearGradient id="nyF" x1="0" y1="0" x2="0" y2="1"><stop offset=".1" stop-color="#b9c4e6" stop-opacity=".5"/><stop offset=".7" stop-color="#4a5478" stop-opacity=".3"/></linearGradient>`
      : `<linearGradient id="nyN" x1="0" y1="0" x2="0" y2="1"><stop offset=".38" stop-color="#ffffff"/><stop offset=".52" stop-color="#eef2fb"/><stop offset=".8" stop-color="#c9d2ea"/><stop offset="1" stop-color="#9aa5c8"/></linearGradient>`}</defs>
    <path fill="url(#${back ? 'nyF' : 'nyN'})" d="${top} V100 H0 Z"/>
    ${back ? `<path d="${top}" fill="none" stroke="#fff" stroke-opacity=".3" stroke-width="2.5" vector-effect="non-scaling-stroke"/>`
      : `<path d="${top}" fill="none" stroke="#fff" stroke-opacity=".45" stroke-width="5" vector-effect="non-scaling-stroke"/>
         <path d="${top}" fill="none" stroke="#fff" stroke-width="1.4" vector-effect="non-scaling-stroke"/>`}</svg>`;
  };
  const FIR = (balls) => `<svg viewBox="-8 -11 64 104" aria-hidden="true">
    <defs><linearGradient id="nyFir${balls ? 1 : 0}" x1="0" y1="0" x2="1" y2="0">${balls
      ? '<stop offset="0" stop-color="#3f7a5f"/><stop offset=".5" stop-color="#2c5c46"/><stop offset="1" stop-color="#1d3f30"/>'
      : '<stop offset="0" stop-color="#2f5a4a"/><stop offset=".5" stop-color="#22453a"/><stop offset="1" stop-color="#173229"/>'}</linearGradient></defs>
    <rect x="20.5" y="76" width="7" height="16" rx="1.5" fill="#4a3020"/>
    <path d="M24 0 L40 28 H31 L47 52 H36 L54 80 H-6 L12 52 H1 L17 28 H8 Z" fill="url(#nyFir${balls ? 1 : 0})"/>
    <path d="M8 27 Q24 33 40 26 M1 51 Q24 58 47 50 M-6 79 Q24 86 54 79" stroke="#f6f8fd" stroke-width="3.2" fill="none" stroke-linecap="round" opacity="${balls ? .9 : .75}"/>
    ${balls ? `<path d="M24 -9 L26.4 -3.4 L32 -2.8 L27.7 1 L29 6.6 L24 3.7 L19 6.6 L20.3 1 L16 -2.8 L21.6 -3.4 Z" fill="#ffd27a"/>
    <circle cx="18" cy="38" r="3.6" fill="#e8546a"/><circle cx="33" cy="44" r="3.2" fill="#6fb6ff"/>
    <circle cx="12" cy="66" r="3.6" fill="#e9c46a"/><circle cx="38" cy="70" r="3.6" fill="#c98cff"/><circle cx="25" cy="61" r="3" fill="#e8546a"/>
    <g fill="#fff" opacity=".6"><circle cx="17" cy="37" r="1.1"/><circle cx="32" cy="43" r="1"/><circle cx="11" cy="65" r="1.1"/><circle cx="37" cy="69" r="1.1"/></g>` : ''}</svg>`;
  const SHOVEL = `<svg viewBox="-52 -18 82 146" aria-hidden="true">
    <defs><linearGradient id="nyBlade" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#6d7a96"/><stop offset=".35" stop-color="#e4e9f3"/><stop offset=".6" stop-color="#a9b4c8"/><stop offset="1" stop-color="#5c6780"/></linearGradient>
      <linearGradient id="nyWood" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#5e361d"/><stop offset=".45" stop-color="#b07a50"/><stop offset="1" stop-color="#5a321b"/></linearGradient></defs>
    <g transform="rotate(14)">
      <path d="M-11 0 C-11 -1 -9 -12 0 -12 C9 -12 11 -1 11 0 Z" fill="none" stroke="#4a2c18" stroke-width="5.5" stroke-linejoin="round"/>
      <rect x="-4.5" y="0" width="9" height="64" rx="3.5" fill="url(#nyWood)"/>
      <path d="M-2 4 V58" stroke="rgba(255,255,255,.25)" stroke-width="1.5" stroke-linecap="round"/>
      <path d="M-5 60 H5 L7 71 H-7 Z" fill="#5c6678"/>
      <path d="M-20 70 H20 L22 120 Q0 131 -22 120 Z" fill="url(#nyBlade)"/>
      <path d="M-14 76 L-15 114" stroke="rgba(255,255,255,.55)" stroke-width="2.2" stroke-linecap="round"/>
      <path d="M-21 71 Q-6 62 4 69 Q14 62 21 71 Q8 78 -21 74 Z" fill="#fbfcff"/></g></svg>`;
  const GIFTS = `<svg viewBox="0 0 46 30" aria-hidden="true">
    <rect x="2" y="9" width="24" height="21" rx="2" fill="#c7253a"/><rect x="1" y="7" width="26" height="6" rx="1.5" fill="#e8546a"/>
    <rect x="12" y="7" width="4" height="23" fill="#ffd27a"/>
    <path d="M14 7 C9 0 4 3 7 6 Z M14 7 C19 0 24 3 21 6 Z" fill="#ffd27a"/>
    <rect x="28" y="15" width="16" height="15" rx="2" fill="#3b78c4"/><rect x="27" y="13" width="18" height="5" rx="1.5" fill="#6fb6ff"/>
    <rect x="34.5" y="13" width="3" height="17" fill="#f4f2ee"/>
    <path d="M36 13 C32 8 29 10 31 12.5 Z M36 13 C40 8 43 10 41 12.5 Z" fill="#f4f2ee"/></svg>`;
  /* the page's own dice for what is laid out: the same seed, the same picture (no jumping about on a reload) */
  const dice = seed => { let a = seed * 2654435761 >>> 0 || 1;
    return () => { a ^= a << 13, a >>>= 0, a ^= a >>> 17, a ^= a << 5, a >>>= 0; return a / 4294967296; }; };
  const FENCE = (n, rnd) => { /* an old fence: n pickets, each its own height and lean, the rails sagging, snow on the tops */
    const W = n * 18 + 6, f = v => v.toFixed(1);
    const y1 = 22 + rnd() * 4, y2 = 22 + rnd() * 4 - 2, z1 = 42 + rnd() * 3, z2 = 41 + rnd() * 3; /* the rails' ends */
    let p = '', caps = '';
    for (let i = 0; i < n; i++) {
      const x = 4 + i * 18 + (rnd() - .5) * 3, t = 1 + rnd() * 7, lean = (rnd() - .5) * (rnd() < .2 ? 22 : 9);
      const g = `transform="rotate(${f(lean)} ${f(x + 5.5)} 60)"`;
      p += `<path ${g} d="M${f(x)} ${f(t + 6)} L${f(x + 5.5)} ${f(t)} L${f(x + 11)} ${f(t + 6)} V64 H${f(x)} Z"/>`;
      caps += `<path ${g} d="M${f(x - 1)} ${f(t + 7)} Q${f(x + 5.5)} ${f(t - 3.5)} ${f(x + 12)} ${f(t + 7)} Q${f(x + 5.5)} ${f(t + 4)} ${f(x - 1)} ${f(t + 7)} Z"/>`;
    }
    const rail = (a, b, sag, th) => `<path d="M0 ${f(a)} Q${f(W / 2)} ${f((a + b) / 2 + sag)} ${W} ${f(b)}" stroke-width="${th}" fill="none" stroke-linecap="round"/>`;
    return `<svg viewBox="0 0 ${W} 60" aria-hidden="true">
    <defs><linearGradient id="nyFence" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#7a5638"/><stop offset="1" stop-color="#3e2a1d"/></linearGradient></defs>
    <g stroke="#5a3d28">${rail(y1, y2, 2.5, 5)}${rail(z1, z2, 2, 5)}</g>
    <g fill="url(#nyFence)">${p}</g>
    <g fill="#f4f6fc">${caps}</g><g stroke="#f4f6fc">${rail(y1 - 2.5, y2 - 2.5, 2.5, 2.4)}${rail(z1 - 2.5, z2 - 2.5, 2, 2.4)}</g></svg>`;
  };
  const drift = () => {
    if (document.querySelector('.ny-drift')) return;
    const d = document.createElement('div');
    d.className = 'ny-drift';
    d.setAttribute('aria-hidden', 'true');
    d.innerHTML = `<div class="ny-gr">${GROUND(true)}<div class="ny-props"></div>${GROUND(false)}</div>`;
    document.body.appendChild(d);
    const props = d.querySelector('.ny-props');
    let was = '';
    const lay = () => {
      const W = document.documentElement.clientWidth;
      let l = W, r = 0; /* the content's edges: the panel's main and side, the list's and the debug page's .wrap */
      for (const e of document.querySelectorAll('main,.side,.wrap')) {
        const b = e.getBoundingClientRect();
        if (b.width) l = Math.min(l, b.left), r = Math.max(r, b.right);
      }
      if (r <= l) l = 0, r = W;
      const L = Math.round(l), R = Math.round(W - r), key = [W, L, R].join();
      if (key === was) return;
      was = key;
      const out = [];
      /* a few things scattered over the whole drift as if left there: far apart and unevenly, each leaning its own way
         and set into the snow - never standing on air: under the whole of its width (and what its lean lifts) the front
         drift's crest is worked out, and its foot goes below the lowest point of it. Under the content only low ones
         (they stand below the last pane, whole), the tall ones only where a margin is wide enough. The bottom right
         corner is the way up's ("наверх", the page's or the browser's own). The same width gives the same yard */
      const small = W <= 700, rnd = dice(W), end = W - (small ? 66 : 84);
      const gh = parseFloat(getComputedStyle(d).getPropertyValue('--gh')) || 70, sc = Math.max(W / 8000, gh / 100);
      const crestPx = sx => crestAt(4000 + (sx - W / 2) / sc, ...FRONT) * sc; /* the crest under a point, px from the top */
      const LOW = () => [[GIFTS, 44, 29], [FIR(true), 30, 49], [FENCE(5, rnd), 58, 36], [SHOVEL, 22, 40], [GIFTS, 36, 24], [FIR(true), 26, 42]];
      const TALL = () => [[FIR(true), 60, 98], [SHOVEL, 44, 78], [FENCE(6, rnd), 89, 47]];
      const most = small ? 3 : Math.max(3, Math.min(6, Math.round(W / 280)));
      let x = 10 + rnd() * (small ? 30 : 90), li = Math.floor(rnd() * 6), ti = Math.floor(rnd() * 3), n = 0;
      while (n < most) {
        const k = small ? 0.8 + rnd() * 0.1 : 0.85 + rnd() * 0.2, tall = TALL()[ti % 3];
        const roomy = !small && (x + tall[1] * k <= L - 10 || x >= r + 10) && x + tall[1] * k <= end;
        const [svg, w0, h0] = roomy ? (ti++, tall) : LOW()[li++ % 6];
        const w = w0 * k, h = h0 * k;
        if (x + w > end) break;
        const lean = (rnd() - 0.5) * (svg === SHOVEL ? 12 : 7); /* the shovel already leans in its picture */
        let low = 0; /* the crest's lowest point under it */
        for (let i = 0; i <= 8; i++) low = Math.max(low, crestPx(x + w * i / 8));
        const lift = w / 2 * Math.abs(Math.sin(lean * Math.PI / 180)); /* a corner its lean raises */
        const sink = 3 + lift + rnd() * h * (svg === SHOVEL ? 0.12 : 0.18); /* some deeper than others */
        out.push(`<div class="ny-p" style="left:${Math.round(x)}px;width:${Math.round(w)}px;height:${Math.round(h)}px;bottom:${(gh - low - sink).toFixed(1)}px;transform:rotate(${lean.toFixed(1)}deg)">${svg}</div>`);
        n++;
        x += w + (small ? 60 + rnd() * 90 : 150 + rnd() * 260);
      }
      props.innerHTML = out.join('');
    };
    addEventListener('resize', lay);
    addEventListener('load', lay);
    lay();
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
