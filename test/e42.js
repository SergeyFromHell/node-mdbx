"use strict";

const MDBX = require('../lib/nativemou.js');
const { CppMdbx } = MDBX;
const db = new CppMdbx({
  path: 'e42',
  maxDbs: 1,
  syncMode: 'safeNoSync',
  readOnly: false,
  keyMode: 'string',
});

try {
  console.log(db.version());

  const count = 100000;

  db.beginTransaction();
  for (let i = 0; i < count; i++) {
    const dbi = db.getDbi('main');
    dbi.put(`key_${i}`, `value_${i}`);

    if (i % 10000 === 0) {
      db.commitTransaction();
      db.beginTransaction();
    }
  }
  db.commitTransaction();
  
} catch (e) {
  console.error('Error during transaction:', e);
}
