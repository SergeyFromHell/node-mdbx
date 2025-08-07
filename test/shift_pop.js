"use strict";

const MDBX = require('../lib/nativemou.js');
const { CppMdbx } = MDBX;
const db = new CppMdbx({
    path: 'test_shift_pop_db',
    maxDbs: 1,
    syncMode: 'safeNoSync',
    readOnly: false,
    keyMode: 'string',
    valueMode: 'string'
});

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

function testShiftPop() {
    try {
        console.log('MDBX версия:', db.version());

        const dbi = db.getDbi('test');

        console.log('Добавляем тестовые данные...');

        // Добавляем несколько записей
        db.transact(() => {
            dbi.put('key1', 'value1');
            dbi.put('key2', 'value2');
            dbi.put('key3', 'value3');
            dbi.put('key4', 'value4');
        });
        
        db.transact(() => {
            console.log('Изначальные ключи:', dbi.keys());

            // Тестируем shift
            console.log('\nТестируем shift():');
            const shiftResult = dbi.shift();
            console.log('Результат shift():', shiftResult);
            console.log('Ключи после shift():', dbi.keys());

            // Тестируем pop
            console.log('\nТестируем pop():');
            const popResult = dbi.pop();
            console.log('Результат pop():', popResult);
            console.log('Ключи после pop():', dbi.keys());

            // Тестируем на пустой базе
            console.log('\nОчищаем оставшиеся данные...');
            while (dbi.keys().length > 0) {
                dbi.shift();
            }

            console.log('Тестируем shift() на пустой базе:');
            const emptyShift = dbi.shift();
            console.log('Результат:', emptyShift);

            console.log('Тестируем pop() на пустой базе:');
            const emptyPop = dbi.pop();
            console.log('Результат:', emptyPop);
        });

        console.log('\nТест завершен!');
        
        setTimeout(() => {
            db.close();
            console.log('База данных закрыта.');
        }, 100);

    } catch (e) {
        console.error('Ошибка во время теста:', e);
        db.close();
    }
}

testShiftPop();
