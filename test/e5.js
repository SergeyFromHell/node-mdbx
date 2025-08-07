"use strict";

const MDBX = require('../lib/nativemou.js');
const { CppMdbx } = MDBX;
const db = new CppMdbx({
    path: 'e5',
    maxDbs: 2,
    syncMode: 'safeNoSync',
    readOnly: false,
    keyMode: 'string',
});

db.transact = (fn) => {
    try {
        db.beginTransaction();
        const rc = fn(db);
        db.commitTransaction();
        return rc;
    } catch (error) {
        db.abortTransaction();
    };
}

function test2_1() {
    try {
        console.log(db.version());

        const dbi1 = db.getDbi('main1');
        const dbi2 = db.getDbi('main2');

        const count = 10;
        for (let i = 0; i < count; i++) {
            db.transact(mdbx => {
                dbi1.put(`key_${i}`, `value1_${i}`);
                dbi2.put(`key_${i}`, `value2_${i}`);
            });
        }

        let k1,k2,v1,v2, s1,s2;        
        for (let i = 0; i < 1000; i++) {
            db.transact(() => {
                dbi1.forEach((key,value,index) => {
                    k1 = key;
                    v1 = value;
                });
                s1 = dbi1.stat();
            });

            db.transact(() => {
                dbi2.forEach((key,value,index) => {
                    k2 = key;
                    v2 = value;
                });
                s2 = dbi2.stat();
            });
        }

        console.log(`main1:  ${k1} = ${v1}`, JSON.stringify(s1));
        console.log(`main2:  ${k2} = ${v2}`, JSON.stringify(s2));

        setTimeout(() => {
            db.close();
            console.log('Database closed successfully.');
        }, 1000);

        setTimeout(() => {
            console.log('finish.');
        }, 2000);

    } catch (e) {
        console.error('Error during transaction:', e);
    }
}

test2_1();