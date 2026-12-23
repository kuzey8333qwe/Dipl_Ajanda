// Derlenmiş WebAssembly modülünü Node ile sınar: önce build_wasm.ps1, sonra
//   node tests/wasm_test.js
'use strict';
const assert = require('node:assert/strict');
const createAjanda = require('../web/wasm/ajanda_core.js');

createAjanda().then((core) => {
    const num = (name, ...args) => core.ccall(name, 'number', args.map(() => 'number'), args);
    const run = (name) => core.ccall(name, null, [], []);
    const addTask = (title) => core.ccall('aj_add_task', 'number', ['string'], [title]);
    const rename = (id, title) => core.ccall('aj_rename_task', 'number', ['number', 'string'], [id, title]);
    const state = () => JSON.parse(core.ccall('aj_state_json', 'string', [], []));

    run('aj_init');
    const empty = { phase: 'work', state: 'idle', remaining: 1500, total: 1500, completed: 0, rounds: 4, pending: 0, selected: 0, tasks: [] };
    assert.deepEqual(state(), empty);

    // Görevler: Türkçe harf ve JSON'u bozabilecek karakterler aynen geri gelmeli
    const title = 'Ödev: "ğüşıöç" \\ <b>';
    assert.equal(addTask(title), 1);
    assert.equal(state().tasks[0].title, title);
    assert.equal(addTask(null), 0);
    assert.equal(addTask('   '), 0);
    assert.equal(addTask('iki\tsekme'), 0);
    assert.equal(addTask('ş'.repeat(201)), 0);
    assert.equal(rename(1, null), 0);

    // Not: satır sonu, tırnak, ters bölü ve bütün kontrol karakterleri aynen dönmeli
    const setNote = (id, note) => core.ccall('aj_set_note', 'number', ['number', 'string'], [id, note]);
    const controls = String.fromCharCode(...Array.from({ length: 31 }, (_, i) => i + 1), 127);
    const note = `satır "bir"\n\\iki 🙂 ${controls}`;
    assert.equal(setNote(1, note), 1);
    assert.equal(state().tasks[0].note, note);
    assert.equal(setNote(1, '🙂'.repeat(5001)), 0); // emoji tek karakter sayılır
    assert.equal(setNote(1, null), 0);
    assert.equal(state().tasks[0].note, note);
    assert.equal(setNote(1, '🙂'.repeat(5000)), 1);
    assert.equal(setNote(1, ''), 1);
    assert.equal(state().tasks[0].note, '');
    assert.equal(addTask('İkinci'), 2);
    assert.equal(rename(2, 'Yeni ad'), 1);
    assert.equal(num('aj_move_task', 2, 0), 1);
    assert.deepEqual(state().tasks.map((t) => t.id), [2, 1]);
    assert.equal(num('aj_set_done', 1, 1), 1);
    assert.equal(state().pending, 1);
    assert.equal(num('aj_clear_done'), 1);
    assert.equal(num('aj_remove_task', 2), 1);
    assert.deepEqual(state().tasks, []);

    // Sayaç: bir çalışma dilimi, molayı atlama, sıfırlama
    run('aj_start');
    assert.equal(num('aj_tick', 1499), 0);
    assert.equal(state().remaining, 1);
    run('aj_pause');
    assert.equal(num('aj_tick', 100), 0);
    assert.equal(state().state, 'paused');
    run('aj_start');
    assert.equal(num('aj_tick', 1), 1);
    assert.deepEqual([state().phase, state().state, state().completed], ['short', 'idle', 1]);
    assert.equal(num('aj_skip_break'), 1);
    assert.equal(state().phase, 'work');
    assert.equal(num('aj_skip_break'), 0);
    run('aj_reset');
    assert.equal(state().completed, 0);

    // Seçili görev ve pomodoro yazma
    const first = addTask('birinci');
    const second = addTask('ikinci');
    assert.equal(num('aj_select_task', 999), 0);
    assert.equal(num('aj_select_task', first), 1);
    run('aj_start');
    assert.equal(num('aj_tick', 1000), 0);
    assert.equal(num('aj_select_task', second), 1); // bitiş anındaki görev alır
    assert.equal(num('aj_tick', 500), 1);
    assert.deepEqual(state().tasks.map((t) => t.pomodoros), [0, 1]);
    run('aj_start');
    assert.equal(num('aj_tick', 300), 1); // mola bitişi yazmaz
    run('aj_reset');
    assert.deepEqual(state().tasks.map((t) => t.pomodoros), [0, 1]);
    assert.equal(num('aj_remove_task', second), 1);
    assert.equal(state().selected, 0);
    assert.equal(num('aj_select_task', first), 1);
    assert.equal(num('aj_select_task', 0), 1);
    assert.equal(state().selected, 0);

    // Kalıcılık: büyük kayıt (yığına sığmayacak kadar) gidip gelmeli
    const load = (data) => {
        const pointer = core.stringToNewUTF8(data);
        const ok = num('aj_load', pointer);
        core._free(pointer);
        return ok;
    };
    const save = () => core.ccall('aj_save', 'string', [], []);

    run('aj_init');
    for (let i = 1; i <= 50; i += 1) {
        addTask(`görev ${i} 🙂`);
        assert.equal(core.ccall('aj_set_note', 'number', ['number', 'string'], [i, 'ş\n'.repeat(2500)]), 1);
    }
    num('aj_select_task', 2);
    const saved = save();
    const before = state();
    run('aj_init');
    assert.equal(load(saved.slice(0, -1)), 0);
    assert.equal(load('bozuk'), 0);
    assert.deepEqual(state().tasks, []);
    assert.equal(load(saved), 1);
    assert.deepEqual(state(), before);
    assert.equal(save(), saved);

    console.log('wasm testi: tamam');
}).catch((error) => {
    console.error(error);
    process.exit(1);
});
