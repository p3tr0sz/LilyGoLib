// Which blocks count as the simulator's own (program_blocks.mjs).
import assert from 'node:assert/strict';
import { test } from 'node:test';
import { ownBlocks } from './program_blocks.mjs';

const START = '0x7ff8 (dyld) start | 0x10a1 (program) main';
const MALLOC = '0x7ff9 (libc++abi.dylib) operator new(unsigned long) | 0x10b (no_room.dylib) limited_malloc'
  + ' | 0x7ffa (libsystem_malloc.dylib) _malloc';

test('blocks count for the function that asked, whatever is between it and malloc', () => {
  const report = ['Process: program [1]', '----',
    `2 calls for 1344 bytes: ${START} | 0x10a2 (program) slide_in(_lv_obj_t*) | ${MALLOC}`,
    `1 call for 672 bytes: ${START} | 0x10a9 (program) slide_in(_lv_obj_t*) | 0x7ffa (libsystem_malloc.dylib) _malloc`].join('\n');
  assert.deepEqual(ownBlocks(report), { 'slide_in(_lv_obj_t*), 672 bytes': 3 });
});

test('a vector counts for who has it', () => {
  const report = `1 call for 64 bytes: ${START} | 0x10a2 (program) RowList::show(unsigned long)`
    + ` | 0x10a3 (program) void* std::__1::__libcpp_operator_new[abi:ne200100]<int>(unsigned long) | ${MALLOC}`;
  assert.deepEqual(ownBlocks(report), { 'RowList::show(unsigned long), 64 bytes': 1 });
});

test('blocks of the system are not the program\'s, though it called the system', () => {
  assert.deepEqual(ownBlocks(`6 calls for 2208 bytes: ${START} | 0x7ffb (com.apple.Metal) -[MTLBuffer init] | ${MALLOC}`), {});
});
