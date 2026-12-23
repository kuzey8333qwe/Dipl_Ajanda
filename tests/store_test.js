// web/store.js'i sahte depoyla sınar:  node tests/store_test.js
'use strict';
const assert = require('node:assert/strict');
const { createStore, STORE_KEY, BACKUP_KEY } = require('../web/store.js');

function fakeStorage(initial = {}) {
    const items = new Map(Object.entries(initial));
    return {
        items,
        full: false,
        getItem: (key) => (items.has(key) ? items.get(key) : null),
        setItem(key, value) {
            if (this.full) throw new Error('QuotaExceededError');
            items.set(key, String(value));
        },
    };
}

// Sahte çekirdek: "geçerli" kayıt 'v:' ile başlar.
function open(storage) {
    const core = { data: 'v:boş' };
    const store = createStore(() => storage);
    const result = store.open((raw) => {
        if (!raw.startsWith('v:')) return false;
        core.data = raw;
        return true;
    }, () => core.data);
    return { core, store, result };
}

// Boş depo: açmak bir şey yazmaz, değişiklik yazılır
let storage = fakeStorage();
let tab = open(storage);
assert.equal(tab.result.status, 'ok');
assert.equal(tab.store.save('v:boş'), 'same');
assert.equal(storage.items.size, 0);
assert.equal(tab.store.save('v:bir'), 'ok');
assert.equal(open(storage).core.data, 'v:bir');

// Okunamayan kayıt yedeklenir; değişiklik olmadan asıl anahtara dokunulmaz, yedek çoğalmaz
storage = fakeStorage({ [STORE_KEY]: 'bozuk' });
tab = open(storage);
assert.deepEqual(tab.result, { status: 'backup', backupKey: `${BACKUP_KEY}.1` });
assert.equal(open(storage).result.backupKey, `${BACKUP_KEY}.1`);
assert.equal(storage.items.size, 2);
assert.equal(storage.getItem(STORE_KEY), 'bozuk');
assert.equal(tab.store.save('v:yeni'), 'ok');
assert.equal(storage.getItem(`${BACKUP_KEY}.1`), 'bozuk');
// ikinci bir bozuk kayıt ilk yedeği ezmez
storage.setItem(STORE_KEY, 'bozuk2');
assert.equal(open(storage).result.backupKey, `${BACKUP_KEY}.2`);
assert.equal(storage.getItem(`${BACKUP_KEY}.1`), 'bozuk');

// Yedek alınamıyorsa asıl kayıt asla ezilmez
storage = fakeStorage({ [STORE_KEY]: 'bozuk' });
storage.full = true;
tab = open(storage);
assert.equal(tab.result.status, 'locked');
storage.full = false;
assert.equal(tab.store.save('v:yeni'), 'locked');
assert.equal(storage.getItem(STORE_KEY), 'bozuk');

// Depo dolu: 'failed', yer açılınca yazılır
storage = fakeStorage();
tab = open(storage);
storage.full = true;
assert.equal(tab.store.save('v:bir'), 'failed');
assert.equal(tab.store.unsaved('v:bir'), true);
storage.full = false;
assert.equal(tab.store.save('v:bir'), 'ok');
assert.equal(tab.store.unsaved('v:bir'), false);

// Depo kapalı (erişim bile hata veriyor): çökmez
const closed = createStore(() => {
    throw new Error('SecurityError');
});
assert.equal(closed.open(() => true, () => 'v:boş').status, 'failed');
assert.equal(closed.save('v:bir'), 'failed');

// İki sekme: sonradan yazan diğerini ezemez
storage = fakeStorage();
const a = open(storage).store;
const b = open(storage).store;
assert.equal(a.save('v:a'), 'ok');
assert.equal(b.save('v:b'), 'conflict');
assert.equal(storage.getItem(STORE_KEY), 'v:a');
assert.equal(a.save('v:a2'), 'ok');

// 'storage' olayı gelen sekme yazmayı bırakır; ilgisiz anahtar etkilemez
const c = open(storage).store;
assert.equal(c.changedElsewhere('başka'), false);
assert.equal(c.changedElsewhere(STORE_KEY), true);
assert.equal(c.save('v:c'), 'conflict');

console.log('store testi: tamam');
