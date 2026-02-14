// Number of sweep counts
// TODO (Exercise 2-1): Choose an appropriate value!
let P = 5;  // 5 ms

// Number of elements in your trace
let K = 5 * 1000 / P;

// Array of length K with your trace's values
let T;

// Value of performance.now() when you started recording your trace
let start;

function record() {
  // Create empty array for saving trace values
  T = new Array(K);

  // Fill array with -1 so we can be sure memory is allocated
  T.fill(-1, 0, T.length);

  // Save start timestamp
  start = performance.now();

  // TODO (Exercise 2-1): Record data for 5 seconds and save values to T.

  // In the Intel Core i7-1260P Processor, the L3 cache acts as the last cache level before data is retrieved from RAM
  const LLC_SIZE = 18874368; // Shared L3 cache size in bytes (18 MB)
  const CACHE_LINE_SIZE = 64; // Intel Core i7-1260P Processor uses a 64-byte cache line size
  const DOUBLE_SIZE = 8; // JavaScript numbers are always stored in 64-bit binary format

  const TOTAL_CACHE_LINES = LLC_SIZE / CACHE_LINE_SIZE;
  const DIGITS_PER_CACHE_LINE = CACHE_LINE_SIZE / DOUBLE_SIZE;

  // Buffer sized to LLC
  const BUFFER = new Float64Array(TOTAL_CACHE_LINES * DIGITS_PER_CACHE_LINE).fill(-1);

  for (let i = 0; i < K; i++) { // Records K values (1 per window)
    let counter = 0;
    let dummyValue = 0;

    start = performance.now();

    do {
      counter++;

      // One full sweep over the LLC-sized buffer
      for (let j = 0; j < TOTAL_CACHE_LINES; j++) {
        dummyValue = BUFFER[j * DIGITS_PER_CACHE_LINE];
      }

    } while (performance.now() - start < P);  // Runs for P milliseconds

    // Saves the sweep count for this window
    T[i] = counter;
  }

  // Once done recording, send result to main thread
  postMessage(JSON.stringify(T));
}

// DO NOT MODIFY BELOW THIS LINE -- PROVIDED BY COURSE STAFF
self.onmessage = (e) => {
  if (e.data.type === "start") {
    setTimeout(record, 0);
  }
};