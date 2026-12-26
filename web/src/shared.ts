/** The shared buffer between page and worker: the only definition of its layout. */

const HEAD = 64;                      // 32-bit words
const RING = 256;                     // input events, a power of two
const SLOT = 4 + 768 + 1024 * 768;    // width, height, palette, pixels
const SLOTS_AT = (HEAD + RING) * 4;

/** Indexes of the head. */
const WRITE = 0;                      // input events written by the page
const READ = 1;                       // input events read by the worker
const WAKE = 2;                       // changes with each event; the worker waits on it
const MIDDLE = 3;                     // the slot that nobody uses, plus FRESH
const FRESH = 4;

export const createBuffer = () => {
  const b = new SharedArrayBuffer(SLOTS_AT + 3 * SLOT);
  Atomics.store(new Int32Array(b), MIDDLE, 1);
  return b;
};

export interface Picture { width: number; height: number; palette: Uint8Array; pixels: Uint8Array }

/** Three slots: one is written, one is shown, and the third lies between. So no side ever waits for the other. */
class Slots {
  constructor(private readonly buffer: SharedArrayBuffer) {}
  size(slot: number) { return new Uint16Array(this.buffer, SLOTS_AT + slot * SLOT, 2); }
  palette(slot: number) { return new Uint8Array(this.buffer, SLOTS_AT + slot * SLOT + 4, 768); }
  pixels(slot: number, length: number) { return new Uint8Array(this.buffer, SLOTS_AT + slot * SLOT + 772, length); }
}

export class PageSide {
  private readonly head: Int32Array;
  private readonly slots: Slots;
  private front = 0;
  constructor(buffer: SharedArrayBuffer) {
    this.head = new Int32Array(buffer, 0, HEAD + RING);
    this.slots = new Slots(buffer);
  }
  /** Returns false if the worker is so far behind that the event is lost. */
  send(event: number): boolean {
    const w = Atomics.load(this.head, WRITE);
    if (((w - Atomics.load(this.head, READ)) | 0) >= RING) return false;
    Atomics.store(this.head, HEAD + (w & (RING - 1)), event);
    Atomics.store(this.head, WRITE, (w + 1) | 0);
    Atomics.add(this.head, WAKE, 1);
    Atomics.notify(this.head, WAKE);
    return true;
  }
  /** The newest picture, or null if it is the one from the last call. */
  picture(): Picture | null {
    if (!(Atomics.load(this.head, MIDDLE) & FRESH)) return null;
    this.front = Atomics.exchange(this.head, MIDDLE, this.front) & 3;
    const [width = 0, height = 0] = this.slots.size(this.front);
    return { width, height, palette: this.slots.palette(this.front), pixels: this.slots.pixels(this.front, width * height) };
  }
}

export class WorkerSide {
  private readonly head: Int32Array;
  private readonly slots: Slots;
  private back = 2;
  constructor(buffer: SharedArrayBuffer) {
    this.head = new Int32Array(buffer, 0, HEAD + RING);
    this.slots = new Slots(buffer);
  }
  present(width: number, height: number, pixels: Uint8Array, palette: Uint8Array) {
    this.slots.size(this.back).set([width, height]);
    this.slots.palette(this.back).set(palette);
    this.slots.pixels(this.back, width * height).set(pixels);
    this.back = Atomics.exchange(this.head, MIDDLE, this.back | FRESH) & 3;
  }
  /** The next event, or -1. */
  poll(): number {
    const r = Atomics.load(this.head, READ);
    if (r === Atomics.load(this.head, WRITE)) return -1;
    const event = Atomics.load(this.head, HEAD + (r & (RING - 1)));
    Atomics.store(this.head, READ, (r + 1) | 0);
    return event;
  }
  /** Until there is an event or the time is over. */
  wait(ms: number) {
    const wake = Atomics.load(this.head, WAKE);
    if (Atomics.load(this.head, READ) === Atomics.load(this.head, WRITE)) Atomics.wait(this.head, WAKE, wake, ms);
  }
}
