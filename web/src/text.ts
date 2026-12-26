import type { Picture } from './shared';

/** The characters of code page 437 from 80h, and the pictures of the first 32. */
const HIGH = 'ÇüéâäàåçêëèïîìÄÅÉæÆôöòûùÿÖÜ¢£¥₧ƒáíóúñÑªº¿⌐¬½¼¡«»░▒▓│┤╡╢╖╕╣║╗╝╜╛┐└┴┬├─┼╞╟╚╔╩╦╠═╬╧╨╤╥╙╘╒╓╫╪┘┌█▄▌▐▀αßΓπΣσµτΦΘΩδ∞φε∩≡±≥≤⌠⌡÷≈°∙·√ⁿ²■\u00a0';
const LOW = ' ☺☻♥♦♣♠•◘○◙♂♀♪♫☼►◄↕‼¶§▬↨↑↓→←∟↔▲▼';
const character = (c: number) => (c < 32 ? LOW[c] : c < 127 ? String.fromCharCode(c) : c === 127 ? '⌂' : HIGH[c - 128]) ?? ' ';
const COLORS = ['#000', '#00a', '#0a0', '#0aa', '#a00', '#a0a', '#a50', '#aaa', '#555', '#55f', '#5f5', '#5ff', '#f55', '#f5f', '#ff5', '#fff'];

/** The text for a screen reader. */
export const plainText = (p: Picture) =>
  Array.from({ length: 25 }, (_, y) => Array.from({ length: 80 }, (_, x) => character(p.pixels[(y * 80 + x) * 2] ?? 32)).join('').trimEnd()).join('\n');

/** The text screen of the PC, in a font of this system: the one of the graphics card is not among the original files. */
export function drawText(canvas: HTMLCanvasElement, ctx: CanvasRenderingContext2D, p: Picture) {
  canvas.width = 1280; canvas.height = 800;
  ctx.font = '26px Menlo, Consolas, "DejaVu Sans Mono", monospace';
  ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
  for (let i = 0; i < 2000; i++) {
    const x = i % 80 * 16, y = Math.floor(i / 80) * 32, attribute = p.pixels[i * 2 + 1] ?? 7;
    ctx.fillStyle = COLORS[attribute >> 4 & 7] ?? '#000';
    ctx.fillRect(x, y, 16, 32);
    ctx.fillStyle = COLORS[attribute & 15] ?? '#aaa';
    ctx.fillText(character(p.pixels[i * 2] ?? 32), x + 8, y + 17);
  }
}
