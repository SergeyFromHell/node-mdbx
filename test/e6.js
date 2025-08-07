"use strict";

const MDBX = require('../lib/nativemou.js');
const { CppMdbx } = MDBX;

try {

  const db1 = new CppMdbx({
    path: 'e42',
    maxDbs: 1,
    syncMode: 'safeNoSync',
    readOnly: false,
    keyMode: 'string',
  });

  const db2 = new CppMdbx({
    path: 'e42',
    maxDbs: 1,
    syncMode: 'safeNoSync',
    readOnly: false,
    keyMode: 'string',
  });
 
  
} catch (e) {
  console.error(e);
}
