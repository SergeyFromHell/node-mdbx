"use strict";

const MDBX = require('../lib/nativemou.js');
const { CppMdbx } = MDBX;
const db = new CppMdbx({
  path: 'e4',
  maxDbs: 1,
  syncMode: 'safeNoSync',
  readOnly: false,
  keyMode: 'string',
  pageSize: 256
});

db.transact = (fn) => {
    try {
        db.beginTransaction();
        const rc = fn(db);
        db.commitTransaction();
        return rc;
    } catch(error) {
      db.abortTransaction();
    };
}


try {
  console.log(db.version());

  const count = 10000;
  for (let i = 0; i < count; i++) {
    db.transact(mdbx => {
      const dbi = mdbx.getDbi('main');
      dbi.put(`key_${i}`, `value_${i}`);
      if (i % 1000 === 0) {
        console.log(`Inserted ${i} records`);
      }
    });
  }
  
} catch (e) {
  console.error('Error during transaction:', e);
}
