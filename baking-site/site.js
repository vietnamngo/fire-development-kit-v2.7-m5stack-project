{
const S = window.SITE || {}, all = (q, r = document) => [...r.querySelectorAll(q)];

// ── Photos: swap a drawing for your photo ──
for (const img of all('img[data-pic]')) {
  const f = S.photos?.[img.dataset.pic];
  if (f) { img.src = 'images/' + f; img.classList.remove('fit'); }
}

// ── Videos: nothing loads from YouTube until someone presses play ──
for (const box of all('[data-video]')) {
  const v = (S.videos?.[box.dataset.video] || '').trim(), name = box.dataset.name;
  if (!v) continue;
  const id = v.match(/(?:youtu\.be\/|[?&]v=|\/embed\/|\/shorts\/|\/live\/)([\w-]{11})/)?.[1] || (/^[\w-]{11}$/.test(v) ? v : null);
  box.querySelector('.soon')?.remove();
  if (!id) {
    const el = document.createElement('video');
    Object.assign(el, { src: v, controls: true, playsInline: true, preload: 'metadata' });
    el.setAttribute('aria-label', name);
    box.append(el);
    continue;
  }
  const b = document.createElement('button');
  b.className = 'play'; b.type = 'button'; b.setAttribute('aria-label', 'Play video: ' + name);
  b.onclick = () => {
    const f = document.createElement('iframe');
    f.src = `https://www.youtube-nocookie.com/embed/${id}?autoplay=1&rel=0`;
    f.title = name; f.allow = 'autoplay; encrypted-media; picture-in-picture; fullscreen'; f.allowFullscreen = true;
    f.referrerPolicy = 'strict-origin-when-cross-origin';
    b.replaceWith(f); f.focus();
  };
  box.append(b);
}

// ── Ads ──
const ads = S.ads || {};
if (ads.client) {
  const s = document.createElement('script');
  s.async = true; s.crossOrigin = 'anonymous';
  s.src = 'https://pagead2.googlesyndication.com/pagead/js/adsbygoogle.js?client=' + encodeURIComponent(ads.client);
  document.head.append(s);
}
for (const box of all('[data-ad]')) {
  const slot = ads.slots?.[box.dataset.ad];
  if (ads.client && slot) {
    const i = document.createElement('ins');
    i.className = 'adsbygoogle'; i.style.display = 'block';
    Object.assign(i.dataset, { adClient: ads.client, adSlot: slot, adFormat: 'auto', fullWidthResponsive: 'true' });
    box.append('Advertisement', i);
    (window.adsbygoogle = window.adsbygoogle || []).push({});
  } else if (!ads.client && ads.showPlaceholders) {
    const d = document.createElement('div');
    d.className = 'box'; d.textContent = 'Your ad will appear here';
    box.append('Advertisement', d);
  }
}

// ── Contact address on the About page ──
const mail = document.getElementById('contact-email');
if (mail && S.contactEmail) {
  const a = document.createElement('a');
  a.href = 'mailto:' + S.contactEmail; a.textContent = S.contactEmail;
  mail.replaceChildren('Email ', a, '.');
}

// ── Ingredient amounts: batch size, and cups or grams ──
const list = document.querySelector('.list');
if (list) {
  const near = [[0, ''], [1 / 8, '⅛'], [1 / 4, '¼'], [1 / 3, '⅓'], [3 / 8, '⅜'], [1 / 2, '½'], [5 / 8, '⅝'], [2 / 3, '⅔'], [3 / 4, '¾'], [7 / 8, '⅞'], [1, '']];
  const frac = n => {
    const w = Math.floor(n), f = n - w;
    const best = near.reduce((a, b) => Math.abs(b[0] - f) < Math.abs(a[0] - f) ? b : a);
    return (best[0] === 1 ? w + 1 : w || '') + best[1];
  };
  const draw = () => {
    const x = +document.querySelector('[name=batch]:checked').value, metric = document.querySelector('[name=units]:checked').value === 'g';
    for (const el of all('[data-q]', list)) {
      const q = el.dataset.q * x, u = el.dataset.u;
      el.textContent = metric && el.dataset.g ? Math.round(el.dataset.g * x) + ' g'
        : frac(q) + (u ? ' ' + u + (u === 'cup' && q > 1 ? 's' : '') : '');
    }
    for (const el of all('[data-yield]')) el.textContent = el.dataset.yield * x;
    for (const el of all('[data-when]')) el.hidden = +el.dataset.when !== x;
  };
  all('.pick input').forEach(i => i.addEventListener('change', draw));
  draw();
}

// ── Print (hidden where the page sits inside another page) ──
for (const b of all('.print')) { b.hidden = window.self !== window.top; b.onclick = () => window.print(); }

// ── Baking timers ──
let audio;
const beep = () => {
  if (!audio) return;
  for (let i = 0; i < 6; i++) {
    const o = audio.createOscillator(), g = audio.createGain(), t = audio.currentTime + i * .45;
    o.frequency.value = 880; g.gain.setValueAtTime(.25, t); g.gain.exponentialRampToValueAtTime(.001, t + .35);
    o.connect(g).connect(audio.destination); o.start(t); o.stop(t + .4);
  }
};
for (const b of all('.timer')) {
  const label = b.textContent, say = document.createElement('span');
  say.setAttribute('role', 'status'); say.style.cssText = 'display:block;font-weight:800;margin-top:6px';
  b.after(say);
  let end = 0, tick;
  const stop = msg => { clearInterval(tick); end = 0; b.classList.remove('on'); b.textContent = label; say.textContent = msg; };
  b.onclick = () => {
    if (end) return stop('Timer stopped.');
    try { audio ??= new AudioContext(); audio.resume(); } catch {}
    end = Date.now() + b.dataset.min * 60000; b.classList.add('on'); say.textContent = 'Keep this page open to hear the beep.';
    const show = () => {
      const s = Math.ceil((end - Date.now()) / 1000);
      if (s <= 0) { beep(); return stop('Time is up. Check your baking.'); }
      b.textContent = `${Math.floor(s / 60)}:${String(s % 60).padStart(2, '0')} left, tap to stop`;
    };
    show(); tick = setInterval(show, 500);
  };
}
}
