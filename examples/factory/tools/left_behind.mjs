// What a closed app leaves behind in LVGL. A widget on a page of the shell, a style that is not reset and a timer are
// blocks of LVGL's memory, so their number grows with every opening (`lvgl_blocks` of GET /api/_dev/resources).
const ASK_EVERY_MS = 50;
const AT_REST = 5;                     // the same answer so many times: nothing slides or is still being built
const GIVE_UP = 40;                    // an app that is open may never rest
const CLOSES_MS = 1500;
const OPENINGS = 3;
const TITLE_BAR = 25, MIDDLE = 220;    // Terminal's keyboard fills the page, so the title bar comes first

// How many blocks LVGL holds when nothing is going on. `state` gives the answer of /api/_dev/resources, which lacks the
// number while the UI thread is busy.
export async function blocksAtRest(state, sleep) {
  let blocks, same = 0;
  for (let i = 0; i < GIVE_UP && same < AT_REST; i++) {
    const now = (await state())?.lvgl_blocks;
    same = now !== undefined && now === blocks ? same + 1 : 1;
    blocks = now;
    await sleep(ASK_EVERY_MS);
  }
  return blocks;
}

async function goBack({ state, swipe, sleep }) {
  for (const y of [TITLE_BAR, MIDDLE, TITLE_BAR]) {
    await swipe(40, y, 470, y);
    for (let waited = 0; waited < CLOSES_MS; waited += ASK_EVERY_MS) {
      if ((await state()).app === '') return true;
      await sleep(ASK_EVERY_MS);
    }
  }
  return false;
}

// More than at any time before, and not only than after the first: blocks kept once and freed later would hide new ones.
const grows = (blocks) => blocks.some((now, i) => now > Math.min(...blocks.slice(0, i)));

// Opens the app a few times like a tap and goes back each time. The fault, or '' for none: whatever it keeps from its
// first opening it may keep, as it does so once.
export async function faultOfApp(watch, name) {
  const { state, launch, sleep } = watch;
  const blocks = [];
  for (let opening = 1; opening <= OPENINGS; opening++) {
    await launch(name);
    if ((await state()).app !== name) return 'it does not open';
    await blocksAtRest(state, sleep);                                   // all of its page is built
    if (!await goBack(watch)) throw new Error(`${name} does not close, so the apps after it were not tried`);
    blocks.push(await blocksAtRest(state, sleep));
  }
  return blocks.every(Number.isInteger) && !grows(blocks) ? '' : `blocks of LVGL after each time: ${blocks.join(', ')}`;
}
