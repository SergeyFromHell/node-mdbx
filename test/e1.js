"use strict";

const v8 = require("v8");
const u = require("./unit");

const MAX_ITEMS = 60000;

const MDBX = require('node-mdbx');
const db = new MDBX({
  // path to DB directory
  path: '/tmp/test_db',

  // maximum number of inner Dbis (default is 1)
  maxDbs: 5,

  // trade-off for speed and durability
  //syncMode: 'safeNoSync',
  syncMode: 'durable',

  // Read-only mode (default is false)
  readOnly: false,

  // Page size (default is 4096)
  //pageSize: 65536,
  pageSize: 4096,

  // Key convert mode. Possible values:
  // 'string' (default) - all returned keys will be auto-converted from buffer to string
  // 'buffer' - returned keys will remain buffers
  //keyMode: 'string',
  keyMode: 'buffer',

  // Value convert mode. Possible values:
  // 'string' - all returned values will be auto-converted from buffer to string
  // 'buffer' (default) - returned values will remain buffers
  valueMode: 'buffer',
});

// console.log('mark 2', result);

const FIELDS = [];

function do_test_trans1() {
  console.log('mark 1');

  // const value = {
  //    "method": { "name": "perform" }
  //  };

  const value = {"method": { "name": "perform" }, "server": { "id": 101 }, "payload": {
      "deal": 204930674, "login": 37022282, "dealer": 0,
      "order": 247508997, "action": 1, "entry": 1, "digits": 5, "digits_currency": 2, "symbol": "AUDCHF", "price": 0.6758,
      "volume": 100, "profit": 0.04, "storage": 0, "commission": 0, "position": 247495074, "comment": "", "time_msc": 1630571091446,
      "reason": 1
    }, "mt5_account": {
      "login": 37022282, "currency": "USD", "currency_digits": 2, "balance": 78774.12,
      "margin_free": 76175.95, "margin_leverage": 2000, "equity": 76602.74, "equity_usd": 76602.74
    },
    "mt5_position": {
      "login": 37022282, "action": 0, "digits": 5, "digits_currency": 2, "contract_size": 0, "position": 247495074,
      "time_create_msc": 0, "time_update_msc": 0, "price_open": 0, "price_current": 0, "price_sl": 0, "price_tp": 0, "volume": 0,
      "profit": 0, "storage": 0, "rate_profit": 1.092801, "rate_margin": 0, "dealer": 0, "activation_mode": 0, "activation_time": 0,
      "activation_price": 0, "activation_flags": 0, "reason": 1
    }
  };

  const result = db.transact(txn => {
    const dbi = txn.getDbi('main');

    // working with dbi

    const v = v8.serialize(value);

    for (let item = 0; item < MAX_ITEMS; item++) {
      //const key = 'key' + item.toString();
      const key = Buffer.from('key' + item.toString(), 'utf8');
      
      dbi.xPut(key, v);
      let x = dbi.xGet(key);

    }

    console.log('transaction finished');

    // returned value will be passed as a result of .transact call:
    return 'someresult';
  });

  console.log('mark 2', result);
}

try {
  let start = Date.now();
  do_test_trans1();
  
  let end = Date.now();
  console.log(`Transaction took ${end - start} ms`);
} catch (e) {
  console.error('Error during transaction:', e);
}
