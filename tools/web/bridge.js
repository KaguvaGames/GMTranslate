/* GMTranslate for HTML5: the C++ of the native platforms compiled to WebAssembly, plus this glue.
 * Made by tools/web/make_web.py: edit tools/web/bridge.js or the C++ sources, not GMTranslate.js.
 *
 * - GameMaker's functions pass numbers, strings and ArrayBuffers (buffer_get_address). Numbers go straight in, strings and
 *   buffers are copied into WebAssembly's memory and results out of it.
 * - This module checks the calls and keeps the callbacks. The same module, in a Web Worker, holds the models and translates: the
 *   game goes on. The worker starts with the first model and needs no other file.
 */
var GMTranslate_wasm = (function () {
    'use strict';
    var RET = 65536; // bytes copied back for a returned struct
    var E = null, u8 = null, dv = null, error = '';
    var args = 0, argsSize = 0, ret = 0, text = 0, textSize = 0;
    var queued = []; // [ArrayBuffer, size] for each buffer of the coming call
    var enc = new TextEncoder(), dec = new TextDecoder('utf-8');

    function mem() {
        if (u8 === null || u8.buffer !== E.memory.buffer) { u8 = new Uint8Array(E.memory.buffer); dv = new DataView(E.memory.buffer); }
        return u8;
    }
    function string(p) {
        var m = mem(), e = p;
        while (m[e] !== 0) e++;
        return e === p ? '' : dec.decode(m.subarray(p, e));
    }
    function put(b) { var p = E.malloc(Math.max(1, b.length)); mem().set(b, p); return p; }
    function putText(s) { var b = enc.encode(s), p = E.malloc(b.length + 1); mem().set(b, p); u8[p + b.length] = 0; return p; }
    function i32(p) { mem(); return dv.getInt32(p, true); }
    function set32(p, v) { mem(); dv.setInt32(p, v, true); }
    function clock() { return typeof performance !== 'undefined' ? performance.now() : Date.now(); }

    // The folder this file is in (GameMaker's html5game folder): the included files are beside it
    var folder = (function () {
        var d = document, src = d.currentScript && d.currentScript.src;
        if (!src) { var all = d.getElementsByTagName('script'); for (var i = 0; i < all.length; i++) if (/GMTranslate\.js/.test(all[i].src)) src = all[i].src; }
        return src ? src.replace(/[?#].*$/, '').replace(/[^\/]*$/, '') : new URL('html5game/', d.baseURI).href;
    })();

    // ---- the worker -----------------------------------------------------------------------------------------------
    // This function's text becomes the worker's script. Messages: { module, folder }, then { id, command, path, file, flag } and { cancel }
    function workerMain() {
        'use strict';
        var E = null, folder = '', chain = [], feeding = false, running = false, dead = false, flags = {}, checked = 0;
        var enough = new MessageChannel();
        function u8() { return new Uint8Array(E.memory.buffer); }
        function broken(e) {
            if (dead) return;
            dead = true;
            var s = String(e && e.message || e), memory = /memory|allocat|unreachable|OOM/i.test(s);
            postMessage({ broken: memory ? 'not enough memory in this browser: use a smaller model' : 'the worker stopped (' + s.slice(0, 200) + ')', memory: memory });
        }
        // Nothing can reach the worker while it translates, so it asks: every job has a small blob: address, and the page takes that
        // away to cancel it
        function stopped(id) {
            var f = flags[id], now = performance.now();
            if (!f) return 0;
            if (f.gone) return 1;
            if (now < checked) return 0;
            try {
                var x = new XMLHttpRequest();
                x.open('GET', f.url, false);
                x.send();
                if (x.status !== 200 && x.status !== 0) f.gone = true;
            } catch (e) { f.gone = true; }
            // asking takes time, a lot on a busy computer: never more than a twenty-fifth of the work
            var done = performance.now();
            checked = done + Math.max(150, (done - now) * 25);
            return f.gone ? 1 : 0;
        }
        async function feed() {
            if (feeding || dead || !E) return;
            feeding = true;
            try {
                while (chain.length) {
                    var m = chain.shift(), file = m.file || null;
                    if (m.flag) flags[m.id] = { url: m.flag, gone: m.gone };
                    if (m.path && !file) {
                        var url = /^(https?:|blob:|data:)/.test(m.path) ? m.path : folder + m.path.replace(/^\/+/, '');
                        var r = await fetch(url).catch(function () { return null; });
                        // the runner gives an included file its name in lower case
                        if ((!r || !r.ok) && url !== folder + m.path.toLowerCase() && url !== m.path) r = await fetch(folder + m.path.toLowerCase()).catch(function () { return null; });
                        if (r && r.ok) file = new Uint8Array(await r.arrayBuffer());
                    }
                    if (file) { var q = E.gtl_worker_file(file.length); u8().set(file, q); }
                    var p = E.malloc(m.command.length + 1);
                    u8().set(m.command, p);
                    E.gtl_worker_add(p, m.command.length, file ? 1 : 0);
                    E.free(p);
                    file = null;
                    if (!running) { running = true; enough.port2.postMessage(0); }
                }
            } catch (e) { broken(e); }
            feeding = false;
        }
        // One text at a time, and messages come in between them
        enough.port1.onmessage = function () {
            if (dead) return;
            checked = performance.now() + 150;
            try { running = E.gtl_worker_step() !== 0; } catch (e) { broken(e); return; }
            if (running) enough.port2.postMessage(0);
        };
        onmessage = function (e) {
            var m = e.data;
            if (m.module) {
                folder = m.folder;
                var known = {
                    gtl_worker_emit: function (p, n) { var b = u8().slice(p, p + n); postMessage({ event: b }, [b.buffer]); },
                    gtl_worker_stop: stopped,
                    gtl_worker_now: function () { return performance.now(); }
                }, imports = {};
                WebAssembly.Module.imports(m.module).forEach(function (i) {
                    if (!imports[i.module]) imports[i.module] = {};
                    if (i.kind === 'function') imports[i.module][i.name] = known[i.name] || (i.name === 'proc_exit' ? function (c) { throw new Error('memory: the module stopped with code ' + c); } : function () { return 52; });
                });
                WebAssembly.instantiate(m.module, imports).then(function (x) { E = x.exports; if (E._initialize) E._initialize(); feed(); }).catch(broken);
                return;
            }
            if (m.done) { delete flags[m.done]; return; }
            if (m.cancel) {
                if (flags[m.cancel]) flags[m.cancel].gone = true;
                chain.forEach(function (c) { if (c.id === m.cancel) c.gone = true; });
                return;
            }
            chain.push(m);
            feed();
        };
    }

    var code = null, worker = null, flags = {};
    function broken(status, why) {
        close();
        var p = putText(why);
        E.gtl_page_broken(status, p);
        E.free(p);
    }
    function close() {
        for (var id in flags) URL.revokeObjectURL(flags[id]);
        flags = {};
        if (worker) worker.terminate();
        worker = null;
    }
    function send(id, p, n, path, file, size) {
        if (!worker) {
            var u = URL.createObjectURL(new Blob(['(' + workerMain + ')()'], { type: 'text/javascript' })), k;
            try { k = new Worker(u); } catch (e) { setTimeout(function () { broken(-8, 'this page does not allow Web Workers (' + e.message + ')'); }, 0); return; }
            k.onmessage = function (e) {
                if (k !== worker) return;
                if (e.data.event) return event(e.data.event);
                broken(e.data.memory ? -5 : -8, e.data.broken);
            };
            k.onerror = function (e) { if (k === worker) broken(-8, 'the worker stopped (' + (e.message || 'it could not start') + ')'); };
            worker = k;
            k.postMessage({ module: code, folder: folder });
        }
        var m = { id: id, command: mem().slice(p, p + n), path: string(path), file: size ? mem().slice(file, file + size) : null, flag: '', gone: false };
        if (id) m.flag = flags[id] = URL.createObjectURL(new Blob(['1']));
        worker.postMessage(m, m.file ? [m.command.buffer, m.file.buffer] : [m.command.buffer]);
    }
    function event(b) {
        // the first two numbers of an event: kind, id. A job that is done needs no flag any more
        var v = new DataView(b.buffer, b.byteOffset), id = v.getInt32(4, true);
        if (v.getInt32(0, true) === 2 && flags[id]) { URL.revokeObjectURL(flags[id]); delete flags[id]; worker.postMessage({ done: id }); }
        var p = put(b);
        E.gtl_page_event(p, b.length);
        E.free(p);
    }

    var known = {
        gtl_page_send: send,
        gtl_page_cancel: function (id) {
            if (flags[id]) { URL.revokeObjectURL(flags[id]); delete flags[id]; }
            if (worker) worker.postMessage({ cancel: id });
        },
        gtl_page_close: close,
        gtl_page_can: function () { return typeof Worker !== 'undefined' && typeof Blob !== 'undefined' ? 1 : 0; },
        emscripten_notify_memory_growth: function () { u8 = null; },
        emscripten_get_now: clock,
        clock_time_get: function (id, precision, out) { mem(); dv.setBigUint64(out, BigInt(Math.round(clock() * 1e6)), true); return 0; },
        proc_exit: function (c) { throw new Error('GMTranslate: the WebAssembly module stopped with code ' + c); }
    };
    // Everything else the C library names (files, environment...) is never used: 52 is "not supported"
    function imports(module) {
        var o = {};
        WebAssembly.Module.imports(module).forEach(function (i) {
            if (!o[i.module]) o[i.module] = {};
            if (i.kind === 'function') o[i.module][i.name] = known[i.name] || function () { return 52; };
        });
        return o;
    }
    function start(instance) {
        E = instance.exports;
        if (E._initialize) E._initialize();
        ret = E.malloc(RET + 64);
    }
    function bytes(b64) {
        var s = atob(b64), b = new Uint8Array(s.length);
        for (var i = 0; i < s.length; i++) b[i] = s.charCodeAt(i);
        return b;
    }
    // Raw deflate (RFC 1951). The browser's own DecompressionStream can't be waited for, and the game starts right away
    function inflate(src, size) {
        var out = new Uint8Array(size), o = 0, i = 0, hold = 0, have = 0;
        function bits(n) {
            while (have < n) { hold |= src[i++] << have; have += 8; }
            var v = hold & ((1 << n) - 1);
            hold >>>= n; have -= n;
            return v;
        }
        function tree(lengths) {
            var count = new Uint16Array(16), next = new Uint16Array(16), symbols = new Uint16Array(lengths.length), k;
            for (k = 0; k < lengths.length; k++) count[lengths[k]]++;
            count[0] = 0;
            for (k = 1; k < 16; k++) next[k] = next[k - 1] + count[k - 1];
            for (k = 0; k < lengths.length; k++) if (lengths[k]) symbols[next[lengths[k]]++] = k;
            return { count: count, symbols: symbols };
        }
        function symbol(t) {
            var code = 0, first = 0, index = 0;
            for (var n = 1; n < 16; n++) {
                if (have === 0) { hold = src[i++]; have = 8; }
                code |= hold & 1; hold >>>= 1; have--;
                var c = t.count[n];
                if (code - c < first) return t.symbols[index + code - first];
                index += c; first = (first + c) << 1; code <<= 1;
            }
            throw new Error('damaged data');
        }
        var lenBase = [3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258];
        var lenBits = [0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0];
        var order = [16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15];
        var last, type, lit, dist, k;
        do {
            last = bits(1); type = bits(2);
            if (type === 0) {
                hold = have = 0;
                var n = src[i] | src[i + 1] << 8; i += 4;
                out.set(src.subarray(i, i + n), o); o += n; i += n;
                continue;
            }
            if (type === 1) {
                var f = new Uint8Array(288);
                f.fill(8, 0, 144); f.fill(9, 144, 256); f.fill(7, 256, 280); f.fill(8, 280, 288);
                lit = tree(f); dist = tree(new Uint8Array(30).fill(5));
            } else {
                var nl = bits(5) + 257, nd = bits(5) + 1, nc = bits(4) + 4, cl = new Uint8Array(19), all = new Uint8Array(nl + nd);
                for (k = 0; k < nc; k++) cl[order[k]] = bits(3);
                var ct = tree(cl);
                for (k = 0; k < nl + nd;) {
                    var s = symbol(ct);
                    if (s < 16) all[k++] = s;
                    else { var v = s === 16 ? all[k - 1] : 0, r = s === 16 ? 3 + bits(2) : s === 17 ? 3 + bits(3) : 11 + bits(7); while (r--) all[k++] = v; }
                }
                lit = tree(all.subarray(0, nl)); dist = tree(all.subarray(nl));
            }
            for (;;) {
                var y = symbol(lit);
                if (y < 256) { out[o++] = y; continue; }
                if (y === 256) break;
                var len = lenBase[y - 257] + bits(lenBits[y - 257]), d = symbol(dist);
                var eb = d < 4 ? 0 : (d >> 1) - 1, back = d < 4 ? d + 1 : ((2 + (d & 1)) << eb) + 1 + bits(eb);
                while (len--) { out[o] = out[o - back]; o++; }
            }
        } while (!last);
        if (o !== size) throw new Error('damaged data');
        return out;
    }
    function failed(e) { error = String(e); console.error('GMTranslate: WebAssembly did not start (' + error + '). It needs a browser of 2023 or later.'); }
    function begin(b64, size) {
        if (typeof WebAssembly === 'undefined') { failed('no WebAssembly'); return; }
        var raw;
        try { raw = inflate(bytes(b64), size); } catch (e) { failed(e); return; }
        try {
            code = new WebAssembly.Module(raw);
            start(new WebAssembly.Instance(code, imports(code)));
        } catch (e) {
            // Some browsers refuse to compile on the main thread: translate_get_support() turns to Ok a moment later
            WebAssembly.compile(raw).then(function (m) { code = m; return WebAssembly.instantiate(m, imports(m)).then(start); }).catch(failed);
        }
    }

    return {
        load: begin,
        // GameMaker's numbers; an instance id or another reference is an object here: { type, value }
        num: function (v) { return typeof v === 'number' ? v : v !== null && typeof v === 'object' && typeof v.value === 'number' ? v.value : Number(v); },
        ready: function () { return E !== null; },
        exports: function () { return E; },
        queue: function (ab, size) {
            if (E === null) return 0;
            queued.push([ab, Math.min(size, ab.byteLength), 0]);
            return 1;
        },
        // f(args, length[, result, length]): a packed call. The game's buffers are copied in, and out again when f writes to them
        packed: function (f, writes, ab, n, rab, rn) {
            if (argsSize < n || args === 0) { if (args) E.free(args); argsSize = Math.max(n * 2, 4096); args = E.malloc(argsSize); }
            mem().set(new Uint8Array(ab, 0, n), args);
            var list = queued;
            queued = [];
            list.forEach(function (q) { q[2] = put(new Uint8Array(q[0], 0, q[1])); E.__EXT_NATIVE__GMTranslate_queue_buffer(q[2], q[1]); });
            var v = rab ? f(args, n, ret, rn) : f(args, n);
            if (rab) this.result(rab, rn);
            list.forEach(function (q) { if (writes) new Uint8Array(q[0], 0, q[1]).set(mem().subarray(q[2], q[2] + q[1])); E.free(q[2]); });
            return v;
        },
        ret: function () { return ret; },
        result: function (ab, n) { n = Math.min(n, RET, ab.byteLength); new Uint8Array(ab, 0, n).set(mem().subarray(ret, ret + n)); },
        string: string,
        text: function (s, slot) {
            // two at a time
            var b = enc.encode(s === undefined || s === null ? '' : String(s)), need = 2 * (b.length + 64);
            if (textSize < need || text === 0) {
                if (slot) throw new Error('GMTranslate: text buffer');
                if (text) E.free(text);
                textSize = need * 2 + 8192; text = E.malloc(textSize);
            }
            var p = text + slot * (textSize >> 1), m = mem();
            m.set(b, p); m[p + b.length] = 0;
            return p;
        }
    };
})();

