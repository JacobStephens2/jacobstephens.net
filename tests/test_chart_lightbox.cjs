const assert = require('node:assert/strict');
const { existsSync, readFileSync } = require('node:fs');
const path = require('node:path');
const nodeTest = require('node:test');
const vm = require('node:vm');

// A draft's source sits in the git-ignored .drafts/, so a fresh clone has nothing to test.
const post = ['../posts', '../.drafts']
  .map(directory => path.join(__dirname, directory, 'us-divorce-and-marriage-rates-since-1980'))
  .find(directory => existsSync(path.join(directory, 'index.html')));
const test = (name, run) => nodeTest(name, { skip: !post && 'the post is a draft with no local source' }, run);
const read = file => readFileSync(path.join(post, file), 'utf8');

function attribute(markup, name) {
  return markup.match(new RegExp(`\\s${name}="([^"]*)"`))?.[1] ?? null;
}

function hasAttribute(markup, name) {
  return new RegExp(`\\s${name}(?=[\\s=>])`).test(markup);
}

function element(attributes = {}) {
  const listeners = new Map();
  return {
    getAttribute: name => attributes[name] ?? null,
    removeAttribute: name => { delete attributes[name]; },
    get src() { return this.getAttribute('src'); },
    set src(value) { attributes.src = value; },
    addEventListener: (type, callback) => listeners.set(type, callback),
    dispatch(type, init = {}) {
      const event = {
        target: this, button: 0, defaultPrevented: false,
        preventDefault() { this.defaultPrevented = true; },
        ...init,
      };
      listeners.get(type)?.(event);
      return event;
    },
  };
}

function articleFigures(html) {
  return Array.from(html.matchAll(/<figure class="chart-figure">([\s\S]*?)<\/figure>/g), ([, figure]) => {
    const linkTag = figure.match(/<a\b[^>]*>/)[0];
    assert.equal(attribute(linkTag, 'class'), 'chart-trigger');
    const imgTag = figure.match(/<img\b[^>]*>/)[0];
    const image = element({ src: attribute(imgTag, 'src') });
    image.alt = attribute(imgTag, 'alt');
    const caption = { textContent: figure.match(/<figcaption>([\s\S]*?)<\/figcaption>/)[1] };
    const trigger = element({ href: attribute(linkTag, 'href') });
    trigger.querySelector = selector => selector === 'img' ? image : null;
    trigger.closest = selector => selector === 'figure' ? {
      querySelector: selector => selector === 'figcaption' ? caption : null,
    } : null;
    return { trigger, image, caption };
  });
}

function printButtons(html) {
  return Array.from(html.matchAll(/<button\b(?:"[^"]*"|[^">])*>/g), ([tag]) => tag)
    .filter(tag => attribute(tag, 'data-lightbox-src') !== null)
    .map(tag => {
      assert.equal(attribute(tag, 'type'), 'button');
      return element({
        'data-lightbox-src': attribute(tag, 'data-lightbox-src'),
        'data-lightbox-title': attribute(tag, 'data-lightbox-title'),
        'data-lightbox-caption': attribute(tag, 'data-lightbox-caption'),
      });
    });
}

function browserHost(page, { markup = read(page), missingMethod, missingHook, nativeDismissal = true } = {}) {
  const html = markup.replace(/<!--[\s\S]*?-->/g, '');
  const scripts = Array.from(html.matchAll(/(<script\b[^>]*>)[\s\S]*?<\/script>/g), ([, tag]) => tag)
    .filter(tag => attribute(tag, 'src') === 'chart-lightbox.js');
  assert.equal(scripts.length, 1, `${page} loads the shared script once`);
  assert.equal(hasAttribute(scripts[0], 'defer'), true, `${page} defers the shared script`);
  assert.equal(hasAttribute(scripts[0], 'async'), false, `${page} runs the shared script after parsing`);
  assert.equal(attribute(scripts[0], 'type'), null, `${page} uses a classic script`);
  const script = attribute(scripts[0], 'src');

  const dialogMarkup = html.match(/<dialog\b[^>]*>[\s\S]*?<\/dialog>/)[0];
  const dialogTag = dialogMarkup.match(/<dialog\b[^>]*>/)[0];
  const imageTag = dialogMarkup.match(/<img\b[^>]*>/)[0];
  const image = element({ src: attribute(imageTag, 'src') });
  const caption = element();
  const closeButton = element();
  const title = element();
  const rawLink = element();
  const closeEvents = [];
  const dialog = Object.assign(element(), {
    open: false,
    showModal() { this.open = true; },
    close() {
      if (!this.open) return;
      this.open = false;
      closeEvents.push(() => this.dispatch('close'));
    },
    hasAttribute: name => hasAttribute(dialogTag, name),
    getBoundingClientRect: () => ({ left: 10, top: 20, right: 110, bottom: 120 }),
    querySelector(selector) {
      if (selector === '[data-lightbox-close]' && /<button\b[^>]*\sdata-lightbox-close\b/.test(dialogMarkup)) return closeButton;
      const id = selector.slice(1);
      return selector.startsWith('#') && dialogMarkup.includes(`id="${id}"`) ? nodes[id] ?? null : null;
    },
  });
  const figures = articleFigures(html);
  const prints = printButtons(html);
  const nodes = {
    'lightbox-img': image, 'lightbox-caption': caption,
    'lightbox-title': title, 'lightbox-download': rawLink,
  };
  if (missingMethod) delete dialog[missingMethod];
  if (missingHook) delete nodes[missingHook];
  if (nativeDismissal) dialog.closedBy = attribute(dialogTag, 'closedby');
  const triggers = {
    'figure.chart-figure a.chart-trigger': figures.map(figure => figure.trigger),
    'button[data-lightbox-src]': prints,
  };
  const document = {
    getElementById: id => attribute(dialogTag, 'id') === id ? dialog : null,
    querySelectorAll: selector => triggers[selector] ?? [],
  };
  vm.runInNewContext(read(script), { document }, { filename: script });
  return {
    dialog, dialogMarkup, image, caption, closeButton, title, rawLink, figures, prints,
    flushCloseEvents() { for (const notify of closeEvents.splice(0)) notify(); },
  };
}

test('a commented-out script include does not wire up the lightbox', () => {
  const markup = read('index.html').replace(/<script\b[^>]*src="chart-lightbox\.js"[^>]*><\/script>/,
    include => `<!-- ${include} -->`);
  assert.throws(() => browserHost('index.html', { markup }), /loads the shared script once/);
});

test('the article opens the displayed chart with its alt text and caption', () => {
  const host = browserHost('index.html');
  assert.equal(host.figures.length, 5);
  const { trigger, image, caption } = host.figures[0];
  assert.equal(trigger.getAttribute('href'), image.src);
  image.currentSrc = 'selected-responsive-chart.png';

  assert.equal(trigger.dispatch('click').defaultPrevented, true);
  assert.equal(host.dialog.open, true);
  assert.equal(host.image.src, 'selected-responsive-chart.png');
  assert.equal(host.image.alt, image.alt);
  assert.equal(host.caption.textContent, caption.textContent);
  host.closeButton.dispatch('click');
  host.flushCloseEvents();
  assert.equal(host.dialog.open, false);
  assert.equal(host.image.src, null);
});

test('every explorer print button opens its chart and matching raw PNG link', () => {
  const host = browserHost('explorer.html');
  assert.equal(host.prints.length, 5);
  assert.equal(host.image.src, null);

  for (const button of host.prints) {
    button.dispatch('click');
    assert.equal(host.dialog.open, true);
    assert.equal(host.image.src, button.getAttribute('data-lightbox-src'));
    assert.equal(host.rawLink.href, host.image.src);
    assert.equal(host.title.textContent, button.getAttribute('data-lightbox-title'));
    assert.equal(host.image.alt, host.title.textContent);
    assert.equal(host.caption.textContent, button.getAttribute('data-lightbox-caption'));
    host.dialog.close();
    host.flushCloseEvents();
    assert.equal(host.image.src, null);
  }

  const [button] = host.prints;
  button.removeAttribute('data-lightbox-title');
  button.removeAttribute('data-lightbox-caption');
  button.dispatch('click');
  assert.equal(host.title.textContent, 'Chart');
  assert.equal(host.image.alt, 'Chart');
  assert.equal(host.caption.textContent, '');
});

test('the explorer Close button submits the native dialog form', () => {
  const { dialogMarkup } = browserHost('explorer.html');
  const form = dialogMarkup.match(/(<form\b[^>]*>)([\s\S]*?)<\/form>/);
  assert.ok(form, 'the explorer lightbox contains a form');
  assert.equal(attribute(form[1], 'method'), 'dialog');
  const close = form[2].match(/(<button\b[^>]*>)\s*Close\s*<\/button>/);
  assert.ok(close, 'the explorer form contains the Close button');
  assert.equal(attribute(close[1], 'type'), 'submit');
});

test('article links keep their default handling for modified, canceled and imageless clicks', () => {
  const host = browserHost('index.html');
  const { trigger, image } = host.figures[0];
  for (const init of [{ metaKey: true }, { ctrlKey: true }, { shiftKey: true }, { altKey: true }, { button: 1 }]) {
    assert.equal(trigger.dispatch('click', init).defaultPrevented, false);
    assert.equal(host.dialog.open, false);
  }
  trigger.dispatch('click', { defaultPrevented: true });
  assert.equal(host.dialog.open, false);
  image.removeAttribute('src');
  assert.equal(trigger.dispatch('click').defaultPrevented, false);
  assert.equal(host.dialog.open, false);
});

test('missing modal methods or required hooks leave both pages usable', () => {
  for (const options of [
    { missingMethod: 'showModal' }, { missingMethod: 'close' },
    { missingHook: 'lightbox-img' }, { missingHook: 'lightbox-caption' },
  ]) {
    const article = browserHost('index.html', options);
    assert.equal(article.figures[0].trigger.dispatch('click').defaultPrevented, false);
    assert.equal(article.dialog.open, false);

    const explorer = browserHost('explorer.html', options);
    assert.doesNotThrow(() => explorer.prints[0].dispatch('click'));
    assert.equal(explorer.dialog.open, false);
    assert.equal(explorer.image.src, null);
  }
});

test('the article dismisses clicks on the full-page surface and keeps content clicks open', () => {
  const host = browserHost('index.html');
  host.figures[0].trigger.dispatch('click');
  for (const target of [host.image, host.caption]) {
    host.dialog.dispatch('click', { target });
    assert.equal(host.dialog.open, true);
  }
  host.dialog.dispatch('click', { clientX: 50, clientY: 50 });
  assert.equal(host.dialog.open, false);
  host.flushCloseEvents();
  assert.equal(host.image.src, null);
});

test('the explorer lets the browser dismiss natively and falls back to the dialog bounds', () => {
  const native = browserHost('explorer.html');
  assert.equal(native.dialog.closedBy, 'any');
  native.prints[0].dispatch('click');
  const outside = { clientX: 9, clientY: 50 };
  native.dialog.dispatch('click', outside);
  assert.equal(native.dialog.open, true, 'a click event alone does not invoke native light dismissal');

  const legacy = browserHost('explorer.html', { nativeDismissal: false });
  legacy.prints[0].dispatch('click');
  legacy.dialog.dispatch('click', { ...outside, target: legacy.caption });
  legacy.dialog.dispatch('click', { clientX: 10, clientY: 120 });
  assert.equal(legacy.dialog.open, true);
  legacy.dialog.dispatch('click', outside);
  assert.equal(legacy.dialog.open, false);
  legacy.flushCloseEvents();
  assert.equal(legacy.image.src, null);
});

test('a queued close event leaves a chart that has already reopened in place', () => {
  const host = browserHost('explorer.html');
  host.prints[0].dispatch('click');
  host.dialog.close();
  const next = host.prints[1];
  next.dispatch('click');
  host.flushCloseEvents();
  assert.equal(host.dialog.open, true);
  assert.equal(host.image.src, next.getAttribute('data-lightbox-src'));
  assert.equal(host.title.textContent, next.getAttribute('data-lightbox-title'));
});
