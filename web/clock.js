// Geçen gerçek süreyi tam saniyelere çevirir. setInterval vuruşu sayılmaz: arka plan sekmesinde
// zamanlayıcı yavaşlar, vuruş saymak sayacı geride bırakırdı. Artan kesir bir sonraki sefere taşınır.
// Saat dışarıdan verilir (milisaniye döndüren işlev); testte sahte saat kullanılır.
'use strict';

function createClock(now) {
    let running = false;
    let last = 0;
    let carryMs = 0;

    // Son çağrıdan beri dolan tam saniye sayısı. Duruyorken 0.
    function poll() {
        if (!running) return 0;
        const time = now();
        carryMs += Math.max(0, time - last); // sistem saati geri alınırsa süre eksilmesin
        last = time;
        const seconds = Math.floor(carryMs / 1000);
        carryMs -= seconds * 1000;
        return seconds;
    }

    return {
        poll,
        start() {
            if (running) return;
            running = true;
            last = now(); // duraklamada geçen süre hesaba girmez
        },
        // Duraklatır; henüz verilmemiş tam saniyeleri döner, kesir saklanır.
        stop() {
            const seconds = poll();
            running = false;
            return seconds;
        },
        // Dilim bitince, atlanınca ya da sıfırlanınca: eski dilimin kesri yenisine geçmesin.
        reset() {
            running = false;
            carryMs = 0;
        },
    };
}

if (typeof module !== 'undefined') module.exports = { createClock };
