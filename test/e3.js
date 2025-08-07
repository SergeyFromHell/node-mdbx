"use strict";

const MDBX = require('../lib/nativemou.js');
const { MDBX_Env } = MDBX;

try {
    const db = new MDBX_Env({});
    console.log(db.version());
} catch (e) {
    console.error(e);
}