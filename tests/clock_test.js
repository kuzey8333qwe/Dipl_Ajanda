// web/clock.js'i sahte saatle sınar:  node tests/clock_test.js
'use strict';
const assert = require('node:assert/strict');
const { createClock } = require('../web/clock.js');

let time = 1000000;
const clock = createClock(() => time);
const after = (ms) => {
    time += ms;
    return clock.poll();
};

assert.equal(after(5000), 0); // başlamadan saymaz
clock.start();
assert.equal(after(999), 0);
assert.equal(after(1), 1);
assert.equal(after(2500), 2); // kesir (500 ms) taşınır
assert.equal(after(500), 1);

// Seyrek vuruş (arka plan sekmesi): geçen sürenin tamamı gelir
assert.equal(after(60000), 60);

// 250 ms'lik vuruşlar: 10 saniyede tam 10
let total = 0;
for (let i = 0; i < 40; i += 1) total += after(250);
assert.equal(total, 10);

// Duraklat / devam et: duraklama sayılmaz, kesir ne kaybolur ne şişer
time += 700;
assert.equal(clock.stop(), 0);
assert.equal(after(3600000), 0);
clock.start();
assert.equal(after(299), 0);
assert.equal(after(1), 1);

// Duraklatma anında dolmuş ama okunmamış saniyeler verilir
time += 2400;
assert.equal(clock.stop(), 2);
clock.start();
assert.equal(after(600), 1);

// Kısa aralıklarla defalarca duraklatmak süreyi değiştirmez: 10 x 300 ms = 3 saniye
clock.reset();
total = 0;
for (let i = 0; i < 10; i += 1) {
    clock.start();
    time += 300;
    total += clock.stop();
    time += 5000;
}
assert.equal(total, 3);

// start iki kez çağrılırsa geçen süre silinmez
clock.reset();
clock.start();
time += 800;
clock.start();
assert.equal(after(200), 1);

// reset kesri atar ve saati durdurur
after(900);
clock.reset();
assert.equal(after(5000), 0);
clock.start();
assert.equal(after(999), 0);

// Saat geri alınırsa eksiye düşmez
clock.reset();
clock.start();
assert.equal(after(-10000), 0);
assert.equal(after(1000), 1);

console.log('clock testi: tamam');
