/** The shared buffer between page, worker and sound: the only definition of its layout. */

const HEAD = 64;                      // 32-bit words
const RING = 256;                     // input events, a power of two
const TONES = 2048;                   // changes of the speaker, a power of two; two words each
const SLOT = 4 + 768 + 1024 * 768;    // width, height, palette, pixels
const WORDS = HEAD + RING + 2 * TONES;
const SLOTS_AT = WORDS * 4;

/** Indexes of the head. */
const WRITE = 0;                      // input events written by the page
const READ = 1;                       // input events read by the worker
const WAKE = 2;                       // changes when a pause ends; the worker waits on it
const MIDDLE = 3;                     // the slot that nobody uses, plus FRESH
const PAUSED = 4;                     // 1 while the page is hidden
const NOW = 5;                        // time of the game in microseconds, 32 bits
const TONE_WRITE = 6;                 // changes of the speaker
const DRAWN = 7;                      // when the page last looked for a picture, in microseconds, 32 bits
const PERIOD = 8;                     // microseconds between two such looks, about
const FRESH = 4;

export const createBuffer = () => {
  const b = new SharedArrayBuffer(SLOTS_AT + 3 * SLOT);
  Atomics.store(new Int32Array(b), MIDDLE, 1);
  return b;
};

/** A size of 80 x 25 is the text screen: `pixels` are pairs of character and attribute. */
export interface Picture { width: number; height: number; palette: Uint8Array; pixels: Uint8Array }
/** Real time in microseconds, 32 bits, the same in the page and in the worker. */
const realTime = () => ((performance.timeOrigin % 1e6 + performance.now()) * 1000) | 0;
export const isText = (p: { width: number }) => p.width === 80;
const bytes = (width: number, height: number) => width * height * (isText({ width }) ? 2 : 1);

/** Input events are 32-bit numbers; `lib.rs` of scorch-web takes them apart. */
const word = (kind: number, a: number, b = 0, c = 0) => (kind << 28 | (c & 15) << 24 | (b & 0xfff) << 12 | (a & 0xfff)) | 0;
export const event = {
  /** `scan` has bit 8 for keys that send E0 */
  key: (scan: number, pressed: boolean) => word(0, scan | (pressed ? 0x200 : 0)),
  releaseKeys: () => word(1, 0),
  pointerAt: (x: number, y: number) => word(2, x, y),
  pointerMoved: (dx: number, dy: number) => word(3, dx, dy),
  buttons: (bits: number) => word(4, bits),
  joystick: (x: number, y: number, buttons: number) => word(5, x, y, buttons),
};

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
  constructor(readonly buffer: SharedArrayBuffer) {
    this.head = new Int32Array(buffer, 0, WORDS);
    this.slots = new Slots(buffer);
  }
  /** Returns false if the worker is so far behind that the event is lost. Keys may use more of the ring than movements, so none gets stuck. */
  send(event: number): boolean {
    const w = Atomics.load(this.head, WRITE);
    if (((w - Atomics.load(this.head, READ)) | 0) >= ((event >>> 28 & 14) === 2 ? RING / 2 : RING)) return false;
    Atomics.store(this.head, HEAD + (w & (RING - 1)), event);
    Atomics.store(this.head, WRITE, (w + 1) | 0);
    return true;
  }
  pause(on: boolean) {
    Atomics.store(this.head, PAUSED, on ? 1 : 0);
    Atomics.add(this.head, WAKE, 1);
    Atomics.notify(this.head, WAKE);
  }
  /** Time of the game in microseconds, 32 bits */
  time() { return Atomics.load(this.head, NOW); }
  /** The newest picture, or null if it is the one from the last call. */
  picture(): Picture | null {
    const now = realTime(), passed = (now - Atomics.exchange(this.head, DRAWN, now)) | 0, period = Atomics.load(this.head, PERIOD);
    if (passed > 0 && passed < 50_000) Atomics.store(this.head, PERIOD, period ? period + ((passed - period) >> 4) : passed);
    if (!(Atomics.load(this.head, MIDDLE) & FRESH)) return null;
    this.front = Atomics.exchange(this.head, MIDDLE, this.front) & 3;
    const [width = 0, height = 0] = this.slots.size(this.front);
    return { width, height, palette: this.slots.palette(this.front), pixels: this.slots.pixels(this.front, bytes(width, height)) };
  }
}

/** The game may be this far ahead of the real time (ms) before it waits. */
const AHEAD = 2;
/** If it is further behind than this, it goes on from where it is instead of hurrying. */
const BEHIND = 100;
/** The time of the game moves by at most this much (ms) for each picture, to stay between two looks of the page. */
const NUDGE = 0.2;

export class WorkerSide {
  private readonly head: Int32Array;
  private readonly slots: Slots;
  private back = 2;
  /** real time minus time of the game */
  private origin = NaN;
  constructor(buffer: SharedArrayBuffer) {
    this.head = new Int32Array(buffer, 0, WORDS);
    this.slots = new Slots(buffer);
  }
  present(width: number, height: number, pixels: Uint8Array, palette: Uint8Array) {
    this.slots.size(this.back).set([width, height]);
    this.slots.palette(this.back).set(palette);
    this.slots.pixels(this.back, bytes(width, height)).set(pixels);
    this.back = Atomics.exchange(this.head, MIDDLE, this.back | FRESH) & 3;
    this.meetPage();
  }
  /** Where the screen has about as many pictures in a second as the game, a picture that comes just when the page looks would
   *  sometimes be too late and then be replaced by the next. So it should come in the middle between two looks. */
  private meetPage() {
    const period = Atomics.load(this.head, PERIOD);
    const since = (realTime() - Atomics.load(this.head, DRAWN)) | 0;
    if (period < 14_000 || period > 19_000 || since < 0 || since > period) return;
    const late = (period / 2 - since) / 1000;
    this.origin += Math.max(-NUDGE, Math.min(NUDGE, late / 10));
  }
  /** The next event, or null. */
  poll(): number | undefined {
    const r = Atomics.load(this.head, READ);
    if (r === Atomics.load(this.head, WRITE)) return undefined;
    const event = Atomics.load(this.head, HEAD + (r & (RING - 1)));
    Atomics.store(this.head, READ, (r + 1) | 0);
    return event;
  }
  /** The game has reached this time (ms). Returns when it is about that time. */
  sync(time: number) {
    Atomics.store(this.head, NOW, (time * 1000) >>> 0 | 0);
    for (;;) {
      const wake = Atomics.load(this.head, WAKE);
      if (Atomics.load(this.head, PAUSED)) { Atomics.wait(this.head, WAKE, wake); this.origin = NaN; continue; }
      const now = performance.now();
      const ahead = time - (now - this.origin);
      if (!(ahead > -BEHIND)) { this.origin = now - time; return; }
      if (ahead <= AHEAD) return;
      Atomics.wait(this.head, WAKE, wake, ahead - AHEAD / 2);
    }
  }
  /** The speaker changes at this time (ms). */
  tone(time: number, divisor: number) {
    const w = Atomics.load(this.head, TONE_WRITE), at = HEAD + RING + 2 * (w & (TONES - 1));
    Atomics.store(this.head, at, (time * 1000) >>> 0 | 0);
    Atomics.store(this.head, at + 1, divisor);
    Atomics.store(this.head, TONE_WRITE, (w + 1) | 0);
  }
}

/** What the sound needs; it reads the buffer in its own thread. */
export class SoundSide {
  private readonly head: Int32Array;
  private read: number;
  constructor(buffer: SharedArrayBuffer) {
    this.head = new Int32Array(buffer, 0, WORDS);
    this.read = Atomics.load(this.head, TONE_WRITE);
  }
  /** time of the game in microseconds, 32 bits */
  now() { return Atomics.load(this.head, NOW); }
  /** The divisor of the next change if that is not later than `time`. */
  next(time: number): number | undefined {
    const w = Atomics.load(this.head, TONE_WRITE);
    if (((w - this.read) | 0) > TONES) this.read = (w - TONES) | 0;       // the oldest changes are overwritten
    if (this.read === w) return undefined;
    const at = HEAD + RING + 2 * (this.read & (TONES - 1));
    if (((Atomics.load(this.head, at) - time) | 0) > 0) return undefined;
    this.read = (this.read + 1) | 0;
    return Atomics.load(this.head, at + 1);
  }
}
