# **node-mdbx**
This module contains [libmdbx](https://gitflic.ru/project/erthink/libmdbx) bindings.

MDBX is a fork of well-known LMDB embeddable database. It contains various fixes and improvements.
See [libmdbx](https://gitflic.ru/project/erthink/libmdbx) for details.

**Note**: This version features an updated DBI API with Array-like methods (`forEach`, `keys`, `shift`, `pop`, `stat`) for easier database manipulation, replacing traditional cursor-based operations.

Warning! For the moment, the MDBX version used here is outdated and does not contain latest fixes and enhancements.

Supported platforms:
- Linux
- Windows

## Requirements

On Linux:
- CMake
- gcc

On Windows:
- [CMake](https://cmake.org/download/)
- [Build tools for Visual Studio 2019](https://visualstudio.microsoft.com/thank-you-downloading-visual-studio/?sku=BuildTools&rel=16)

## Installation

```bash
npm install node-mdbx
```

## Usage
See [API](#api) for details. For a comprehensive example using the new Array-like methods, see [example_array_methods.js](example_array_methods.js).

```js
const MDBX = require('node-mdbx');
const db = new MDBX({
  // path to DB directory
  path: '/tmp/test_db',
  
  // maximum number of inner Dbis (default is 1)
  maxDbs: 5,

  // trade-off for speed and durability
  syncMode: 'safeNoSync',
  
  // Read-only mode (default is false)
  readOnly: false,
  
  // Page size (default is 4096)
  pageSize: 65536,
  
  // Key convert mode. Possible values:
  // 'string' (default) - all returned keys will be auto-converted from buffer to string
  // 'buffer' - returned keys will remain buffers
  keyMode: 'string',

  // Value convert mode. Possible values:
  // 'string' - all returned values will be auto-converted from buffer to string
  // 'buffer' (default) - returned values will remain buffers
  valueMode: 'buffer',
});

// All database operations should be enclosed inside transaction with transact method.
// It accepts *sync* function as only parameter. Nested calls are possible
// (but commit/rollback mechanics will only work at top-level .transact call).

const result = db.transact(txn => {
  const dbi = txn.getDbi('main');
  
  // working with dbi
  
  dbi.put('key', 'value');

  // Buffer.isBuffer(value) == true && String(value) == 'value'
  const value = dbi.get('key');
  
  // true
  dbi.has('key');
  
  dbi.del('key');
  
  // false
  dbi.has('key');
  
  // undefined
  dbi.get('key')
  
  // Add some test data
  dbi.put('apple', 'fruit');
  dbi.put('banana', 'fruit');
  dbi.put('carrot', 'vegetable');
  
  // Use new array-like methods
  console.log('All keys:', dbi.keys()); // ['apple', 'banana', 'carrot']
  
  // Iterate through all items
  dbi.forEach((key, value, index) => {
    console.log(`${index}: ${key} = ${value}`);
  });
  
  // Get database statistics
  const stats = dbi.stat();
  console.log(`Database has ${stats.entries} entries`);
  
  // Remove first and last items (like Array.shift() and Array.pop())
  const first = dbi.shift(); // {key: 'apple', value: 'fruit'}
  const last = dbi.pop();    // {key: 'carrot', value: 'vegetable'}
  
  // returned value will be passed as a result of .transact call:
  return 'someresult';
});

// There is also an async version of transact: asyncTransact.
// It accepts *async* function as only parameter. 
// asyncTransact call queues execution of passed action until no transaction is active.

// Warning 1: Remember that during action execution other transactions cannot be processed,
//   so action should be as fast as possible.

// Warning 2: Deadlock will be created with await of nested asyncTransact call. To overcome it:
//   1. Don't use such a nested calls, or
//   2. Don't wait (asynchronously, directly or indirectly) on nested asyncTransact calls within
// initial asyncTransact call stack.

async function dbExample() {
  await db.asyncTransact(async txn => {
    const dbi = txn.getDbi('main');
    
    // do something with dbi
    // can use async calls
  });
}
```

## API

- [class `MDBX`](#class-mdbx)
- [class `DBI`](#class-dbi)
- [class `TXN`](#class-txn)

# class *MDBX*

- [new MDBX()](#new-mdbxoptions)
- [MDBX#transact()](#transactaction)
- [MDBX#asyncTransact()](#asynctransactaction)
- [MDBX#close()](#close)
- [MDBX#closed](#closed)
- [MDBX#hasTransaction()](#hastransaction)
- [MDBX#clearDb()](#static-cleardbpath)

### new MDBX(*options*)
Creates or opens MDBX database. Accepts `options` object.
- `options.path` - database directory path (required)
- `options.readOnly` - if true, then opens in read-only mode (default: false)
- `options.maxDbs` - maximum number of inner Dbis (default: 1)
- `options.pageSize` - page size (default: 4096)
- `options.keyMode` - key mode:
  * 'string' - all key-returning methods convert keys from buffer to string (default)
  * 'buffer' - no key conversion
- `options.valueMode` - value mode:
  * 'string' - all value-returning methods convert value from buffer to string
  * 'buffer' - no value conversion (default)
- `options.syncMode` - sync mode (ordered by decreasing safety):
  * 'durable' (default) - durable sync mode (MDBX_SYNC_DURABLE)
  * 'noMetaSync' - no meta sync on commit (MDBX_NOMETASYNC)
  * 'safeNoSync' - don't sync anything but keep previous steady commits (MDBX_NOMETASYNC + MDBX_SAFE_NOSYNC)
  * 'unsafe' (fastest) - don't sync anything and wipe previous steady commits (MDBX_NOMETASYNC + MDBX_UTTERLY_NOSYNC)
  See https://libmdbx.dqdkfa.ru/group__sync__modes.html for details.

### .transact(*action*)
Executes *syncronous* action inside transaction. If transaction is already active, then uses it.
*action* has single parameter *txn* - current transaction. *txn* should be used to get dbis and
do data manipulations.
Rollbacks on error (only for top-level .transact call). Returns the returned value of action call.

### .asyncTransact(*action*)
Executes *async* action inside transaction. Queues execution if needed.
*Warning! Avoid nested .asyncTransact awaits as it could lead to a deadlock!*

### .close()
Closes the database.

### .closed
Has true value if database has been closed.

### .hasTransaction()
Returns true if there is a transaction active.

### static clearDb(*path*)
Deletes whole database by it's directory path.
*Database should not be opened in any process!*

# class *TXN*
- [TXN#getDbi()](#getdbiname)
- [TXN#clearDbi()](#cleardbiname-remove)

### .getDbi(*name*)
Opens and returns DBI of a given name (null or empty string - open main/default dbi).
Don't reuse DBI or TXN objects between different transactions. Storing them for later use
is undefined behaviour.
Remember that the maximum number of dbis *maxDbs* greater than 1 should be specified to MDBX constructor at
database creation time to use dbis other than the default one (*name* == null). Otherwise, an error will occur:
"MDBX_DBS_FULL: Too many DBI-handles (maxdbs reached)".

### .clearDbi(*name*, *remove*)
Clears (*remove* == false) or removes (*remove* == true) dbi with name *name*.
If *remove* == true than all corresponding dbi objects will be invalidated. To recreate dbi
with the same name, one should use .getDbi(*name*) afterwards.

# class *DBI*

The DBI class provides methods for database operations. This implementation focuses on high-level Array-like methods for easier data manipulation, replacing traditional cursor-based iteration.

- [DBI#put()](#putkey-value)
- [DBI#get()](#getkey)
- [DBI#has()](#haskey)
- [DBI#del()](#delkey)
- [DBI#forEach()](#foreachcallback)
- [DBI#stat()](#stat)
- [DBI#keys()](#keys)
- [DBI#shift()](#shift)
- [DBI#pop()](#pop)

### .put(*key*, *value*)
Set value of a key. Key and value should be Buffer or string.

### .get(*key*)
Get value of a *key*. Returns Buffer (or string, if 'string' valueMode is used) with it's value if such a key exists. Returns undefined otherwise.

### .has(*key*)
Returns true if *key* exists. Returns false otherwise.

### .del(*key*)
Deletes *key*.

### .forEach(*callback*)
Iterates through all key-value pairs in the database and calls the provided callback function for each pair.
The callback receives three parameters: `(key, value, index)`.
- `key` - the key (Buffer or string, depending on keyMode)
- `value` - the value (Buffer or string, depending on valueMode)  
- `index` - the zero-based index of the current iteration

If the callback returns `false`, the iteration stops early.

Example:
```js
dbi.forEach((key, value, index) => {
  console.log(`${index}: ${key} = ${value}`);
  // Return false to stop iteration early
  if (index >= 10) return false;
});
```

### .stat()
Returns database statistics as an object with the following properties:
- `pageSize` - page size in bytes
- `depth` - depth of the B-tree
- `branchPages` - number of internal (branch) pages
- `leafPages` - number of leaf pages
- `overflowPages` - number of overflow pages
- `entries` - number of data items
- `modTxnId` - ID of the last used transaction

Example:
```js
const stats = dbi.stat();
console.log(`Database has ${stats.entries} entries using ${stats.leafPages} leaf pages`);
```

### .keys()
Returns an array of all keys in the database. Keys are returned in lexicographical order.
The return type depends on the keyMode setting ('string' or 'buffer').

Example:
```js
const allKeys = dbi.keys();
console.log(`Found ${allKeys.length} keys:`, allKeys);
```

### .shift()
Removes and returns the first (smallest lexicographically) key-value pair from the database.
Returns an object with `key` and `value` properties, or `undefined` if the database is empty.
This is similar to `Array.prototype.shift()`.

Example:
```js
const firstItem = dbi.shift();
if (firstItem) {
  console.log(`Removed first item: ${firstItem.key} = ${firstItem.value}`);
} else {
  console.log('Database is empty');
}
```

### .pop()
Removes and returns the last (largest lexicographically) key-value pair from the database.
Returns an object with `key` and `value` properties, or `undefined` if the database is empty.
This is similar to `Array.prototype.pop()`.

Example:
```js
const lastItem = dbi.pop();
if (lastItem) {
  console.log(`Removed last item: ${lastItem.key} = ${lastItem.value}`);
} else {
  console.log('Database is empty');
}
```

## Array-like Methods Usage Example

The new Array-like methods provide a more intuitive way to work with MDBX databases, eliminating the need for manual cursor management:

```js
const MDBX = require('node-mdbx');
const db = new MDBX({
  path: '/tmp/array_example',
  keyMode: 'string',
  valueMode: 'string'
});

db.transact(txn => {
  const dbi = txn.getDbi('main');
  
  // Add some data
  dbi.put('apple', 'fruit');
  dbi.put('banana', 'fruit');
  dbi.put('carrot', 'vegetable');
  
  // Get all keys (replaces manual cursor iteration)
  console.log('All keys:', dbi.keys());
  // Output: ['apple', 'banana', 'carrot']
  
  // Iterate through all items (replaces cursor-based loops)
  dbi.forEach((key, value, index) => {
    console.log(`${index}: ${key} is a ${value}`);
  });
  
  // Get database statistics
  const stats = dbi.stat();
  console.log(`Database contains ${stats.entries} items`);
  
  // Remove first and last items (queue/stack operations)
  const first = dbi.shift();
  console.log(`Removed first: ${first.key} = ${first.value}`);
  
  const last = dbi.pop();
  console.log(`Removed last: ${last.key} = ${last.value}`);
  
  console.log('Remaining keys:', dbi.keys());
});
```

## API Changes

This version introduces a simplified, high-level API for database operations:

**Removed methods** (cursor-based):
- `dbi.first()` - use `dbi.keys()[0]` or `dbi.shift()` for first element
- `dbi.last()` - use `dbi.keys().slice(-1)[0]` or `dbi.pop()` for last element  
- `dbi.next(key)` - use `dbi.forEach()` or `dbi.keys()` for iteration
- `dbi.prev(key)` - use `dbi.forEach()` or `dbi.keys()` for iteration
- `dbi.lowerBound(key)` - use `dbi.keys().filter()` or custom logic

**New methods** (Array-like):
- `dbi.forEach(callback)` - iterate through all key-value pairs
- `dbi.keys()` - get array of all keys
- `dbi.stat()` - get database statistics
- `dbi.shift()` - remove and return first element
- `dbi.pop()` - remove and return last element

These changes provide a more intuitive and JavaScript-native way to work with MDBX databases.


