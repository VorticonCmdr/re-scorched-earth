/** The PC speaker: a square wave that follows the timer chip of the game with a short delay. */
import { SoundSide } from './shared';

declare const sampleRate: number;
declare class AudioWorkletProcessor { readonly port: MessagePort }
declare function registerProcessor(name: string, type: new (options: { processorOptions: SharedArrayBuffer }) => AudioWorkletProcessor): void;

const CLOCK = 1193182;
const LATENCY = 40_000;               // microseconds behind the game
const DRIFT = 30_000;
const LOWEST = CLOCK / 18_000;        // shorter periods cannot be heard

registerProcessor('speaker', class extends AudioWorkletProcessor {
  private readonly side: SoundSide;
  private time = 0;                   // microseconds, 32 bits
  private rest = 0;                   // and the part below one
  private divisor = 0;
  private phase = 0;                  // of the period, 0 to 1
  private level = 0;                  // moves softly between sound and silence
  constructor(options: { processorOptions: SharedArrayBuffer }) {
    super();
    this.side = new SoundSide(options.processorOptions);
    this.time = (this.side.now() - LATENCY) | 0;
  }
  process(_: unknown, outputs: Float32Array[][]) {
    const out = outputs[0]?.[0];
    if (!out) return true;
    const off = (this.side.now() - LATENCY - this.time) | 0;
    if (Math.abs(off) > DRIFT) this.time = (this.time + off) | 0;           // the game was stopped, or went on
    const step = 1e6 / sampleRate;
    for (let i = 0; i < out.length; i++) {
      this.rest += step;
      this.time = (this.time + Math.floor(this.rest)) | 0;
      this.rest %= 1;
      for (let d = this.side.next(this.time); d !== undefined; d = this.side.next(this.time)) {
        if (d && !this.divisor) this.phase = 0;
        this.divisor = d;
      }
      const on = this.divisor > LOWEST, inc = on ? CLOCK / this.divisor / sampleRate : 0;
      this.phase = (this.phase + inc) % 1;
      // the edges take one sample more than they should: without the overtones that would sound wrong (polyBLEP)
      const edge = (t: number) => t < inc ? 2 * t / inc - (t / inc) ** 2 - 1 : t > 1 - inc ? ((t - 1) / inc) ** 2 + 2 * (t - 1) / inc + 1 : 0;
      const wave = on ? (this.phase < 0.5 ? 1 : -1) + edge(this.phase) - edge((this.phase + 0.5) % 1) : 0;
      this.level += ((on ? 1 : 0) - this.level) * 0.5;
      out[i] = wave * this.level;
    }
    return true;
  }
});
