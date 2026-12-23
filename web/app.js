// Arayüz veri tutmaz: komutu çekirdeğe (C++/WASM) gönderir, durumu geri okuyup ekrana yazar.
// Kullanıcı metni yalnız textContent / value ile yazılır; HTML olarak yorumlanmaz.
//
// İki ayrı kavram: "açık görev" (notu sağda görünen; yalnız arayüz bilir) ve
// "çalışılan görev" (pomodoronun yazıldığı; çekirdekteki seçim, state.selected).
'use strict';

const PHASE_NAMES = { work: 'Çalışma', short: 'Kısa mola', long: 'Uzun mola' };
const APP_NAME = 'Dipl_Ajanda';
const POLL_MS = 250;
const NOTE_DELAY_MS = 400; // yazma durunca not çekirdeğe gider
// Çekirdek 5000 karakter kabul eder; bir karakter en çok 2 UTF-16 birimidir. Bundan uzun metin
// kesin reddedilir, hiç gönderilmez (dev metin WASM yığınını taşırmasın).
const NOTE_MAX_UNITS = 10000;
const SAVE_ERRORS = {
    failed: 'Kaydedilemedi: tarayıcı depolaması kapalı ya da dolu. Sayfayı kapatırsan son değişiklikler gider.',
    conflict: 'Kaydedilemedi: kayıt başka bir sekmede değişti. Güncel hâli için sayfayı yenile; '
        + 'bu sekmedeki kaydedilmemiş değişiklikler gider.',
    locked: 'Kaydedilemedi: eski kayıt okunamadı, yedeği de alınamadı. Üzerine yazılmıyor.',
};

const byId = (id) => document.getElementById(id);
const statusLine = byId('status');
const main = document.querySelector('main');
const sliceLine = byId('slice');
const timeLine = byId('time');
const currentLine = byId('current');
const progress = byId('progress');
const notice = byId('notice');
const toggleButton = byId('toggle');
const resetButton = byId('reset');
const skipButton = byId('skip');
const addForm = byId('add-form');
const titleInput = byId('new-title');
const message = byId('message');
const pendingLine = byId('pending');
const list = byId('list');
const clearButton = byId('clear');
const noteFor = byId('note-for');
const noteArea = byId('note');
const noteMessage = byId('note-message');
const rowTemplate = byId('task-row');
const loadMessage = byId('load-message');
const saveMessage = byId('save-message');

const formatTime = (seconds) =>
    `${String(Math.floor(seconds / 60)).padStart(2, '0')}:${String(seconds % 60).padStart(2, '0')}`;

function start(core) {
    const num = (name, ...args) => core.ccall(name, 'number', args.map(() => 'number'), args);
    const run = (name) => core.ccall(name, null, [], []);
    const readState = () => JSON.parse(core.ccall('aj_state_json', 'string', [], []));

    const snapshot = () => core.ccall('aj_save', 'string', [], []);
    // Kayıt büyük olabilir: ccall'ın 'string' türü küçük WASM yığınını kullanır, bu yüzden heap'e kopyalanır.
    const load = (data) => {
        const pointer = core.stringToNewUTF8(data);
        const ok = num('aj_load', pointer);
        core._free(pointer);
        return ok;
    };
    const store = createStore(() => window.localStorage);
    const opened = store.open(load, snapshot);
    if (opened.status === 'failed') saveMessage.textContent = SAVE_ERRORS.failed;
    if (opened.status === 'locked') saveMessage.textContent = SAVE_ERRORS.locked;
    if (opened.status === 'backup') {
        loadMessage.textContent = 'Eski kayıt okunamadı. Silinmedi, tarayıcıda '
            + `"${opened.backupKey}" anahtarında saklandı. Liste boş açıldı.`;
    }

    function save() {
        const result = store.save(snapshot());
        if (result === 'ok') saveMessage.textContent = '';
        else if (result !== 'same') saveMessage.textContent = SAVE_ERRORS[result];
    }

    const clock = createClock(() => Date.now()); // Date.now: bilgisayar uyurken geçen süre de sayılır
    const rows = new Map(); // görev id'si -> satır öğeleri
    let state = readState();
    let openId = state.selected; // açık görev; 0: yok
    let shownId = 0; // textarea'da notu duran görev
    let noteTimer = 0; // 0 değilse textarea'da henüz gönderilmemiş yazı var
    const drafts = new Map(); // reddedilen (çok uzun) notlar: görev id'si -> metin

    function renderTimer() {
        const phaseName = PHASE_NAMES[state.phase];
        const time = formatTime(state.remaining);
        timeLine.textContent = time;
        progress.max = state.total;
        progress.value = state.total - state.remaining;
        // Uzun moladan uzun molaya tur sayısı: molada, az önce biten tur gösterilir.
        const inRound = state.completed % state.rounds;
        const round = state.phase === 'work' ? inRound + 1 : inRound || state.rounds;
        sliceLine.textContent = `${phaseName} ${round} / ${state.rounds} · toplam ${state.completed} pomodoro`;
        const current = state.tasks.find((task) => task.id === state.selected);
        currentLine.textContent = current ? current.title : 'Görev seçili değil';
        toggleButton.textContent = { idle: 'Başlat', running: 'Duraklat', paused: 'Devam et' }[state.state];

        // Gizlenen düğme odağı kaybettirir; klavye kullanan için odağı taşı.
        const skipHadFocus = document.activeElement === skipButton;
        skipButton.hidden = state.phase === 'work';
        if (skipHadFocus && skipButton.hidden) toggleButton.focus();

        if (notice.textContent) document.title = `Süre doldu! Sırada: ${phaseName}`;
        else if (state.state === 'running') document.title = `${time} · ${phaseName}`;
        else if (state.state === 'paused') document.title = `${time} · Duraklatıldı`;
        else document.title = APP_NAME;
    }

    function createRow(id) {
        const item = rowTemplate.content.firstElementChild.cloneNode(true);
        const find = (selector) => item.querySelector(selector);
        const row = {
            item,
            view: find('.view'),
            done: find('.done'),
            open: find('.open'),
            actions: find('.actions'),
            title: find('.title'),
            count: find('.count'),
            select: find('.select'),
            goNote: find('.go-note'),
            up: find('.up'),
            down: find('.down'),
            rename: find('.rename'),
            remove: find('.remove'),
            edit: find('.edit'),
            input: find('.edit input'),
        };
        const index = () => state.tasks.findIndex((task) => task.id === id);
        const closeEdit = () => {
            row.edit.hidden = true;
            row.view.hidden = false;
            renderTasks();
            (row.actions.hidden ? row.open : row.rename).focus();
        };

        row.done.addEventListener('change', () => command(() => num('aj_set_done', id, row.done.checked ? 1 : 0)));
        row.open.addEventListener('click', () => openTask(id));
        // Seçili göreve yeniden basmak seçimi kaldırır.
        row.select.addEventListener('click', () =>
            command(() => num('aj_select_task', state.selected === id ? 0 : id)));
        // Not kartı telefonda listenin altında kalır; odak oraya kaydırır, klavyede de kısa yoldur.
        row.goNote.addEventListener('click', () => noteArea.focus());
        const move = (step, button, other) => {
            command(() => num('aj_move_task', id, index() + step));
            (button.disabled ? other : button).focus();
        };
        row.up.addEventListener('click', () => move(-1, row.up, row.down));
        row.down.addEventListener('click', () => move(1, row.down, row.up));
        row.remove.addEventListener('click', () => {
            if (!confirmNoteLoss((task) => task.id === id)) return;
            const position = index();
            command(() => num('aj_remove_task', id));
            const next = state.tasks[Math.min(position, state.tasks.length - 1)];
            (next ? rows.get(next.id).done : titleInput).focus();
        });
        row.rename.addEventListener('click', () => {
            row.input.value = row.title.textContent;
            row.view.hidden = true;
            row.actions.hidden = true;
            row.edit.hidden = false;
            row.input.select();
        });
        row.edit.addEventListener('submit', (event) => {
            event.preventDefault();
            const ok = command(() =>
                core.ccall('aj_rename_task', 'number', ['number', 'string'], [id, row.input.value]));
            if (ok) closeEdit();
            else message.textContent = 'Başlık kabul edilmedi: boş olamaz ve sekme içeremez.';
        });
        find('.cancel').addEventListener('click', closeEdit);
        row.input.addEventListener('keydown', (event) => {
            if (event.key === 'Escape') closeEdit();
        });
        return row;
    }

    function updateRow(row, task, index) {
        row.title.textContent = task.title;
        row.done.checked = task.done;
        row.item.classList.toggle('is-done', task.done);
        const selected = task.id === state.selected;
        const open = task.id === openId;
        row.item.classList.toggle('is-working', selected);
        row.item.classList.toggle('is-open', open);
        row.open.setAttribute('aria-current', String(open));
        row.actions.hidden = !open || !row.edit.hidden;
        row.done.setAttribute('aria-label', `Tamamlandı: ${task.title}`);
        row.count.textContent = `${task.pomodoros} tur`;
        row.select.textContent = selected ? 'Çalışmayı bırak' : 'Bu göreve çalış';
        row.select.setAttribute('aria-label', `${row.select.textContent}: ${task.title}`);
        row.select.disabled = task.done;
        row.up.disabled = index === 0;
        row.down.disabled = index === state.tasks.length - 1;
        row.up.setAttribute('aria-label', `Yukarı taşı: ${task.title}`);
        row.down.setAttribute('aria-label', `Aşağı taşı: ${task.title}`);
        row.goNote.setAttribute('aria-label', `Nota git: ${task.title}`);
        row.rename.setAttribute('aria-label', `Adlandır: ${task.title}`);
        row.remove.setAttribute('aria-label', `Sil: ${task.title}`);
    }

    // Satırlar id ile korunur; baştan kurulsaydı odak ve yarım kalan adlandırma kaybolurdu.
    function renderTasks() {
        const focused = document.activeElement;
        const ids = new Set(state.tasks.map((task) => task.id));
        for (const [id, row] of rows) {
            if (ids.has(id)) continue;
            row.item.remove();
            rows.delete(id);
            drafts.delete(id);
        }
        state.tasks.forEach((task, index) => {
            if (!rows.has(task.id)) rows.set(task.id, createRow(task.id));
            const row = rows.get(task.id);
            updateRow(row, task, index);
            if (list.children[index] !== row.item) list.insertBefore(row.item, list.children[index] || null);
        });
        if (focused && focused.isConnected && focused !== document.activeElement) focused.focus();

        pendingLine.textContent = state.tasks.length ? `Bekleyen görev: ${state.pending}` : 'Henüz görev yok.';
        clearButton.disabled = state.pending === state.tasks.length;
    }

    // textarea yalnız açık görev DEĞİŞİNCE doldurulur; yoksa yazarken imleç sıçrardı.
    function renderNote() {
        const task = state.tasks.find((item) => item.id === openId);
        if (!task) openId = 0;
        noteArea.hidden = !task;
        noteFor.textContent = task ? `Görev: ${task.title}` : 'Not görmek için listeden bir görev aç.';
        if (openId !== shownId) {
            shownId = openId;
            noteArea.value = task ? drafts.get(openId) ?? task.note : '';
        }
        noteMessage.textContent = drafts.has(openId)
            ? 'Not 5000 karakteri aşıyor, kaydedilmedi. Kısaltınca kaydedilir.'
            : '';
    }

    // Bekleyen yazıyı ait olduğu göreve gönderir. Açık görev değişmeden ÖNCE çağrılmalı.
    function flushNote() {
        if (!noteTimer) return;
        clearTimeout(noteTimer);
        noteTimer = 0;
        // Eşi olmayan vekil (surrogate) ve NUL, C metnine bozulmadan geçemez.
        const text = noteArea.value.replace(/\p{Surrogate}|\0/gu, '\uFFFD');
        const ok = text.length <= NOTE_MAX_UNITS
            && core.ccall('aj_set_note', 'number', ['number', 'string'], [shownId, text]);
        if (ok) drafts.delete(shownId);
        else drafts.set(shownId, noteArea.value);
        state = readState();
        renderNote();
        save();
    }

    // Silme geri alınamaz: silinecek görevlerden birinin notu varsa önce sorar.
    function confirmNoteLoss(willBeRemoved) {
        flushNote();
        const lost = state.tasks.some((task) => willBeRemoved(task) && (task.note || drafts.has(task.id)));
        return !lost || window.confirm('Not da silinecek ve geri alınamaz. Silinsin mi?');
    }

    function openTask(id) {
        flushNote();
        openId = id;
        renderNote();
        renderTasks();
    }

    function refresh() {
        state = readState();
        renderTimer();
    }

    function refreshAll() {
        state = readState();
        renderTimer();
        renderNote(); // silinen görev açıksa önce burada kapanır
        renderTasks();
        save(); // her komut ve biten dilim buradan (ya da sıfırlamadan) geçer
    }

    // Geçen saniyeleri çekirdeğe verir; dilim bittiyse haber verir.
    function feed(seconds) {
        if (seconds <= 0) return;
        const finished = state.phase;
        if (num('aj_tick', seconds)) {
            clock.reset();
            state = readState();
            notice.textContent = `${PHASE_NAMES[finished]} süresi doldu. Sırada: ${PHASE_NAMES[state.phase]}.`;
            refreshAll();
        } else {
            refresh();
        }
    }

    const sync = () => feed(clock.poll());

    // Her komuttan önce saat güncellenir: yavaşlamış sekmede dolmuş süre, komuttan ÖNCEKİ duruma yazılsın.
    function command(action) {
        flushNote();
        sync();
        message.textContent = '';
        const result = action();
        refreshAll();
        return result;
    }

    toggleButton.addEventListener('click', () => {
        // Karar ekranda görülen duruma göre: saat güncellenince dilim biterse yenisini kendiliğinden başlatma.
        if (state.state === 'running') {
            feed(clock.stop());
            run('aj_pause');
        } else {
            notice.textContent = '';
            clock.start();
            run('aj_start');
        }
        refresh();
    });
    resetButton.addEventListener('click', () => {
        sync();
        clock.reset();
        run('aj_reset');
        notice.textContent = '';
        refresh();
        save(); // tamamlanan sayısı sıfırlandı
    });
    skipButton.addEventListener('click', () => {
        sync();
        if (num('aj_skip_break')) {
            clock.reset();
            notice.textContent = '';
        }
        refresh();
    });

    addForm.addEventListener('submit', (event) => {
        event.preventDefault();
        // Çift tıklamada ikinci gönderim boşalmış kutuyla gelir; hata değildir.
        if (titleInput.value === '') {
            titleInput.focus();
            return;
        }
        const id = command(() => core.ccall('aj_add_task', 'number', ['string'], [titleInput.value]));
        if (id) titleInput.value = '';
        else message.textContent = 'Görev eklenemedi: başlık boş olamaz ve sekme içeremez (en çok 1000 görev).';
        titleInput.focus();
    });
    clearButton.addEventListener('click', () => {
        if (!confirmNoteLoss((task) => task.done)) return;
        command(() => num('aj_clear_done'));
        titleInput.focus();
    });

    noteArea.addEventListener('input', () => {
        clearTimeout(noteTimer);
        noteTimer = setTimeout(flushNote, NOTE_DELAY_MS);
    });
    noteArea.addEventListener('blur', flushNote);
    // Sayfa kapanırken ya da arka plana geçerken bekleyen yazı kaybolmasın.
    window.addEventListener('pagehide', flushNote);
    window.addEventListener('beforeunload', (event) => {
        flushNote();
        // Kaydedilemeyen bir şey varsa tarayıcı "sayfadan çıkılsın mı" diye sorsun.
        if (drafts.size || store.unsaved(snapshot())) event.preventDefault();
    });
    window.addEventListener('storage', (event) => {
        if (store.changedElsewhere(event.key)) saveMessage.textContent = SAVE_ERRORS.conflict;
    });

    setInterval(sync, POLL_MS);
    document.addEventListener('visibilitychange', () => {
        flushNote();
        sync();
    });

    refreshAll();
    main.inert = false;
    statusLine.textContent = '';
}

if (typeof createAjanda === 'function') {
    createAjanda().then(start).catch((error) => {
        console.error(error);
        statusLine.textContent = 'Çekirdek yüklenemedi. Sayfayı bir web sunucusundan aç (README).';
    });
} else {
    statusLine.textContent = 'web/wasm yok: önce build_wasm.ps1 çalıştır.';
}
