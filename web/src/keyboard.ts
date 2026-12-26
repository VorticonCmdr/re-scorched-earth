import { event, type PageSide } from './shared';

const E0 = 0x100;
/** `KeyboardEvent.code` -> scan code of a PC keyboard. The place of the key counts, not its letter. */
const SCAN: Readonly<Record<string, number>> = (() => {
  const t: Record<string, number> = {
    Escape: 1, Minus: 12, Equal: 13, Backspace: 14, Tab: 15, BracketLeft: 26, BracketRight: 27, Enter: 28, ControlLeft: 29,
    Semicolon: 39, Quote: 40, Backquote: 41, ShiftLeft: 42, Backslash: 43, Comma: 51, Period: 52, Slash: 53, ShiftRight: 54,
    NumpadMultiply: 55, AltLeft: 56, Space: 57, CapsLock: 58, NumLock: 69, ScrollLock: 70, Numpad7: 71, Numpad8: 72, Numpad9: 73,
    NumpadSubtract: 74, Numpad4: 75, Numpad5: 76, Numpad6: 77, NumpadAdd: 78, Numpad1: 79, Numpad2: 80, Numpad3: 81, Numpad0: 82,
    NumpadDecimal: 83, IntlBackslash: 86, F11: 87, F12: 88,
    NumpadEnter: E0 | 28, ControlRight: E0 | 29, NumpadDivide: E0 | 53, AltRight: E0 | 56, Home: E0 | 71, ArrowUp: E0 | 72, PageUp: E0 | 73,
    ArrowLeft: E0 | 75, ArrowRight: E0 | 77, End: E0 | 79, ArrowDown: E0 | 80, PageDown: E0 | 81, Insert: E0 | 82, Delete: E0 | 83,
  };
  const row = (first: number, names: string[]) => { names.forEach((n, i) => { t[n] = first + i; }); };
  row(2, [...'1234567890'].map((c) => `Digit${c}`));
  row(16, [...'QWERTYUIOP'].map((c) => `Key${c}`));
  row(30, [...'ASDFGHJKL'].map((c) => `Key${c}`));
  row(44, [...'ZXCVBNM'].map((c) => `Key${c}`));
  row(59, Array.from({ length: 10 }, (_, i) => `F${i + 1}`));
  return t;
})();

export const scanCode = (code: string): number | undefined => SCAN[code];

/** Characters of a US keyboard for the field of touch screens: the key, and whether Shift is held. */
function typed(c: string): [string, boolean] | undefined {
  if (/^[a-z]$/i.test(c)) return [`Key${c.toUpperCase()}`, c !== c.toLowerCase()];
  if (/^[0-9]$/.test(c)) return [`Digit${c}`, false];
  const digit = ')!@#$%^&*('.indexOf(c);
  if (digit >= 0) return [`Digit${digit}`, true];
  const names = ['Space', 'Minus', 'Equal', 'Semicolon', 'Quote', 'Comma', 'Period', 'Slash', 'BracketLeft', 'BracketRight', 'Backslash', 'Backquote'];
  const plain = " -=;',./[]\\`".indexOf(c), shifted = ' _+:"<>?{}|~'.indexOf(c), i = plain >= 0 ? plain : shifted;
  const name = names[i];
  return name === undefined ? undefined : [name, plain < 0];
}

/** `letters`: a letter is the one that the player's own keyboard shows, not the one of a US keyboard at that place. */
export function sendKeys(target: HTMLElement, side: PageSide, letters: boolean, signal: AbortSignal) {
  const held = new Map<string, number>();                       // so that a key always sends the same code when it goes up
  const code = (e: KeyboardEvent) => (letters && /^[a-z]$/i.test(e.key) ? `Key${e.key.toUpperCase()}` : e.code);
  target.addEventListener('keydown', (e) => {
    const scan = scanCode(code(e));
    if (scan === undefined || e.metaKey) return;                // leave Cmd and Windows shortcuts to the browser
    e.preventDefault();
    if (e.repeat || held.has(e.code)) return;                   // the game repeats keys itself
    held.set(e.code, scan);
    side.send(event.key(scan, true));
  }, { signal });
  target.addEventListener('keyup', (e) => {
    const scan = held.get(e.code);
    if (e.key === 'Meta') { held.clear(); side.send(event.releaseKeys()); }     // macOS does not report other keys that go up with Cmd
    if (scan === undefined) return;
    held.delete(e.code);
    e.preventDefault();
    side.send(event.key(scan, false));
  }, { signal });
  // no key stays down when the page loses the focus
  target.addEventListener('blur', () => { held.clear(); side.send(event.releaseKeys()); }, { signal });
}

/** Buttons with `data-key` are keys of the game, and the text field types into it. */
export function sendTouchKeys(buttons: Iterable<HTMLElement>, field: HTMLInputElement, side: PageSide, signal: AbortSignal) {
  for (const b of buttons) {
    const scan = scanCode(b.dataset.key ?? '');
    if (scan === undefined) continue;
    b.addEventListener('pointerdown', (e) => { e.preventDefault(); b.setPointerCapture(e.pointerId); side.send(event.key(scan, true)); }, { signal });
    for (const type of ['pointerup', 'pointercancel']) b.addEventListener(type, () => { side.send(event.key(scan, false)); }, { signal });
  }
  const press = (name: string, shift: boolean) => {
    const scan = scanCode(name), shiftKey = scanCode('ShiftLeft');
    if (scan === undefined || shiftKey === undefined) return;
    if (shift) side.send(event.key(shiftKey, true));
    side.send(event.key(scan, true));
    // the game looks at Shift when it takes the key, so both stay down for a moment
    setTimeout(() => { side.send(event.key(scan, false)); if (shift) side.send(event.key(shiftKey, false)); }, 60);
  };
  let word = '';                                                 // Android sends the whole word again with each letter
  field.addEventListener('compositionend', () => { word = ''; field.value = ''; }, { signal });
  field.addEventListener('beforeinput', (e) => {
    e.preventDefault();
    if (e.inputType === 'deleteContentBackward') press('Backspace', false);
    const composing = e.inputType === 'insertCompositionText', data = e.data ?? '';
    if (composing && data.length < word.length) press('Backspace', false);
    const news = composing ? data.slice(word.length) : data;
    if (composing) word = data;
    [...news].forEach((c, i) => { const t = typed(c); if (t) setTimeout(() => { press(...t); }, i * 150); });
  }, { signal });
  field.addEventListener('keydown', (e) => {
    if (e.key === 'Enter') press('Enter', false);
    if (e.key === 'Backspace') { e.preventDefault(); press('Backspace', false); }        // an empty field sends no beforeinput
  }, { signal });
}
