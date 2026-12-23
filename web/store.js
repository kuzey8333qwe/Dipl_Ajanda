// Kaydı localStorage'da tutar. İçeriğe bakmaz (doğrulama çekirdekte); işi, veriyi habersiz ezmemek.
// Depo dışarıdan verilir (localStorage döndüren işlev; erişimin kendisi de hata verebilir).
'use strict';

const STORE_KEY = 'dipl_ajanda';
const BACKUP_KEY = 'dipl_ajanda.okunamayan';

function createStore(getStorage) {
    let stored = null; // depoda en son gördüğümüz/yazdığımız metin
    let clean = null; // bu sekmenin depoyla uyumlu son verisi
    let blocked = ''; // doluysa bu sekme artık yazmaz: 'conflict' ya da 'locked'

    // Okunamayan ham kaydı boş bir yedek anahtarına kopyalar; eski yedeklerin üstüne yazmaz.
    function backUp(raw) {
        for (let n = 1; ; n += 1) {
            const key = `${BACKUP_KEY}.${n}`;
            const existing = getStorage().getItem(key);
            if (existing === null) getStorage().setItem(key, raw);
            if (existing === null || existing === raw) return key;
        }
    }

    return {
        // load(metin) kaydı çekirdeğe yükler (başarısızsa false), snapshot() çekirdeğin şu anki kaydını verir.
        // Sonuç: { status: 'ok' | 'failed' | 'backup' | 'locked', backupKey }
        open(load, snapshot) {
            let result = { status: 'ok' };
            try {
                stored = getStorage().getItem(STORE_KEY);
                if (stored !== null && !load(stored)) {
                    try {
                        result = { status: 'backup', backupKey: backUp(stored) };
                    } catch {
                        blocked = 'locked'; // yedek alınamadıysa asıl kayda dokunma
                        result = { status: 'locked' };
                    }
                }
            } catch {
                result = { status: 'failed' };
            }
            clean = snapshot();
            return result;
        },

        // Sonuç: 'same' (değişiklik yok) | 'ok' | 'failed' | 'conflict' | 'locked'
        save(data) {
            if (data === clean) return 'same';
            if (blocked) return blocked;
            try {
                // Başka sekme araya yazdıysa onunkini ezme.
                if (getStorage().getItem(STORE_KEY) !== stored) {
                    blocked = 'conflict';
                    return blocked;
                }
                getStorage().setItem(STORE_KEY, data);
            } catch {
                return 'failed'; // sonraki değişiklikte yeniden denenir
            }
            stored = clean = data;
            return 'ok';
        },

        // 'storage' olayı: başka sekme bu kaydı değiştirdi (key null: depo tümden silindi).
        changedElsewhere(key) {
            if (key !== null && key !== STORE_KEY) return false;
            blocked = 'conflict';
            return true;
        },

        unsaved: (data) => data !== clean,
    };
}

if (typeof module !== 'undefined') module.exports = { createStore, STORE_KEY, BACKUP_KEY };
