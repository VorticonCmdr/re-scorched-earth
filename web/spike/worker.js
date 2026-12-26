onmessage = (e) => {
  const i32 = new Int32Array(e.data, 0, 1024), px = new Uint8Array(e.data, 4096);
  let frame = 0, next = performance.now(), worst = 0;
  for (;;) { // never returns
    next += 1000 / 60;
    for (;;) {
      const left = next - performance.now();
      if (left <= 0) break;
      Atomics.wait(i32, 5, 0, left);
      Atomics.add(i32, 3, 1);
    }
    worst = Math.max(worst, performance.now() - next);
    Atomics.store(i32, 4, Math.round(worst * 1000));
    Atomics.store(i32, 1, Atomics.load(i32, 0));
    px.fill(++frame & 255);
    Atomics.store(i32, 2, frame);
    if (frame % 60 === 0) postMessage({ name: 'F' + (frame % 600), data: new Uint8Array([frame & 255]) });
  }
};
