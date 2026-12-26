// Prints nanoseconds for each operation (with loading and storing). Node has the engine of Chrome.
import { repeat } from '../../target/speed/scorch_speed.js';
const N = 200000;
for (const what of ['load', 'add', 'mul', 'div', 'sqrt', 'sin', 'tan', 'atan', 'ln']) {
  repeat(what, N);
  const t = performance.now(); repeat(what, N);
  console.log(what.padEnd(5), ((performance.now() - t) * 1e6 / N).toFixed(0).padStart(6), 'ns');
}
