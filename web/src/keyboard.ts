import type { PageSide } from './shared';

const E0 = 0x100, PRESSED = 0x200;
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

export function sendKeys(target: HTMLElement, side: PageSide) {
  const down = new Set<number>();
  const send = (e: KeyboardEvent, pressed: boolean) => {
    const scan = scanCode(e.code);
    if (scan === undefined || e.metaKey) return;                // leave Cmd and Windows shortcuts to the browser
    e.preventDefault();
    if (pressed) down.add(scan); else down.delete(scan);
    side.send(scan | (pressed ? PRESSED : 0));
  };
  target.addEventListener('keydown', (e) => { send(e, true); });
  target.addEventListener('keyup', (e) => { send(e, false); });
  // no key stays down when the page loses the focus
  target.addEventListener('blur', () => { for (const s of down) side.send(s); down.clear(); });
}
