'use strict';

const pw = require('./pw');

let passed = 0;
let failed = 0;

function check(cond, msg) {
  if (cond) {
    passed++;
    console.log(`  ✓ ${msg}`);
  } else {
    failed++;
    console.log(`  ✗ ${msg}`);
  }
}

function main() {
  console.log('Running Node.js binding tests...');

  // 1. generate(16) -> string length 16
  const p16 = pw.generate(16);
  check(typeof p16 === 'string' && p16.length === 16, 'generate(16) returns 16-char string');

  // 2. generate(32) -> length 32
  const p32 = pw.generate(32);
  check(typeof p32 === 'string' && p32.length === 32, 'generate(32) returns 32-char string');

  // 3. generate(6, PIN) -> all digits
  const pin = pw.generate(6, pw.PW_FLAG_PIN);
  check(/^\d{6}$/.test(pin), 'generate(6, PW_FLAG_PIN) is all digits');

  // 4. generate(20, NO_SYMBOLS) -> alphanumeric
  const noSym = pw.generate(20, pw.PW_FLAG_NO_SYMBOLS);
  check(/^[A-Za-z0-9]{20}$/.test(noSym), 'generate(20, PW_FLAG_NO_SYMBOLS) is alphanumeric');

  // 5. generate(20, NONE, 3) -> array 3 items
  const list = pw.generate(20, pw.PW_FLAG_NONE, 3);
  check(
    Array.isArray(list) && list.length === 3 && list.every((s) => typeof s === 'string' && s.length === 20),
    'generate(20, PW_FLAG_NONE, 3) returns array of 3 20-char strings'
  );

  // 6. entropy(16) -> 90 < e < 120
  const e = pw.entropy(16);
  check(typeof e === 'number' && e > 90 && e < 120, 'entropy(16) in range (90, 120)');

  // 7. version() -> non-empty
  const v = pw.version();
  check(typeof v === 'string' && v.length > 0, 'version() is non-empty');

  // 8. PasswordGenerator OOP works
  const pg = new pw.PasswordGenerator({ length: 32, noSymbols: true });
  const pgOut = pg.generate();
  check(
    typeof pgOut === 'string' && pgOut.length === 32 && /^[A-Za-z0-9]{32}$/.test(pgOut) && pg.entropy > 150,
    'PasswordGenerator OOP works'
  );

  // 9. generate(0) -> throws error
  let threwZero = false;
  try {
    pw.generate(0);
  } catch (_) {
    threwZero = true;
  }
  check(threwZero, 'generate(0) throws error');

  // 10. generate(300) -> throws error
  let threw300 = false;
  try {
    pw.generate(300);
  } catch (_) {
    threw300 = true;
  }
  check(threw300, 'generate(300) throws error');

  console.log(`\n${passed} passed, ${failed} failed`);
  process.exit(failed === 0 ? 0 : 1);
}

main();
