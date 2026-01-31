const runs = 10;

function measureOneLine() {
  const LINE_SIZE = 16; // 128/sizeof(double) Note that js treats all numbers as double
  let result = [];

  // Fill with -1 to ensure allocation
  const M = new Array(runs * LINE_SIZE).fill(-1);

  for (let i = 0; i < runs; i++) {
    const start = performance.now();
    let val = M[i * LINE_SIZE];
    const end = performance.now();

    result.push(end - start);
  }

  return result;
}

function measureNLines() {
  let result = [];

  // TODO: Exercise 1-1
  const CACHE_LINE_BYTES = 128; // Apple Silicon uses a 128-byte cache line size
  const DOUBLE_BYTES = 8; // JavaScript numbers are always stored in double-precision, 64-bit binary format

  // Since a 128-byte cache line holds 16 elements of an 8-byte data type, the stride should jump 16 elements
  const LINE_SIZE = CACHE_LINE_BYTES / DOUBLE_BYTES;

  // The 10 million line case was excluded because it resulted in an "Array buffer allocation failed" error
  const cacheLinesToMeasure = [1, 10, 100, 1000, 10000, 100000, 1000000];
  const MAX_LINES = Math.max(...cacheLinesToMeasure);

  // A single contiguous buffer large enough to process the measurement of 1 million cache lines
  const BUFFER_SIZE = runs * MAX_LINES * LINE_SIZE;
  const BUFFER = new Float64Array(BUFFER_SIZE).fill(-1);

  for (const numberOfCacheLines of cacheLinesToMeasure) {
    let times = [];
    let val = 0;

    for (let run = 0; run < runs; run++) {
      // The base serves as the stride, with each run allocated enough memory to iterate over 1 million cache lines
      const base = run * MAX_LINES * LINE_SIZE;
      const start = performance.now();

      for (let currentCacheLine = 0; currentCacheLine < numberOfCacheLines; currentCacheLine++) {
        val += BUFFER[base + currentCacheLine * LINE_SIZE];
      }

      const end = performance.now();
      times.push(end - start);
    }

    // Sorts the array and computes the median by averaging the two middle values.
    times.sort((a, b) => a - b); // Sorts the measurements in ascending order
    const mid = runs / 2;
    const median = (times[mid - 1] + times[mid]) / 2;

    result.push(median);
  }

  // The results present the median measurements for accessing various numbers of cache lines,
  // in the same order as cacheLinesToMeasure.
  return result;
}

document.getElementById(
  "exercise1-values"
).innerText = `1 Cache Line: [${measureOneLine().join(", ")}]`;

document.getElementById(
  "exercise2-values"
).innerText = `N Cache Lines: [${measureNLines().join(", ")}]`;

// For the optional exercise
console.log("Hello World!")