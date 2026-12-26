// fetch() for a test: a watch that is there but does not answer, as one that hangs, is an error after a while. Without a
// limit that takes five minutes, for each request.
export class NoAnswer extends Error {}

// The limit is for the whole answer. Reading it fails with a TimeoutError when the watch stops in the middle.
export async function fetchWithin(ms, address, options = {}) {
  try {
    return await fetch(address, { ...options, signal: AbortSignal.timeout(ms) });
  } catch (error) {
    if (error.name !== 'TimeoutError') throw error;
    throw new NoAnswer(`the watch did not answer ${options.method ?? 'GET'} ${new URL(address).pathname} within ${ms / 1000} s`);
  }
}
