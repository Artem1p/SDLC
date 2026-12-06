// Сайт магазина FlowerBox: витрина, карточка букета, корзина, заказ и его статус.
// Каталог, цены и интервалы доставки приходят с сервера магазина; цены сайт не считает сам —
// сумму корзины возвращает /api/quote, поэтому она всегда совпадает с той, что примет сервер.
import { startGarland } from '/garland.js';

const $ = id => document.getElementById(id);
const STATUS = ['Принят', 'Собран', 'В пути', 'Вручён', 'Отменён'];
const CANCELLED = 4;
const CATEGORIES = [['rose', 'Розы'], ['peony', 'Пионы'], ['tulip', 'Тюльпаны'], ['gerbera', 'Герберы'], ['mix', 'Миксы'], ['box', 'В коробке'], ['basket', 'В корзине']];
const TAGS = { hit: 'Хит', new: 'Новинка', sale: 'Скидка' };
const PAYMENTS = ['Картой при получении', 'Наличными при получении'];
const MAX_QUANTITY = 20;

// ---------- маленькие помощники ----------

// h('div', { class: 'x', onclick: fn }, 'текст', child) — элемент без innerHTML: названия букетов не станут разметкой
function h(tag, attrs = {}, ...kids) {
  const el = document.createElement(tag);
  for (const [k, v] of Object.entries(attrs)) {
    if (v === false || v == null) continue;
    if (k.startsWith('on')) el.addEventListener(k.slice(2), v);
    else if (k === 'class') el.className = v;
    else if (k === 'style') el.style.cssText = v;
    else el.setAttribute(k, v === true ? '' : v);
  }
  el.append(...kids.filter(k => k != null && k !== false));
  return el;
}
const money = n => Number(n).toLocaleString('ru-RU', { minimumFractionDigits: Number.isInteger(Number(n)) ? 0 : 2, maximumFractionDigits: 2 }) + ' BYN';
const clamp = (v, a, b) => Math.min(b, Math.max(a, v));
const load = (key, fallback) => { try { return JSON.parse(localStorage.getItem(key)) ?? fallback; } catch { return fallback; } };
const save = (key, value) => { try { localStorage.setItem(key, JSON.stringify(value)); } catch { /* хранилище недоступно — работаем без него */ } };

async function api(path, body) {
  try {
    const res = await fetch(path, body ? { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(body) } : undefined);
    const data = await res.json().catch(() => ({}));
    return { ok: res.ok, status: res.status, data };
  } catch {
    return { ok: false, status: 0, data: { error: 'Нет связи с магазином — проверьте интернет и попробуйте ещё раз' } };
  }
}

let toastTimer = 0;
function toast(text) {
  $('toast').textContent = text;
  $('toast').hidden = false;
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => { $('toast').hidden = true; }, 3500);
}

// ---------- состояние ----------

const state = {
  products: [],
  extras: [],
  flowers: [],
  shop: {},
  cart: load('fb_cart', []),       // [{ productId, size, extras: [], quantity }]
  orders: load('fb_orders', []),   // заказы этого браузера
  promo: load('fb_promo', ''),
  quote: null,
  filter: 'all',
  search: '',
};
// номер этого браузера: по нему сервер отдаёт заказы и разрешает их отменять
let client = load('fb_client', '');
if (!client) {
  client = [...crypto.getRandomValues(new Uint8Array(16))].map(b => b.toString(16).padStart(2, '0')).join('');
  save('fb_client', client);
}

const product = id => state.products.find(p => p.id === id);
const photoOf = p => p && p.photo ? `/api/photos/${p.photo}` : '/logo.svg';
function priceOf(p, size, extras) {
  const s = (p.sizes || []).find(x => x.id === size);
  return (s ? s.price : p.price) + state.extras.filter(e => extras.includes(e.id)).reduce((sum, e) => sum + e.price, 0);
}

// ---------- загрузка ----------

const garland = startGarland($('garland'));

async function loadShop() {
  const [catalog, builder, shop] = await Promise.all([api('/api/catalog'), api('/api/builder'), api('/api/shop')]);
  if (catalog.ok) {
    state.products = catalog.data.products || [];
    state.extras = catalog.data.extras || [];
  }
  if (builder.ok)
    state.flowers = (builder.data.flowers || []).filter(f => f.enabled);
  if (shop.ok)
    state.shop = shop.data;
  renderShop();
  renderHero();
  renderStack();
  renderRail();
  renderGrid();
  renderCartCount();
  garland.setColors(state.flowers.filter(f => !f.green).map(f => f.color));
  if (!catalog.ok)
    toast(catalog.data.error || 'Не удалось загрузить каталог');
}

function renderShop() {
  const s = state.shop;
  document.querySelectorAll('.logo').forEach(el => { el.textContent = s.name || 'FlowerBox'; });
  document.title = (s.name || 'FlowerBox') + ' — цветы с доставкой';
  $('heroHours').textContent = s.hours ? 'Доставка ' + s.hours : 'Доставка сегодня';
  $('footHours').textContent = s.hours ? 'Доставляем каждый день, ' + s.hours : '';
  $('footAddress').textContent = s.address || '';
  $('footPhone').hidden = !s.phone;
  if (s.phone) {
    $('footPhone').textContent = s.phone;
    $('footPhone').href = 'tel:' + s.phone.replace(/[^\d+]/g, '');
  }
}

function renderHero() {
  const p = state.products.find(x => x.home && x.photo) || state.products.find(x => x.photo);
  const box = $('heroPhoto');
  box.querySelector('img')?.remove();
  if (p)
    box.prepend(h('img', { src: photoOf(p), alt: p.name }));
}

// ---------- разбор букета на цветы ----------

let stems = [];
function renderStack() {
  const flowers = state.flowers.slice(0, 7);
  $('stack').hidden = flowers.length < 2;
  const stage = $('stackStage');
  stage.replaceChildren();
  stems = flowers.map(f => {
    const el = h('div', { class: 'stem' },
      h('img', { src: `/api/flowers/${f.id}.png`, alt: f.name, loading: 'lazy' }),
      h('div', { class: 'cap' }, h('b', {}, f.name), h('span', {}, money(f.price) + ' за стебель')));
    stage.append(el);
    return el;
  });
  layoutStack();
}

// На прокрутке раздела букет раскрывается: стебли расходятся веером в ряд, и у каждого появляется подпись
function layoutStack() {
  if (!stems.length || $('stack').hidden)
    return;
  const section = $('stack');
  const range = section.offsetHeight - innerHeight;
  const raw = clamp((scrollY - section.offsetTop) / Math.max(range, 1), 0, 1);
  const p = raw * raw * (3 - 2 * raw);   // плавный старт и финиш
  const n = stems.length, mid = (n - 1) / 2;
  const stage = $('stackStage');
  const spread = Math.min((stage.clientWidth - 60) / n, 180);
  stems.forEach((el, i) => {
    const k = i - mid;
    const x = k * 9 * (1 - p) + k * spread * p;
    const y = -Math.abs(k) * 6 * (1 - p) - (i % 2 ? 46 : 0) * p;
    const angle = k * 8 * (1 - p);
    el.style.transform = `translate(calc(-50% + ${x}px), ${y}px) rotate(${angle}deg)`;
    el.style.zIndex = String(100 - Math.round(Math.abs(k) * 10));
    el.querySelector('.cap').style.opacity = String(clamp((p - 0.62) / 0.3, 0, 1));
  });
}
addEventListener('scroll', layoutStack, { passive: true });
addEventListener('resize', layoutStack);

// ---------- рейл ----------

function renderRail() {
  const track = $('railTrack');
  track.replaceChildren();
  $('railEmpty').hidden = state.products.length > 0;
  state.products.forEach((p, i) => {
    track.append(h('button', { class: 'hang', type: 'button', style: `--i:${i}`, 'data-id': p.id, 'aria-label': `${p.name}, ${money(p.price)}`,
                               onclick: e => { if (!dragged) openFocus(p.id, e.currentTarget.querySelector('.photo')); } },
      h('span', { class: 'hook' }), h('span', { class: 'string' }),
      h('span', { class: 'photo' }, h('img', { src: photoOf(p), alt: '', loading: 'lazy', draggable: 'false' })),
      h('span', { class: 'name' }, p.name), h('span', { class: 'cost' }, money(p.price))));
  });
}

// рейл тянется мышью; после протяжки отпускание не считается нажатием на букет
let dragged = false;
{
  const track = $('railTrack');
  let startX = 0, startScroll = 0, down = false;
  track.addEventListener('pointerdown', e => {
    if (e.pointerType !== 'mouse') return;   // на телефоне рейл листается пальцем сам
    down = true; dragged = false; startX = e.clientX; startScroll = track.scrollLeft;
  });
  addEventListener('pointermove', e => {
    if (!down) return;
    const dx = e.clientX - startX;
    if (Math.abs(dx) > 6) { dragged = true; track.classList.add('dragging'); }
    if (dragged) track.scrollLeft = startScroll - dx;
  });
  addEventListener('pointerup', () => {
    down = false;
    track.classList.remove('dragging');
    setTimeout(() => { dragged = false; }, 0);
  });
}

// ---------- карточка букета ----------

const focus = { id: -1, size: 'M', extras: [], quantity: 1 };

function openFocus(id, fromEl) {
  const p = product(id);
  if (!p) return;
  Object.assign(focus, { id, size: 'M', extras: [], quantity: 1 });
  $('focus').hidden = false;
  document.body.classList.add('focused');
  renderFocus();
  // букет «прилетает» с того места, где висел
  const photo = $('focusPhoto');
  if (fromEl && !matchMedia('(prefers-reduced-motion: reduce)').matches) {
    const a = fromEl.getBoundingClientRect(), b = photo.getBoundingClientRect();
    photo.classList.remove('fly');
    photo.style.transform = `translate(${a.left - b.left}px, ${a.top - b.top}px) scale(${a.width / b.width}, ${a.height / b.height})`;
    photo.style.transformOrigin = '0 0';
    requestAnimationFrame(() => requestAnimationFrame(() => {
      photo.classList.add('fly');
      photo.style.transform = '';
    }));
  }
  $('focusClose').focus();
}

function closeFocus() {
  if ($('focus').hidden) return;
  $('focus').hidden = true;
  document.body.classList.remove('focused');
  document.querySelector(`.hang[data-id="${focus.id}"]`)?.focus({ preventScroll: true });
}

function stepFocus(delta) {
  const i = state.products.findIndex(p => p.id === focus.id);
  if (i < 0 || state.products.length < 2) return;
  const next = state.products[(i + delta + state.products.length) % state.products.length];
  Object.assign(focus, { id: next.id, size: 'M', extras: [], quantity: 1 });
  renderFocus();
}

function renderFocus() {
  const p = product(focus.id);
  if (!p) { closeFocus(); return; }
  $('focusPhoto').replaceChildren(h('img', { src: photoOf(p), alt: p.name }));
  $('focusName').textContent = p.name;
  $('focusDetails').textContent = p.details + (p.today ? ' · можно доставить сегодня' : '');
  $('focusRating').textContent = p.reviews ? `★ ${p.rating} · отзывов: ${p.reviews}` : 'Пока без отзывов';
  $('focusTag').hidden = !TAGS[p.tag];
  $('focusTag').textContent = TAGS[p.tag] || '';
  $('focusPrice').textContent = money(priceOf(p, focus.size, focus.extras) * focus.quantity);
  $('focusOld').textContent = p.oldPrice > p.price && focus.size === 'M' && !focus.extras.length && focus.quantity === 1 ? money(p.oldPrice) : '';
  $('focusSizes').replaceChildren(...(p.sizes || []).map(s =>
    h('button', { class: 'chip' + (s.id === focus.size ? ' on' : ''), type: 'button', 'aria-pressed': String(s.id === focus.size),
                  onclick: () => { focus.size = s.id; renderFocus(); } }, s.id, h('small', {}, `${s.note} · ${money(s.price)}`))));
  $('focusExtras').replaceChildren(...state.extras.map(e => {
    const on = focus.extras.includes(e.id);
    return h('button', { class: 'chip' + (on ? ' on' : ''), type: 'button', 'aria-pressed': String(on),
                         onclick: () => { focus.extras = on ? focus.extras.filter(x => x !== e.id) : [...focus.extras, e.id]; renderFocus(); } },
             e.name, h('small', {}, '+' + money(e.price)));
  }));
  $('qty').textContent = String(focus.quantity);
  const many = state.products.length > 1;
  $('focusPrev').hidden = !many;
  $('focusNext').hidden = !many;
}

$('focusClose').onclick = closeFocus;
$('focusPrev').onclick = () => stepFocus(-1);
$('focusNext').onclick = () => stepFocus(1);
$('qtyMinus').onclick = () => { focus.quantity = clamp(focus.quantity - 1, 1, MAX_QUANTITY); renderFocus(); };
$('qtyPlus').onclick = () => { focus.quantity = clamp(focus.quantity + 1, 1, MAX_QUANTITY); renderFocus(); };
$('addBtn').onclick = () => {
  addToCart(focus.id, focus.size, focus.extras, focus.quantity);
  closeFocus();
};
$('focus').addEventListener('click', e => { if (e.target === $('focus')) closeFocus(); });
addEventListener('keydown', e => {
  if (e.key === 'Escape') { $('drawer').hidden ? closeFocus() : closeDrawer(); }
  if (!$('focus').hidden && e.key === 'ArrowLeft') stepFocus(-1);
  if (!$('focus').hidden && e.key === 'ArrowRight') stepFocus(1);
});

// ---------- каталог ----------

function renderGrid() {
  // разделы — только те, в которых есть букеты
  const used = CATEGORIES.filter(([id]) => state.products.some(p => (p.categories || []).includes(id)));
  const chips = [['all', 'Все'], ...used, ...(state.products.some(p => p.today) ? [['today', 'Сегодня']] : [])];
  if (!chips.some(([id]) => id === state.filter))
    state.filter = 'all';
  $('filterChips').replaceChildren(...chips.map(([id, name]) =>
    h('button', { class: 'chip' + (id === state.filter ? ' on' : ''), type: 'button', 'aria-pressed': String(id === state.filter),
                  onclick: () => { state.filter = id; renderGrid(); } }, name)));

  const query = state.search.trim().toLowerCase();
  const list = state.products.filter(p =>
    (state.filter === 'all' || (state.filter === 'today' ? p.today : (p.categories || []).includes(state.filter)))
    && (!query || (p.name + ' ' + p.details).toLowerCase().includes(query)));
  $('gridEmpty').hidden = list.length > 0;
  $('gridEmpty').textContent = state.products.length ? 'Ничего не нашлось — попробуйте другой раздел.' : 'Флорист ещё не выставил букеты — загляните позже.';
  $('grid').replaceChildren(...list.map(p =>
    h('button', { class: 'item', type: 'button', 'aria-label': `${p.name}, ${money(p.price)}`,
                  onclick: e => openFocus(p.id, e.currentTarget.querySelector('.photo')) },
      h('span', { class: 'photo' },
        h('img', { src: photoOf(p), alt: '', loading: 'lazy' }),
        TAGS[p.tag] ? h('span', { class: 'badge' + (p.tag === 'sale' ? ' sale' : '') }, TAGS[p.tag]) : null),
      h('span', { class: 'body' },
        h('span', { class: 'name' }, p.name),
        h('span', { class: 'details' }, p.details),
        h('span', { class: 'row' },
          h('span', { class: 'price' }, money(p.price), p.oldPrice > p.price ? h('s', {}, money(p.oldPrice)) : null),
          h('span', { class: 'plus', 'aria-hidden': 'true' }, '+'))))));
}
$('search').addEventListener('input', e => { state.search = e.target.value; renderGrid(); });

// ---------- корзина ----------

function addToCart(productId, size, extras, quantity) {
  const key = JSON.stringify([productId, size, [...extras].sort()]);
  const same = state.cart.find(l => JSON.stringify([l.productId, l.size, [...l.extras].sort()]) === key);
  if (same) same.quantity = clamp(same.quantity + quantity, 1, MAX_QUANTITY);
  else state.cart.push({ productId, size, extras: [...extras], quantity });
  saveCart();
  $('cartCount').classList.remove('pop');
  void $('cartCount').offsetWidth;
  $('cartCount').classList.add('pop');
  toast(`«${product(productId)?.name || 'Букет'}» — в корзине`);
}

function saveCart() {
  save('fb_cart', state.cart);
  renderCartCount();
  if (!$('drawer').hidden)
    refreshCart();
}

function renderCartCount() {
  // букеты, которые флорист снял с продажи, из корзины пропадают
  if (state.products.length) {
    const kept = state.cart.filter(l => product(l.productId));
    if (kept.length !== state.cart.length) {
      state.cart = kept;
      save('fb_cart', state.cart);
      toast('Корзина обновлена: часть букетов больше не продаётся');
    }
  }
  const n = state.cart.reduce((sum, l) => sum + l.quantity, 0);
  $('cartCount').textContent = String(n);
  $('cartCount').hidden = n === 0;
}

// строки заказа для сервера: что за букет, без цен — их считает магазин
function orderItems() {
  return state.cart.map(l => {
    const p = product(l.productId);
    const names = state.extras.filter(e => l.extras.includes(e.id)).map(e => e.name.toLowerCase());
    const size = (p?.sizes || []).find(s => s.id === l.size);
    let details = l.size === 'M' || !size ? (p?.details || '') : `Размер ${l.size} · ${size.note}`;
    if (names.length) details += '\n+ ' + names.join(', ');
    return { productId: l.productId, size: l.size, extras: l.extras, quantity: l.quantity, title: p?.name || '', details };
  });
}

async function refreshCart() {
  const empty = state.cart.length === 0;
  $('cartEmpty').hidden = !empty;
  $('cartSummary').hidden = empty;
  if (empty) {
    $('cartItems').replaceChildren();
    state.quote = null;
    return;
  }
  const res = await api('/api/quote', { items: orderItems(), promo: state.promo });
  if (!res.ok) {
    $('cartError').textContent = res.data.error || 'Не удалось посчитать корзину';
    // цены или наличие изменились — берём свежий каталог, лишнее из корзины уйдёт
    if (res.status === 409) {
      await loadShop();
      if (state.cart.length && !refreshCart.retried) { refreshCart.retried = true; await refreshCart(); refreshCart.retried = false; }
    }
    return;
  }
  $('cartError').textContent = '';
  state.quote = res.data;
  $('cartItems').replaceChildren(...state.cart.map((l, i) => {
    const p = product(l.productId), q = res.data.items[i] || {};
    return h('div', { class: 'line' },
      h('img', { src: photoOf(p), alt: '' }),
      h('div', {}, h('b', {}, q.title || p?.name || ''), h('small', {}, String(q.details || '').replace(/\n/g, ' ')),
        h('div', { class: 'stepper', style: 'margin-top:8px' },
          h('button', { type: 'button', 'aria-label': 'Меньше', onclick: () => changeLine(i, -1) }, '−'),
          h('span', {}, String(l.quantity)),
          h('button', { type: 'button', 'aria-label': 'Больше', onclick: () => changeLine(i, 1) }, '+'))),
      h('div', { class: 'right' }, h('b', {}, money((q.price || 0) * l.quantity)),
        h('button', { class: 'rm', type: 'button', onclick: () => { state.cart.splice(i, 1); saveCart(); } }, 'Убрать')));
  }));
  const t = res.data;
  $('tGoods').textContent = money(t.goods);
  $('tDiscountRow').hidden = !t.discount;
  $('tDiscount').textContent = '−' + money(t.discount);
  $('tDelivery').textContent = t.delivery ? money(t.delivery) : 'бесплатно';
  $('tTotal').textContent = money(t.total);
  $('freeHint').textContent = t.toFreeDelivery ? `Ещё ${money(t.toFreeDelivery)} — и доставка бесплатная` : '';
  $('promoHint').textContent = t.promoError || (t.promoPercent ? `Скидка ${t.promoPercent}% применена` : '');
  $('promoHint').className = 'hint' + (t.promoPercent ? ' good' : '');
  $('toCheckout').textContent = 'Оформить · ' + money(t.total);
}

function changeLine(i, delta) {
  state.cart[i].quantity = clamp(state.cart[i].quantity + delta, 1, MAX_QUANTITY);
  saveCart();
}

function showView(name) {
  for (const v of ['Cart', 'Checkout', 'Done'])
    $('view' + v).hidden = v !== name;
  $('drawerTitle').textContent = name === 'Cart' ? 'Корзина' : name === 'Checkout' ? 'Оформление' : 'Готово';
}
function openDrawer() {
  $('promo').value = state.promo;
  showView('Cart');
  $('drawer').hidden = false;
  $('shade').hidden = false;
  refreshCart();
  $('drawerClose').focus();
}
function closeDrawer() {
  $('drawer').hidden = true;
  $('shade').hidden = true;
  $('cartBtn').focus({ preventScroll: true });
}
$('cartBtn').onclick = openDrawer;
$('drawerClose').onclick = closeDrawer;
$('shade').onclick = closeDrawer;
$('promoBtn').onclick = () => { state.promo = $('promo').value.trim(); save('fb_promo', state.promo); refreshCart(); };
$('promo').addEventListener('keydown', e => { if (e.key === 'Enter') { e.preventDefault(); $('promoBtn').click(); } });

// ---------- оформление ----------

// Те же правила, что на сервере: ошибка видна сразу, под полем
const rules = {
  name: s => /^[\p{L}][\p{L} '-]{1,39}$/u.test(s.trim()) ? '' : 'Имя — от 2 до 40 букв',
  phone: s => normalPhone(s) ? '' : 'Номер вида +375 29 123-45-67 (коды 25, 29, 33, 44)',
  address: s => s.trim().length < 5 ? 'Напишите улицу и дом' : !/\d/.test(s) ? 'Укажите номер дома' : '',
  note: s => s.length > 200 ? 'Не длиннее 200 символов' : '',
};
function normalPhone(s) {
  let d = s.replace(/\D/g, '');
  if (d.length === 11 && d.startsWith('80')) d = '375' + d.slice(2);
  return /^375(25|29|33|44)\d{7}$/.test(d) ? '+' + d : '';
}
const fields = [['fName', 'name'], ['fPhone', 'phone'], ['fAddress', 'address'], ['fNote', 'note']];
let slot = '', payment = PAYMENTS[0], submitted = false;

function checkField(id, rule) {
  const input = $(id);
  const skip = id === 'fAddress' && $('fAsk').checked;
  const error = skip ? '' : rules[rule](input.value);
  input.classList.toggle('bad', submitted && !!error);
  input.parentElement.querySelector('.err').textContent = submitted ? error : '';
  return !error;
}
function checkForm() {
  return fields.map(([id, rule]) => checkField(id, rule)).every(Boolean);
}
fields.forEach(([id, rule]) => $(id).addEventListener('input', () => checkField(id, rule)));
$('fAsk').addEventListener('change', () => { $('fAddress').disabled = $('fAsk').checked; checkField('fAddress', 'address'); });

function renderCheckoutChips() {
  const slots = state.shop.slots || [];
  if (!slots.includes(slot))
    slot = slots[0] || '';
  $('fSlots').replaceChildren(...(slots.length ? slots.map(s =>
    h('button', { class: 'chip' + (s === slot ? ' on' : ''), type: 'button', 'aria-pressed': String(s === slot), onclick: () => { slot = s; renderCheckoutChips(); } }, s))
    : [h('p', { class: 'hint' }, 'Нет связи с магазином — время доставки пока неизвестно')]));
  $('fPay').replaceChildren(...PAYMENTS.map(p =>
    h('button', { class: 'chip' + (p === payment ? ' on' : ''), type: 'button', 'aria-pressed': String(p === payment), onclick: () => { payment = p; renderCheckoutChips(); } }, p)));
}

$('toCheckout').onclick = async () => {
  submitted = false;
  $('orderError').textContent = '';
  showView('Checkout');
  renderCheckoutChips();
  $('submitOrder').textContent = 'Заказать · ' + money(state.quote?.total || 0);
  // свежие интервалы: пока корзина была открыта, ближайший мог закончиться
  const shop = await api('/api/shop');
  if (shop.ok) { state.shop = shop.data; renderCheckoutChips(); }
  $('fName').focus();
};
$('backToCart').onclick = () => { showView('Cart'); refreshCart(); };

$('viewCheckout').addEventListener('submit', async e => {
  e.preventDefault();
  submitted = true;
  $('orderError').textContent = '';
  if (!checkForm()) { $('orderError').textContent = 'Проверьте поля, отмеченные красным'; return; }
  if (!slot) { $('orderError').textContent = 'Нет связи с магазином — заказ не отправлен'; return; }
  if (!state.quote) { showView('Cart'); refreshCart(); return; }
  const button = $('submitOrder');
  button.disabled = true;
  button.textContent = 'Отправляем заказ…';
  const order = {
    client, items: orderItems(), total: state.quote.total, promo: state.promo,
    slot: slot.toLowerCase(), recipient: $('fName').value.trim(), recipientPhone: normalPhone($('fPhone').value),
    address: $('fAsk').checked ? 'уточним у получателя' : $('fAddress').value.trim(),
    note: $('fNote').value.trim(), payment,
  };
  const res = await api('/api/orders', order);
  button.disabled = false;
  button.textContent = 'Заказать · ' + money(state.quote.total);
  if (!res.ok) {
    $('orderError').textContent = res.data.error || 'Не удалось отправить заказ — попробуйте ещё раз';
    if (res.status === 409) {   // цены или время изменились — показываем свежие
      await loadShop();
      renderCheckoutChips();
      await refreshCart();
      button.textContent = 'Заказать · ' + money(state.quote?.total || 0);
    }
    return;
  }
  const first = product(state.cart[0].productId);
  state.orders.unshift({
    number: res.data.number, status: res.data.status, statusName: res.data.statusName, total: res.data.total,
    slot: order.slot, recipient: order.recipient, address: order.address,
    title: (first?.name || 'Букет') + (state.cart.length > 1 ? ` и ещё ${state.cart.length - 1}` : ''),
    lines: state.cart.map(l => ({ ...l })),   // что заказано — чтобы заказ можно было повторить
  });
  save('fb_orders', state.orders);
  state.cart = [];
  state.promo = '';
  save('fb_promo', '');
  saveCart();
  $('doneTitle').textContent = `Заказ № ${res.data.number} принят`;
  $('doneText').textContent = `Доставим ${order.slot} · получатель: ${order.recipient}`;
  $('doneSteps').replaceChildren(...['Заказ принят', 'Собираем букет', 'Курьер в пути', 'Доставлен'].map((s, i) => h('li', { class: i === 0 ? 'on' : '' }, s)));
  showView('Done');
  renderOrders();
});
$('doneTrack').onclick = closeDrawer;

// ---------- заказы и их статус ----------

function renderOrders() {
  $('ordersEmpty').hidden = state.orders.length > 0;
  $('ordersList').replaceChildren(...state.orders.map(o => {
    const cancelled = o.status === CANCELLED;
    const text = cancelled ? 'Букет не привезут, платить ничего не нужно'
      : o.status === 2 ? `Курьер приедет примерно через ${Math.max(1, o.minutesLeft || 1)} мин`
      : o.status === 3 ? 'Спасибо, что выбрали нас' : `Доставим ${o.slot}`;
    return h('article', { class: 'order' },
      h('header', {}, h('h4', {}, '№ ' + o.number),
        h('span', { class: 'state' + (o.status === 3 ? ' done' : cancelled ? ' off' : '') }, o.statusName || STATUS[o.status]),
        h('span', { class: 'sum' }, money(o.total))),
      h('p', {}, `${o.title} · получатель: ${o.recipient} · ${o.address}`),
      h('p', {}, text),
      cancelled ? null : h('div', { class: 'track' }, ...STATUS.slice(0, 4).map((s, i) => h('div', { class: i <= o.status ? 'on' : '' }, s))),
      h('div', { class: 'actions' },
        o.status === 0 ? h('button', { class: 'btn ghost', type: 'button', onclick: () => cancelOrder(o) }, 'Отменить заказ') : null,
        o.status >= 3 ? h('button', { class: 'btn', type: 'button', onclick: () => repeatOrder(o) }, 'Повторить заказ') : null));
  }));
}

async function cancelOrder(o) {
  if (!confirm(`Отменить заказ № ${o.number}? Вернуть его потом нельзя.`))
    return;
  const res = await api('/api/orders/cancel', { client, number: o.number });
  if (!res.ok) { toast(res.data.error || 'Не удалось отменить заказ'); return; }
  Object.assign(o, { status: res.data.status, statusName: res.data.statusName });
  save('fb_orders', state.orders);
  renderOrders();
  toast(`Заказ № ${o.number} отменён`);
}

function repeatOrder(o) {
  const lines = (o.lines || []).filter(l => product(l.productId));
  if (!lines.length) { toast('Этих букетов больше нет в продаже'); return; }
  lines.forEach(l => addToCart(l.productId, l.size, l.extras, l.quantity));
  openDrawer();
}

// пока есть заказы в работе, раз в 5 секунд узнаём их статус
async function pollOrders() {
  if (!state.orders.some(o => o.status < 3))
    return;
  const res = await api('/api/orders?client=' + client);
  if (!res.ok) return;
  let changed = false;
  for (const remote of res.data.orders || []) {
    const o = state.orders.find(x => x.number === remote.number);
    if (!o) continue;
    if (o.status !== remote.status)
      toast(`Заказ № ${o.number}: ${String(remote.statusName).toLowerCase()}`);
    if (o.status !== remote.status || o.minutesLeft !== remote.minutesLeft) {
      Object.assign(o, { status: remote.status, statusName: remote.statusName, minutesLeft: remote.minutesLeft });
      changed = true;
    }
  }
  if (changed) { save('fb_orders', state.orders); renderOrders(); }
}
setInterval(pollOrders, 5000);
// каталог и цены обновляются раз в минуту, если карточка и корзина закрыты
setInterval(() => { if ($('focus').hidden && $('drawer').hidden) loadShop(); }, 60000);

// Ссылки: /?bouquet=12 открывает карточку букета (ею можно поделиться), /#cart — корзину
function openFromLink() {
  const id = Number(new URLSearchParams(location.search).get('bouquet'));
  if (id && product(id))
    openFocus(id, null);
  if (location.hash === '#cart')
    openDrawer();
}
addEventListener('hashchange', () => { if (location.hash === '#cart') openDrawer(); });

renderOrders();
loadShop().then(() => { openFromLink(); pollOrders(); });
