// 3D-гирлянда из цветов и листьев, которая тянется через всю страницу.
// Путь — сплайн Катмулла — Рома в пространстве страницы (x поперёк, y вниз по странице, z в глубину).
// Звено i стоит на доле пути t = (i / N + offset) % 1; прокрутка двигает offset, поэтому гирлянда
// скользит по пути, будто её тянут. Каждое второе звено — лист, повёрнутый на 90° вокруг касательной.
// Рисуется на обычном canvas с перспективой и сортировкой по глубине — без сторонних библиотек.

const FOCAL = 900;          // «фокусное расстояние» перспективы
const SPACING = 44;         // расстояние между звеньями вдоль пути, px
const SAMPLES_PER_SEGMENT = 24;
const DEFAULT_COLORS = ['#f4a6c0', '#b8406f', '#f7c9a8', '#fff3f6', '#d98bb0'];
// «свет» разделов сверху вниз: тёплый белый, розовый, мятный — звенья подхватывают его оттенок
const LIGHTS = ['#fff8f0', '#ff9bbd', '#a8e3cd', '#ffd9a0'];

function hexToRgb(hex) {
  const n = parseInt(hex.slice(1), 16);
  return [(n >> 16) & 255, (n >> 8) & 255, n & 255];
}
function mix(a, b, k) {
  return [a[0] + (b[0] - a[0]) * k, a[1] + (b[1] - a[1]) * k, a[2] + (b[2] - a[2]) * k];
}
function css(c, alpha = 1) {
  return `rgba(${c[0] | 0},${c[1] | 0},${c[2] | 0},${alpha})`;
}

// точка сплайна Катмулла — Рома на отрезке между p1 и p2
function catmull(p0, p1, p2, p3, t) {
  const t2 = t * t, t3 = t2 * t;
  const f = (a, b, c, d) => 0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t2 + (3 * b - a - 3 * c + d) * t3);
  return [f(p0[0], p1[0], p2[0], p3[0]), f(p0[1], p1[1], p2[1], p3[1]), f(p0[2], p1[2], p2[2], p3[2])];
}

export function startGarland(canvas) {
  const ctx = canvas.getContext('2d');
  const still = matchMedia('(prefers-reduced-motion: reduce)').matches;
  let width = 0, height = 0, pageHeight = 0;
  let samples = [];      // точки пути с накопленной длиной: {p, len}
  let total = 0;         // длина пути
  let count = 0;         // число звеньев
  let palette = DEFAULT_COLORS.map(hexToRgb);
  const lights = LIGHTS.map(hexToRgb);

  function buildPath() {
    const dpr = Math.min(devicePixelRatio || 1, 2);
    width = innerWidth;
    height = innerHeight;
    canvas.width = Math.round(width * dpr);
    canvas.height = Math.round(height * dpr);
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    pageHeight = document.documentElement.scrollHeight;

    // опорные точки: змейка от края к краю, то ближе, то дальше от зрителя
    const points = [];
    const step = height * 0.55;
    const amp = Math.min(width * 0.46, 620);
    for (let y = -step, i = 0; y < pageHeight + step * 2; y += step, ++i) {
      const side = i % 2 ? 1 : -1;
      points.push([side * amp * (0.72 + 0.28 * Math.sin(i * 1.7)), y, 260 * Math.sin(i * 0.9) + 60]);
    }
    samples = [];
    total = 0;
    let prev = null;
    for (let i = 0; i < points.length - 1; ++i) {
      const p0 = points[Math.max(i - 1, 0)], p1 = points[i], p2 = points[i + 1], p3 = points[Math.min(i + 2, points.length - 1)];
      for (let k = 0; k < SAMPLES_PER_SEGMENT; ++k) {
        const p = catmull(p0, p1, p2, p3, k / SAMPLES_PER_SEGMENT);
        if (prev)
          total += Math.hypot(p[0] - prev[0], p[1] - prev[1], p[2] - prev[2]);
        samples.push({ p, len: total });
        prev = p;
      }
    }
    count = Math.max(1, Math.floor(total / SPACING));
  }

  // точка пути на расстоянии s от начала и направление пути в ней
  function at(s) {
    let lo = 0, hi = samples.length - 1;
    while (hi - lo > 1) {
      const mid = (lo + hi) >> 1;
      if (samples[mid].len < s) lo = mid; else hi = mid;
    }
    const a = samples[lo], b = samples[hi];
    const k = b.len > a.len ? (s - a.len) / (b.len - a.len) : 0;
    return {
      x: a.p[0] + (b.p[0] - a.p[0]) * k, y: a.p[1] + (b.p[1] - a.p[1]) * k, z: a.p[2] + (b.p[2] - a.p[2]) * k,
      angle: Math.atan2(b.p[1] - a.p[1], b.p[0] - a.p[0]),
    };
  }

  function project(p, scroll) {
    const scale = FOCAL / (FOCAL + p.z);
    return { x: width / 2 + p.x * scale, y: height / 2 + (p.y - scroll - height / 2) * scale, scale };
  }

  function drawFlower(x, y, size, turn, tilt, color, alpha) {
    ctx.save();
    ctx.translate(x, y);
    ctx.rotate(turn);
    ctx.scale(1, tilt);   // сжатие по одной оси — цветок как бы поворачивается вокруг гирлянды
    ctx.fillStyle = css(color, alpha);
    for (let k = 0; k < 5; ++k) {
      ctx.rotate(Math.PI * 2 / 5);
      ctx.beginPath();
      ctx.ellipse(0, -size * 0.52, size * 0.3, size * 0.52, 0, 0, Math.PI * 2);
      ctx.fill();
    }
    ctx.fillStyle = css(mix(color, [120, 40, 70], 0.55), alpha);
    ctx.beginPath();
    ctx.arc(0, 0, size * 0.2, 0, Math.PI * 2);
    ctx.fill();
    ctx.restore();
  }

  function drawLeaf(x, y, size, turn, tilt, alpha) {
    ctx.save();
    ctx.translate(x, y);
    ctx.rotate(turn);
    ctx.scale(tilt, 1);
    ctx.fillStyle = css([110, 160, 120], alpha);
    ctx.beginPath();
    ctx.moveTo(0, -size * 0.9);
    ctx.quadraticCurveTo(size * 0.55, 0, 0, size * 0.9);
    ctx.quadraticCurveTo(-size * 0.55, 0, 0, -size * 0.9);
    ctx.fill();
    ctx.restore();
  }

  function draw(time) {
    const scroll = scrollY;
    ctx.clearRect(0, 0, width, height);
    if (!total)
      return;
    // прокрутка тянет гирлянду вдоль пути чуть быстрее страницы
    const offset = (scroll * 0.35) % total;
    const idle = still ? 0 : time * 0.0004;
    const from = scroll - 200, to = scroll + height + 200;

    // стебель гирлянды
    ctx.beginPath();
    let started = false;
    for (const s of samples) {
      if (s.p[1] < from - 200 || s.p[1] > to + 200)
        continue;
      const q = project({ x: s.p[0], y: s.p[1], z: s.p[2] }, scroll);
      started ? ctx.lineTo(q.x, q.y) : ctx.moveTo(q.x, q.y);
      started = true;
    }
    ctx.strokeStyle = 'rgba(110,160,120,.55)';
    ctx.lineWidth = 2;
    ctx.stroke();

    const links = [];
    for (let i = 0; i < count; ++i) {
      const s = ((i / count) * total + offset) % total;
      const p = at(s);
      if (p.y < from || p.y > to)
        continue;
      links.push({ i, p });
    }
    links.sort((a, b) => b.p.z - a.p.z);   // дальние рисуются первыми
    for (const { i, p } of links) {
      const q = project(p, scroll);
      const alpha = Math.max(0.3, Math.min(1, q.scale * 0.95));
      // поворот вокруг касательной: у каждого звена свой, плюс медленное вращение
      const phase = i * 1.3 + scroll * 0.004 + idle;
      const size = 21 * q.scale;
      if (i % 2) {
        // каждое второе звено — лист, повёрнутый на 90° к соседним цветам
        drawLeaf(q.x, q.y, size * 0.9, p.angle + Math.PI / 2 + Math.sin(phase) * 0.5, 0.35 + 0.65 * Math.abs(Math.cos(phase)), alpha * 0.9);
      } else {
        // свет раздела: оттенок зависит от места на странице
        const band = Math.min(lights.length - 1.001, Math.max(0, (p.y / Math.max(pageHeight, 1)) * (lights.length - 1)));
        const light = mix(lights[band | 0], lights[(band | 0) + 1], band % 1);
        const color = mix(palette[(i >> 1) % palette.length], light, 0.28);
        drawFlower(q.x, q.y, size, p.angle + phase * 0.5, 0.45 + 0.55 * Math.abs(Math.cos(phase)), color, alpha);
      }
    }
  }

  let frame = 0;
  function loop(time) {
    draw(time);
    if (!still)
      frame = requestAnimationFrame(loop);
  }
  function redraw() {
    if (still)
      draw(0);
  }

  let rebuildTimer = 0;
  function rebuild() {
    clearTimeout(rebuildTimer);
    rebuildTimer = setTimeout(() => { buildPath(); redraw(); }, 80);
  }
  addEventListener('resize', rebuild);
  addEventListener('scroll', redraw, { passive: true });
  // страница растёт, когда приходит каталог, — путь перестраивается под новую высоту
  new ResizeObserver(() => {
    if (Math.abs(document.documentElement.scrollHeight - pageHeight) > 40)
      rebuild();
  }).observe(document.body);

  buildPath();
  frame = requestAnimationFrame(loop);

  return {
    // цвета цветов магазина — гирлянда собрана из тех же оттенков, что и букеты
    setColors(list) {
      const good = list.filter(c => /^#[0-9a-f]{6}$/i.test(c));
      if (good.length)
        palette = good.map(hexToRgb);
      redraw();
    },
    stop() { cancelAnimationFrame(frame); },
  };
}
