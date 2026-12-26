// Phase 0.1/0.2: a worker that never returns to its event loop.
const w = window;
w.result = { isolated: crossOriginIsolated, stored: 0, ready: false };
if (!crossOriginIsolated && 'serviceWorker' in navigator && new URLSearchParams(location.search).has('sw')) {
  await navigator.serviceWorker.register('./sw.js', { scope: './' });
  await navigator.serviceWorker.ready;
  if (!sessionStorage.getItem('reloaded')) { sessionStorage.setItem('reloaded', '1'); location.reload(); }
}
if (crossOriginIsolated) {
  const sab = new SharedArrayBuffer(4096 + 64 * 48);
  const i32 = new Int32Array(sab, 0, 1024), px = new Uint8Array(sab, 4096);
  const db = await new Promise((ok, no) => {
    const r = indexedDB.open('spike', 1);
    r.onupgradeneeded = () => r.result.createObjectStore('files');
    r.onsuccess = () => ok(r.result); r.onerror = () => no(r.error);
  });
  const worker = new Worker(new URL('./worker.js', import.meta.url), { type: 'module' });
  worker.onmessage = (e) => {
    const t = db.transaction('files', 'readwrite');
    t.objectStore('files').put(e.data.data, e.data.name);
    t.oncomplete = () => { w.result.stored++; };
  };
  addEventListener('keydown', () => { Atomics.add(i32, 0, 1); Atomics.notify(i32, 0); });
  const ctx = document.getElementById('c').getContext('2d'), img = ctx.createImageData(64, 48);
  w.stats = () => ({ ...w.result, keysSent: Atomics.load(i32, 0), keysSeen: Atomics.load(i32, 1), frames: Atomics.load(i32, 2),
    waits: Atomics.load(i32, 3), late: Atomics.load(i32, 4) / 1000,
    pixel: ctx.getImageData(5, 5, 1, 1).data[0], shared: px[5 * 64 + 5] });
  (function draw() {
    for (let i = 0; i < px.length; i++) { img.data[i * 4] = px[i]; img.data[i * 4 + 3] = 255; }
    ctx.putImageData(img, 0, 0); requestAnimationFrame(draw);
  })();
  worker.postMessage(sab);
  w.result.ready = true;
}
