import { isText, type PageSide } from './shared';
import { drawText, plainText } from './text';

/** Shows the newest picture of the worker in every animation frame. */
export function showPictures(canvas: HTMLCanvasElement, side: PageSide, words: HTMLElement, signal: AbortSignal) {
  const ctx = canvas.getContext('2d', { alpha: false });
  if (!ctx) throw new Error('This browser has no 2D canvas');
  let image = ctx.createImageData(canvas.width, canvas.height);
  const colors = new Uint32Array(256);
  const draw = () => {
    if (signal.aborted) return;
    requestAnimationFrame(draw);
    canvas.dataset.time = String(side.time());                      // this and `frames` are for the tests
    const p = side.picture();
    if (!p) return;
    canvas.dataset.frames = String(Number(canvas.dataset.frames ?? 0) + 1);
    const text = isText(p) ? plainText(p) : '';
    if (words.textContent !== text) words.textContent = text;       // for screen readers
    if (isText(p)) { drawText(canvas, ctx, p); image = ctx.createImageData(1, 1); return; }
    if (p.width !== image.width || p.height !== image.height || p.width !== canvas.width || p.height !== canvas.height) {
      canvas.width = p.width; canvas.height = p.height;
      image = ctx.createImageData(p.width, p.height);
    }
    const c8 = (i: number) => { const v = p.palette[i] ?? 0; return v << 2 | v >> 4; };
    for (let i = 0; i < 256; i++) colors[i] = (0xff000000 | c8(i * 3 + 2) << 16 | c8(i * 3 + 1) << 8 | c8(i * 3)) >>> 0;
    const out = new Uint32Array(image.data.buffer);
    for (let i = 0; i < out.length; i++) out[i] = colors[p.pixels[i] ?? 0] ?? 0;
    ctx.putImageData(image, 0, 0);
  };
  requestAnimationFrame(draw);
}
