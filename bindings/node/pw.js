'use strict';

const fs = require('fs');
const path = require('path');
const ffi = require('ffi-napi');
const ref = require('ref-napi');

const PW_OK = 0;
const PW_ERR_INVALID_ARG = -1;
const PW_ERR_BUFFER_TOO_SMALL = -2;
const PW_ERR_RNG_FAILED = -3;
const PW_ERR_INTERNAL = -4;

const PW_FLAG_NONE = 0x00;
const PW_FLAG_NO_SYMBOLS = 0x01;
const PW_FLAG_NO_NUMBERS = 0x02;
const PW_FLAG_PIN = 0x04;

function loadLib() {
  let names;
  if (process.platform === 'win32') {
    names = ['pw.dll', 'libpw.dll'];
  } else if (process.platform === 'darwin') {
    names = ['libpw.dylib'];
  } else {
    names = ['libpw.so', 'libpw.so.1', 'libpw.so.1.0.0'];
  }

  const searchDirs = [
    __dirname,
    '/usr/local/lib',
    path.resolve(__dirname, '../../build'),
  ];

  const defs = {
    pw_generate: ['int', [ref.refType(ref.types.char), 'int', 'int', 'int']],
    pw_entropy: ['double', ['int', 'int']],
    pw_version: ['string', []],
  };

  for (const dir of searchDirs) {
    for (const name of names) {
      const fullPath = path.join(dir, name);
      if (fs.existsSync(fullPath)) {
        return ffi.Library(fullPath, defs);
      }
    }
  }

  for (const name of names) {
    try {
      return ffi.Library(name, defs);
    } catch (_) {
      // Try next candidate name via dynamic linker search path
    }
  }

  throw new Error('Cannot find libpw shared library. Build libpw first.');
}

const _lib = loadLib();

function generate(length = 16, flags = PW_FLAG_NONE, count = 1) {
  if (!Number.isInteger(length) || length < 1 || length > 256) {
    throw new RangeError(`length must be 1-256, got ${length}`);
  }
  if (!Number.isInteger(count) || count < 1) {
    throw new RangeError(`count must be >= 1, got ${count}`);
  }

  const buf = Buffer.alloc(length + 1);
  const results = [];

  for (let i = 0; i < count; i++) {
    buf.fill(0);
    const rc = _lib.pw_generate(buf, length, flags, buf.length);
    if (rc !== PW_OK) {
      throw new Error(`pw_generate failed with code ${rc}`);
    }
    const nulIdx = buf.indexOf(0);
    results.push(buf.toString('utf8', 0, nulIdx === -1 ? length : nulIdx));
  }

  return count === 1 ? results[0] : results;
}

function entropy(length = 16, flags = PW_FLAG_NONE) {
  return _lib.pw_entropy(length, flags);
}

function version() {
  return _lib.pw_version();
}

class PasswordGenerator {
  constructor({ length = 16, noSymbols = false, noNumbers = false, pin = false } = {}) {
    this.length = length;
    this.flags = PW_FLAG_NONE;
    if (noSymbols) this.flags |= PW_FLAG_NO_SYMBOLS;
    if (noNumbers) this.flags |= PW_FLAG_NO_NUMBERS;
    if (pin) this.flags |= PW_FLAG_PIN;
  }

  generate(count = 1) {
    return generate(this.length, this.flags, count);
  }

  get entropy() {
    return entropy(this.length, this.flags);
  }
}

module.exports = {
  PW_OK,
  PW_ERR_INVALID_ARG,
  PW_ERR_BUFFER_TOO_SMALL,
  PW_ERR_RNG_FAILED,
  PW_ERR_INTERNAL,
  PW_FLAG_NONE,
  PW_FLAG_NO_SYMBOLS,
  PW_FLAG_NO_NUMBERS,
  PW_FLAG_PIN,
  generate,
  entropy,
  version,
  PasswordGenerator,
};
