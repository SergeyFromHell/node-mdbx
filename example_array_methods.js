"use strict";

const MDBX = require('./lib/nativemou.js');
const { CppMdbx } = MDBX;

// Example demonstrating new Array-like methods: forEach, stat, keys, shift, pop
function arrayMethodsExample() {
    const db = new CppMdbx({
        path: 'array_methods_example',
        maxDbs: 1,
        syncMode: 'safeNoSync',
        readOnly: false,
        keyMode: 'string',
        valueMode: 'string'
    });

    // Helper to wrap operations in transactions
    db.transact = (fn) => {
        try {
            db.beginTransaction();
            const rc = fn(db);
            db.commitTransaction();
            return rc;
        } catch (error) {
            db.abortTransaction();
            throw error;
        };
    }

    try {
        console.log('MDBX Version:', db.version());
        console.log('='.repeat(50));

        const dbi = db.getDbi('fruits');

        // Add some sample data
        console.log('Adding sample data...');
        db.transact(() => {
            dbi.put('apple', 'red fruit');
            dbi.put('banana', 'yellow fruit');
            dbi.put('cherry', 'small red fruit');
            dbi.put('date', 'sweet dried fruit');
            dbi.put('elderberry', 'dark purple berry');
        });

        // Demonstrate new methods
        db.transact(() => {
            console.log('\n1. keys() method:');
            const allKeys = dbi.keys();
            console.log('All keys:', allKeys);
            
            console.log('\n2. stat() method:');
            const stats = dbi.stat();
            console.log('Database statistics:', {
                entries: stats.entries,
                pageSize: stats.pageSize,
                leafPages: stats.leafPages,
                depth: stats.depth
            });
            
            console.log('\n3. forEach() method:');
            console.log('Iterating through all items:');
            dbi.forEach((key, value, index) => {
                console.log(`  ${index}: ${key} = ${value}`);
                // Stop after 3 items to demonstrate early termination
                if (index >= 2) {
                    console.log('  (stopping early...)');
                    return false;
                }
            });
            
            console.log('\n4. shift() method (remove first item):');
            const firstItem = dbi.shift();
            console.log('Removed first item:', firstItem);
            console.log('Keys after shift:', dbi.keys());
            
            console.log('\n5. pop() method (remove last item):');
            const lastItem = dbi.pop();
            console.log('Removed last item:', lastItem);
            console.log('Keys after pop:', dbi.keys());
            
            console.log('\n6. Final state:');
            console.log('Remaining entries:', dbi.stat().entries);
            console.log('Remaining keys:', dbi.keys());
        });

        // Demonstrate shift/pop on empty database
        console.log('\n7. Testing shift/pop on empty database:');
        db.transact(() => {
            // Clear remaining data
            const keys = dbi.keys();
            keys.forEach(key => dbi.del(key));
            
            console.log('Database is now empty');
            const emptyShift = dbi.shift();
            const emptyPop = dbi.pop();
            console.log('shift() on empty DB:', emptyShift);
            console.log('pop() on empty DB:', emptyPop);
        });

        console.log('\n' + '='.repeat(50));
        console.log('Example completed successfully!');
        
        db.close();

    } catch (error) {
        console.error('Error during example:', error);
        db.close();
    }
}

// Run the example
arrayMethodsExample();
