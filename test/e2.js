"use strict";

const MDBX = require('../../node-mdbx');
const db = new MDBX({
  path: 'e2',
  maxDbs: 1,
  syncMode: 'safeNoSync',
  readOnly: false,
  pageSize: 4096,
  keyMode: 'string',
  valueMode: 'string',
});

try {
  const v1 = "some-value";
  const k1 = "key1";
  const k2 = "key2";
  const v2 = "some-value-2";

  console.log(db.version());

  const count = 100000;
  for (let i = 0; i < count; i++) {
    db.transact(txn => {
      const dbi = txn.getDbi('main');
      dbi.put(`key_${i}`, `value_${i}`);
    });
  }

  setTimeout(() => {
    for (let i = 0; i < count; i++) {
      db.transact(txn => {
        const dbi = txn.getDbi('main');
        dbi.put(`key_${i}`, `value_${i}`);
      });
    }
  }, 10000);  
  
} catch (e) {
  console.error('Error during transaction:', e);
}
