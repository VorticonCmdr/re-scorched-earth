import { event, type PageSide } from './shared';

/** Mouse, pen and touch. The game draws its own arrow at the place of the system pointer. */
export function sendPointer(canvas: HTMLCanvasElement, side: PageSide, options: { capture: boolean; right: HTMLButtonElement }, signal: AbortSignal) {
  const move = (e: PointerEvent) => {
    if (document.pointerLockElement === canvas) {
      if (e.movementX || e.movementY) side.send(event.pointerMoved(Math.round(e.movementX), Math.round(e.movementY)));
      return;
    }
    const r = canvas.getBoundingClientRect();
    const at = (v: number, size: number, count: number) => Math.min(count - 1, Math.max(0, Math.floor(v / size * count)));
    side.send(event.pointerAt(at(e.clientX - r.left, r.width, canvas.width), at(e.clientY - r.top, r.height, canvas.height)));
  };
  // left, right, middle: the same bits as in the mouse driver of DOS
  const { capture, right } = options;
  const buttons = (e: PointerEvent) => {
    move(e);
    const asRight = right.getAttribute('aria-pressed') === 'true';
    side.send(event.buttons(asRight && e.buttons & 1 ? 2 : e.buttons & 7));
    if (asRight && !e.buttons) right.setAttribute('aria-pressed', 'false');
  };
  right.addEventListener('click', () => { right.setAttribute('aria-pressed', String(right.getAttribute('aria-pressed') !== 'true')); canvas.focus(); }, { signal });
  canvas.addEventListener('pointermove', move, { signal });
  canvas.addEventListener('pointerdown', (e) => { 
    canvas.setPointerCapture(e.pointerId); canvas.focus(); buttons(e); e.preventDefault();
    if (capture && e.pointerType === 'mouse' && document.pointerLockElement !== canvas) void canvas.requestPointerLock();
  }, { signal });
  canvas.addEventListener('pointerup', buttons, { signal });
  canvas.addEventListener('pointercancel', () => { side.send(event.buttons(0)); }, { signal });
  canvas.addEventListener('contextmenu', (e) => { e.preventDefault(); }, { signal });
}

/** The first gamepad as the joystick of a game port. */
export function sendGamepad(side: PageSide, signal: AbortSignal) {
  let last = 0;
  const poll = () => {
    if (signal.aborted) return;
    const pad = navigator.getGamepads().find((p) => p !== null);
    if (pad) {
      const digital = (minus: number, plus: number) => Number(pad.buttons[plus]?.pressed ?? false) - Number(pad.buttons[minus]?.pressed ?? false);
      const axis = (a: number, d: number) => 128 + Math.round(100 * Math.max(-1, Math.min(1, (Math.abs(a) < 0.15 ? 0 : a) + d)));
      const press = (...n: number[]) => n.some((i) => pad.buttons[i]?.pressed);
      const now = event.joystick(axis(pad.axes[0] ?? 0, digital(14, 15)), axis(pad.axes[1] ?? 0, digital(12, 13)), (press(0, 2) ? 1 : 0) | (press(1, 3) ? 2 : 0));
      if (now !== last && side.send(now)) last = now;
    }
    requestAnimationFrame(poll);
  };
  poll();
}
