import workletUrl from './speaker.worklet.ts?worker&url';

/** Call it from a click: browsers allow no sound before. `volume` goes from 0 to 1. */
export async function startSound(buffer: SharedArrayBuffer, volume: number) {
  const ctx = new AudioContext({ latencyHint: 'interactive' });
  await ctx.audioWorklet.addModule(workletUrl);
  const speaker = new AudioWorkletNode(ctx, 'speaker', { numberOfInputs: 0, outputChannelCount: [1], processorOptions: buffer });
  const gain = new GainNode(ctx, { gain: volume });
  speaker.connect(gain).connect(ctx.destination);
  return {
    setVolume: (v: number) => { gain.gain.value = v; },
    pause: (on: boolean) => { void (on ? ctx.suspend() : ctx.resume()); },
    stop: () => { void ctx.close(); },
  };
}
