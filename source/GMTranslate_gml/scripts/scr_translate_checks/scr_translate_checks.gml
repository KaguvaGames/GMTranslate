// The self-test: every function, with texts whose translation is known, damaged models, wrong input and calls in the wrong order.

/// A step is a method. One that waits for callbacks calls expect(n), and each callback calls arrived()
function TranslateChecks() constructor
{
    step = 0;
    done = false;
    waiting = 0;
    since = current_time;
    started = current_time;
    slowest = 0;            // frame, while watch is true
    watch = false;
    returned = false;       // did the function that started a job return already?
    bytes = -1;             // the es-en model file
    bytes_size = 0;
    reading = -1;
    spare = -1;
    first = "";
    french = -1;            // only there when the test script added translate/en-fr.gmtr

    static update = function()
    {
        if (watch) slowest = max(slowest, delta_time / 1000);
        if (waiting > 0)
        {
            if (current_time - since < 240000) return;
            check("step " + string(step) + " answers in time", false, string(waiting) + " callbacks are missing");
            waiting = 0;
        }
        if (step >= array_length(steps))
        {
            if (!done) demo_log("self-test took " + string((current_time - started) / 1000) + " s");
            done = true;
            return;
        }
        since = current_time;
        var _f = steps[step];
        step++;
        _f();
    };
    static expect = function(_n = 1) { waiting += _n; };
    static arrived = function()
    {
        waiting--;
        since = current_time;
        if (waiting < 0) check("no callback comes twice", false);
    };
    /// Translates and gives the result to _then(result)
    static ask = function(_text, _from, _to, _then, _options = undefined)
    {
        var _me = self;     // inside { } self would be the new struct
        expect();
        var _job = translate_text(_text, _from, _to, _options, method({ checks: _me, then_do: _then }, function(_r)
        {
            then_do(_r);
            checks.arrived();
        }));
        if (_job > 0) return _job;
        check("translate_text starts: " + string_copy(_text, 1, 30), false, translate_last_error());
        waiting--;
        return _job;
    };
    static has = function(_name, _text, _parts)
    {
        for (var _i = 0; _i < array_length(_parts); _i++)
            if (string_pos(string_lower(_parts[_i]), string_lower(_text)) == 0) return check(_name, false, "\"" + _parts[_i] + "\" is not in \"" + _text + "\"");
        return check(_name, true);
    };

    // -----------------------------------------------------------------------------------------------------------------
    static step_library = function()
    {
        check_eq("translate_get_version", translate_get_version(), "1.0.0");
        check_eq("translate_get_support", translate_get_support(), TranslateStatus.Ok);
        check_eq("translate_get_support_reason", translate_get_support_reason(), "");
        var _l = translate_get_languages().languages, _own = "";
        check("translate_get_languages", array_length(_l) >= 40, array_length(_l));
        for (var _i = 0; _i < array_length(_l); _i++) if (_l[_i].code == "es") _own = _l[_i].name + " " + _l[_i].own_name;
        check_eq("Spanish in both ways", _own, "Spanish Español");
        check_eq("translate_get_language_name", translate_get_language_name("fr"), "French");
        check_eq("a code with a country", translate_get_language_name("pt_BR"), "Portuguese");
        check("Chinese of Taiwan", translate_get_language_name("zh-TW") != "" && translate_get_language_name("zh-TW") != translate_get_language_name("zh-CN"), translate_get_language_name("zh-TW"));
        check_eq("a code that doesn't exist", translate_get_language_name("xx"), "");
        check_eq("an empty code", translate_get_language_name(""), "");
    };
    static step_detect = function()
    {
        var _t = [
            ["en", "Where is the key to the castle?"], ["es", "¿Dónde está la llave del castillo?"], ["fr", "Où est la clé du château ?"], ["de", "Wo ist der Schlüssel zur Burg?"],
            ["it", "Dov'è la chiave del castello?"], ["pt", "Onde está a chave do castelo? Não consigo encontrar."], ["nl", "Waar is de sleutel van het kasteel?"], ["pl", "Gdzie jest klucz do zamku?"],
            ["tr", "Kalenin anahtarı nerede?"], ["ru", "Где ключ от замка?"], ["uk", "Де ключ від замку? Я його не бачу."], ["cs", "Kde je klíč od hradu?"], ["sv", "Var är nyckeln till slottet?"],
            ["fi", "Missä on linnan avain?"], ["hu", "Hol van a kastély kulcsa?"], ["ro", "Unde este cheia castelului?"], ["vi", "Chìa khóa của lâu đài ở đâu?"], ["id", "Di mana kunci istana itu?"],
            ["el", "Πού είναι το κλειδί του κάστρου;"], ["ja", "お城の鍵はどこですか？"], ["ko", "성의 열쇠는 어디에 있나요?"], ["zh", "城堡的钥匙在哪里？"], ["zh-hant", "城堡的鑰匙在哪裡？我們找不到。"],
            ["ar", "أين مفتاح القلعة؟"], ["fa", "کلید قلعه کجاست؟"], ["he", "איפה המפתח לטירה?"], ["hi", "महल की चाबी कहाँ है?"], ["th", "กุญแจปราสาทอยู่ที่ไหน"]];
        var _good = 0, _bad = "";
        for (var _i = 0; _i < array_length(_t); _i++)
        {
            var _d = translate_detect(_t[_i][1], undefined);
            if (_d.language == _t[_i][0]) _good++;
            else _bad += _t[_i][0] + " -> " + _d.language + "  ";
        }
        check("translate_detect: 28 languages", _good >= 27, string(_good) + " right. " + _bad);
        var _s = translate_detect("¿Dónde está la llave del castillo?", undefined);
        check("it is sure", _s.probability > 0.8 && _s.probability <= 1.001, _s.probability);
        check("the guesses", array_length(_s.guesses) >= 1 && _s.guesses[0].language == "es" && _s.guesses[0].name == "Spanish", _s.guesses);
        check_eq("nothing in an empty text", translate_detect("", undefined).language, "");
        check_eq("nothing in numbers and pictures", translate_detect("123 😀 !?", undefined).language, "");
        check_eq("a link says nothing", translate_detect("https://example.com/hello-world", undefined).language, "");
        check_eq("placeholders don't count", translate_detect("{the_player_is_here} está aquí, amigo mío", undefined).language, "es");
        var _p = translate_detect("no", ["es"]), _q = translate_detect("no", undefined), _pp = 0, _qp = 0;
        for (var _i = 0; _i < array_length(_p.guesses); _i++) if (_p.guesses[_i].language == "es") _pp = _p.guesses[_i].probability;
        for (var _i = 0; _i < array_length(_q.guesses); _i++) if (_q.guesses[_i].language == "es") _qp = _q.guesses[_i].probability;
        check("likely languages count more", _pp > _qp, string(_pp) + " and " + string(_qp));
    };
    static step_facts = function()
    {
        var _m = global.demo_models[0], _i = translate_model_get_info(_m);
        check("translate_model_get_info", _i.ready && _i.model == _m && _i.from_language == "en" && _i.to_language == "es" && _i.status == TranslateStatus.Ok, _i);
        check("its licence and source", _i.license == "MPL-2.0" && string_pos("mozilla", string_lower(_i.source)) > 0 && _i.name != "", _i);
        check("its memory", _i.memory_bytes > 10000000 && _i.memory_bytes < 100000000, _i.memory_bytes);
        check("translate_model_is_ready", translate_model_is_ready(_m));
        check("not a model", !translate_model_is_ready(987654) && !translate_model_is_ready(-1));
        check_eq("the facts of no model", translate_model_get_info(987654).status, TranslateStatus.InvalidHandle);
        check("translate_last_error", string_pos("987654", translate_last_error()) > 0, translate_last_error());
        check("translate_get_models", array_length(translate_get_models().models) >= 2);
        check_eq("translate_can: directly", translate_can("en", "es"), TranslateRoute.Direct);
        check_eq("translate_can: with a country", translate_can("EN_us", "es-MX"), TranslateRoute.Direct);
        check_eq("translate_can: the same", translate_can("es", "es"), TranslateRoute.Same);
        check_eq("translate_can: no", translate_can("en", "de"), TranslateRoute.None);
        check_eq("translate_can: nonsense", translate_can("", "?"), TranslateRoute.None);
        var _s = translate_get_stats();
        check("translate_get_stats", _s.models >= 2 && _s.model_bytes > 20000000 && _s.jobs == 0, _s);
        french = translate_model_load("translate/en-fr.gmtr", undefined);     // without a callback: nobody hears that it isn't there
    };
    static step_text = function()
    {
        returned = false;
        var _me = self;
        var _job = ask("The dragon is sleeping in the castle.", "en", "es", method({ checks: _me }, function(_r)
        {
            check("the callback comes after the call", checks.returned);
            checks.has("a translation", _r.text, ["dragón", "castillo"]);
            check("its facts", _r.status == TranslateStatus.Ok && _r.error_message == "" && _r.original == "The dragon is sleeping in the castle." && _r.from_language == "en" && _r.to_language == "es"
                && _r.from_probability == 1 && _r.route == TranslateRoute.Direct && !_r.cached && _r.process_ms > 0 && _r.job > 0, _r);
        }));
        returned = true;
        check("translate_is_active", translate_is_active(_job));
        ask("El rey perdió su corona en el bosque.", "es", "en", method({ checks: _me }, function(_r) { checks.has("the other way", _r.text, ["king", "crown", "forest"]); }));
        ask("Good morning. The shop is closed today. Come back tomorrow!", "en", "es", method({ checks: _me }, function(_r) { checks.has("three sentences", _r.text, ["Buenos días", "tienda", "mañana"]); }));
        expect();
        translate_text("Hello, my friend.", "en", "es", undefined, undefined);  // nobody wants to know
        translate_text("The end.", "en", "es", undefined, method(self, function(_r) { check("after a job without a callback", _r.status == TranslateStatus.Ok); arrived(); }));
    };
    static step_keep = function()
    {
        var _me = self;
        var _list = [
            ["Hello {name}, you have {0} new messages!", ["{name}", "{0}", "mensajes"]],
            ["Player %s killed %d goblins with the $weapon$.", ["%s", "%d", "$weapon$", "goblins"]],
            ["DragonSlayer99 joined the game.", ["DragonSlayer99", "juego"]],
            ["You need 1,250.75 gold for 3x potions.", ["1,250.75", "3x", "oro"]],
            ["Press [E] to open the door, [b]now[/b]!", ["[E]", "[b]", "[/b]", "puerta"]],
            ["Read https://example.com/rules?id=5 before you play.", ["https://example.com/rules?id=5"]],
            ["Write to help@example.com when something is wrong.", ["help@example.com"]],
            ["The game starts at 10:30.", ["10:30"]],
            ["You have 5 lives and 12 coins, and 7 enemies remain.", ["5", "12", "7"]],
            ["Give the <color=#ff0000>red</color> flower to @Mateo_77.", ["<color=#ff0000>", "</color>", "@Mateo_77"]],
            ["Type /join room-5 to enter.", ["/join"]],
            ["Attack + 25% for %d seconds", ["25", "%d", "segundos"]]];
        for (var _i = 0; _i < array_length(_list); _i++)
            ask(_list[_i][0], "en", "es", method({ checks: _me, parts: _list[_i][1] }, function(_r) { checks.has("kept: " + _r.original, _r.text, parts); }));
        ask("Tienes {count} mensajes de %s.", "es", "en", method({ checks: _me }, function(_r) { checks.has("kept the other way", _r.text, ["{count}", "%s", "message"]); }));
        ask("Great job! 😀👍🏽", "en", "es", method({ checks: _me }, function(_r) { checks.has("emojis at the end", _r.text, ["trabajo", "😀👍🏽"]); }));
        ask("😍 I love ❤️ this game", "en", "es", method({ checks: _me }, function(_r) { checks.has("emojis in the middle", _r.text, ["😍", "❤️", "juego"]); }));
        ask("WHERE IS THE KEY?", "en", "es", method({ checks: _me }, function(_r)
        {
            check("shouting stays shouting", _r.text == string_upper(_r.text) && string_pos("LLAVE", _r.text) > 0, _r.text);
        }));
    };
    static step_lines = function()
    {
        var _me = self;
        ask("New game\nSettings\n\n   Quit  ", "en", "es", method({ checks: _me }, function(_r)
        {
            var _l = string_split(_r.text, "\n");
            check("lines stay lines", array_length(_l) == 4 && _l[2] == "" && string_copy(_l[3], 1, 3) == "   " && string_copy(_l[3], string_length(_l[3]) - 1, 2) == "  " && string_length(_l[0]) > 4, _r.text);
        }));
        ask("One apple.\r\nTwo apples.\r\n", "en", "es", method({ checks: _me }, function(_r)
        {
            check("Windows lines stay Windows lines", string_count("\r\n", _r.text) == 2 && string_count("manzana", _r.text) == 2, _r.text);
        }));
    };
    static step_names = function()
    {
        var _me = self, _o = new TranslateOptions();
        _o.names = ["Shadow Wolf", "Rose"];
        ask("Shadow Wolf gave the flower to Rose.", "en", "es", method({ checks: _me }, function(_r) { checks.has("names in the options", _r.text, ["Shadow Wolf", "Rose", "flor"]); }), _o);
        check_eq("translate_set_names", translate_set_names(["Night Queen"]), TranslateStatus.Ok);
        ask("Night Queen opened the gate.", "en", "es", method({ checks: _me }, function(_r) { checks.has("names for all", _r.text, ["Night Queen"]); }));
        translate_set_names([]);
        ask("Night Queen opened the gate.", "en", "es", method({ checks: _me }, function(_r) { check("names were forgotten, also by the memory", string_pos("Night Queen", _r.text) == 0, _r.text); }));
    };
    static step_auto = function()
    {
        var _me = self;
        ask("¿Quién tiene la espada?", "auto", "en", method({ checks: _me }, function(_r)
        {
            checks.has("auto: Spanish", _r.text, ["sword"]);
            check("auto: it says so", _r.from_language == "es" && _r.from_probability > 0.5 && _r.from_probability <= 1.001, _r);
        }));
        ask("Who has the sword?", "auto", "en", method({ checks: _me }, function(_r) { check("the right language already", _r.text == _r.original && _r.route == TranslateRoute.Same && _r.from_language == "en", _r); }));
        ask("", "auto", "en", method({ checks: _me }, function(_r) { check("an empty text", _r.text == "" && _r.status == TranslateStatus.Ok, _r); }));
        ask("  \n ", "en", "es", method({ checks: _me }, function(_r) { check("only spaces", _r.text == "  \n ", _r); }));
        ask("123 :) !!", "en", "es", method({ checks: _me }, function(_r) { check("no words", _r.text == "123 :) !!", _r); }));
        ask("Wo ist der Schlüssel zur Burg?", "auto", "en", method({ checks: _me }, function(_r) { check("auto: no model for it", _r.status == TranslateStatus.NoModel && _r.from_language == "de" && _r.error_message != "", _r); }));
    };
    static step_batch = function()
    {
        var _me = self;     // inside { } self would be the new struct
        expect();
        var _t = ["Good night.", "Buenas noches, capitán.", "", "The ship leaves at dawn.", "{x}"];
        var _job = translate_batch(_t, "auto", "es", undefined, method({ checks: _me, texts: _t }, function(_r)
        {
            check("translate_batch", _r.status == TranslateStatus.Ok && array_length(_r.results) == 5 && _r.job > 0 && _r.process_ms > 0, _r);
            if (array_length(_r.results) == 5)
            {
                checks.has("its first text", _r.results[0].text, ["noches"]);
                check("one is Spanish already", _r.results[1].text == texts[1] && _r.results[1].route == TranslateRoute.Same, _r.results[1]);
                check("an empty one", _r.results[2].text == "", _r.results[2]);
                checks.has("its fourth text", _r.results[3].text, ["amanecer"]);
                check_eq("only a placeholder", _r.results[4].text, "{x}");
                check("the originals", _r.results[3].original == texts[3] && _r.results[3].job == _r.job);
            }
            checks.arrived();
        }));
        check("translate_batch returns a job", _job > 0, translate_last_error());
        expect();
        translate_batch(["A red house", "Ein rotes Haus und ein großer Garten"], "auto", "es", undefined, method(self, function(_r)
        {
            check("one text without a model doesn't spoil the others", _r.status == TranslateStatus.NoModel && _r.results[0].status == TranslateStatus.Ok && _r.results[1].status == TranslateStatus.NoModel, _r);
            arrived();
        }));
    };
    static step_cache = function()
    {
        translate_cache_clear();
        check_eq("translate_cache_clear", translate_get_stats().cache_texts, 0);
        var _me = self;
        ask("The bridge is broken.", "en", "es", method({ checks: _me }, function(_r)
        {
            checks.first = _r.text;
            check("not remembered yet", !_r.cached);
            check("now it is", translate_get_stats().cache_texts == 1 && translate_get_stats().cache_bytes > 0, translate_get_stats());
        }));
    };
    static step_cache_again = function()
    {
        var _me = self, _o = new TranslateOptions();
        ask("The bridge is broken.", "en", "es", method({ checks: _me }, function(_r) { check("remembered", _r.cached && _r.text == checks.first && _r.original == "The bridge is broken.", _r); }));
        _o.cache = false;
        ask("The bridge is broken.", "en", "es", method({ checks: _me }, function(_r) { check("not when the game doesn't want it", !_r.cached && _r.text == checks.first, _r); }), _o);
        expect();
        translate_batch(["The bridge is broken.", "The river is deep."], "en", "es", undefined, method(self, function(_r)
        {
            check("a batch remembers a part", _r.results[0].cached && !_r.results[1].cached && _r.results[0].text == first && _r.results[1].text != "", _r);
            check_eq("translate_cache_set_limit", translate_cache_set_limit(0), TranslateStatus.Ok);
            check_eq("no memory, nothing remembered", translate_get_stats().cache_texts, 0);
            check_eq("a wrong limit", translate_cache_set_limit(-5), TranslateStatus.InvalidArgument);
            translate_cache_set_limit(1000000);
            arrived();
        }));
    };
    static many = function(_n)
    {
        var _t = [];
        for (var _i = 0; _i < _n; _i++) array_push(_t, "The guard number " + string(_i) + " saw a stranger near the northern gate after midnight, but nobody believed him.");
        return _t;
    };
    static step_cancel = function()
    {
        var _me = self;     // inside { } self would be the new struct
        expect(2);
        var _big = translate_batch(many(300), "en", "es", undefined, method(self, function(_r)
        {
            check("a cancelled batch says so", _r.status == TranslateStatus.Cancelled && array_length(_r.results) == 300 && _r.results[299].status == TranslateStatus.Cancelled && _r.error_message != "", _r.status);
            arrived();
        }));
        // asked for later, answered first; then the batch is cancelled in the middle
        translate_text("Is anybody there?", "en", "es", undefined, method({ checks: _me, big: _big }, function(_r)
        {
            check("a chat line doesn't wait for a batch", translate_is_active(big) && _r.status == TranslateStatus.Ok, _r);
            check_eq("translate_cancel", translate_cancel(big), TranslateStatus.Ok);
            checks.arrived();
        }));
    };
    static step_cancel_all = function()
    {
        var _me = self;     // inside { } self would be the new struct
        check_eq("cancel what doesn't exist", translate_cancel(987654), TranslateStatus.InvalidHandle);
        check("nothing is active", !translate_is_active(987654) && translate_get_stats().jobs == 0);
        expect(3);
        for (var _i = 0; _i < 3; _i++) translate_batch(many(100), "en", "es", undefined, method(self, function(_r) { check_eq("translate_cancel_all reaches everybody", _r.status, TranslateStatus.Cancelled); arrived(); }));
        check_eq("translate_cancel_all", translate_cancel_all(), 3);
        ask("The storm is over.", "en", "es", method({ checks: _me }, function(_r) { checks.has("translating goes on after it", _r.text, ["tormenta"]); }));
    };
    static step_wrong = function()
    {
        var _no = function(_r) { check("no callback for a job that did not start", false); };
        check_eq("no language", translate_text("Hello", "", "es", undefined, _no), TranslateStatus.InvalidArgument);
        check_eq("not a language", translate_text("Hello", "en", "Spanish!", undefined, _no), TranslateStatus.InvalidArgument);
        check_eq("to auto", translate_text("Hello", "en", "auto", undefined, _no), TranslateStatus.InvalidArgument);
        check("the reason in words", translate_last_error() != "", translate_last_error());
        check_eq("an empty batch", translate_batch([], "en", "es", undefined, _no), TranslateStatus.InvalidArgument);
        check_eq("much too long", translate_text(string_repeat("Hello there. ", 90000), "en", "es", undefined, _no), TranslateStatus.InvalidArgument);
        check_eq("free what doesn't exist", translate_model_free(987654), TranslateStatus.InvalidHandle);
        check_eq("a file without a name", translate_model_load("", _no), TranslateStatus.InvalidArgument);
        expect();
        translate_model_load("translate/nothing-here.gmtr", method(self, function(_i) { check("a file that isn't there", !_i.ready && _i.status == TranslateStatus.FileNotFound && _i.error_message != "", _i); translate_model_free(_i.model); arrived(); }));
        // no model for German: said at once or by the callback, but always said
        var _g = translate_text("Hello", "en", "de", undefined, method(self, function(_r) { check("no model for German", _r.status == TranslateStatus.NoModel && string_pos("de", _r.error_message) > 0 && _r.text == "", _r); arrived(); }));
        if (_g > 0) expect();
        else check_eq("no model for German", _g, TranslateStatus.NoModel);
    };
    static step_odd_texts = function()
    {
        var _me = self, _long = "";
        for (var _i = 0; _i < 25; _i++) _long += "The merchant sells " + string(_i + 2) + " old maps, and the captain, who never sleeps, buys all of them without a word, ";
        ask(_long, "en", "es", method({ checks: _me }, function(_r) { checks.has("a sentence that doesn't end", _r.text, ["2", "13", "26", "mapas"]); }));
        ask(string_repeat("a", 3000) + "!", "en", "es", method({ checks: _me }, function(_r) { check("one endless word costs no time", _r.text == _r.original && _r.process_ms < 1000, _r.process_ms); }));
        ask(string_repeat("?!", 1500) + " what", "en", "es", method({ checks: _me }, function(_r) { check("only signs", _r.status == TranslateStatus.Ok && _r.text != "", string_length(_r.text)); }));
        ask("{{{ [[ << %%% $$ \\ @ # / {a", "en", "es", method({ checks: _me }, function(_r) { check("broken placeholders", _r.status == TranslateStatus.Ok && _r.text != "", _r); }));
        ask("QZ1 QZ2 ZX1 XQ1 {a} 7713 {b}", "en", "es", method({ checks: _me }, function(_r) { checks.has("a text that looks like our own marks", _r.text, ["{a}", "{b}", "7713"]); }));
        ask("日本語 Ελληνικά עברית ﷽ 𝕳𝖊𝖑𝖑𝖔", "en", "es", method({ checks: _me }, function(_r) { check("letters the model doesn't know", _r.status == TranslateStatus.Ok, _r); }));
        ask(string_repeat("{a}", 60) + " hello", "en", "es", method({ checks: _me }, function(_r) { check("sixty placeholders", string_count("{a}", _r.text) == 60, _r.text); }));
    };
    static step_broken_read = function()
    {
        expect();
        if (os_browser == browser_not_a_browser)
        {
            bytes = buffer_load("translate/es-en.gmtr");
            if (bytes >= 0) bytes_size = buffer_get_size(bytes);
            arrived();
            return;
        }
        bytes = buffer_create(1, buffer_grow, 1);
        reading = buffer_load_async(bytes, "translate/es-en.gmtr", 0, -1);
    };
    /// Save/Load event
    static loaded = function()
    {
        if (async_load[? "id"] != reading) return;
        reading = -1;
        bytes_size = async_load[? "status"] ? buffer_get_size(bytes) : 0;   // a little more than the file in a browser: that must not matter
        arrived();
    };
    static broken = function(_name, _size)
    {
        var _me = self;     // inside { } self would be the new struct
        expect();
        var _m = translate_model_load_buffer(bytes, 0, _size, method({ checks: _me, about: _name }, function(_i)
        {
            check(about, !_i.ready && _i.status == TranslateStatus.LoadFailed && _i.error_message != "", _i);
            translate_model_free(_i.model);
            checks.arrived();
        }));
        if (_m > 0) return;
        check(_name + " starts", false, translate_last_error());
        waiting--;
    };
    static step_broken = function()
    {
        if (!check("the model file as a buffer", bytes_size > 1000000, bytes_size)) return;
        broken("a model cut in half", 10000000);
        broken("only 10 bytes of it", 10);
        broken("only its head", 300);
        check_eq("no bytes", translate_model_load_buffer(bytes, 0, 0, undefined), TranslateStatus.InvalidArgument);
        check_eq("bytes behind the end", translate_model_load_buffer(bytes, bytes_size - 100, 1000, undefined), TranslateStatus.InvalidArgument);
        check_eq("bytes before the start", translate_model_load_buffer(bytes, -4, 1000, undefined), TranslateStatus.InvalidArgument);
        // where the file really ends: a browser's buffer is longer
        var _end = 16 + buffer_peek(bytes, 8, buffer_u32), _parts = buffer_peek(bytes, 12, buffer_u32);
        repeat (_parts) _end += 20 + buffer_peek(bytes, _end + 12, buffer_u32);
        check("the parts fill the file", _end > 1000000 && _end <= bytes_size, _end);
        // one wrong byte at many places. The call copies the bytes, so they can be put back at once
        var _places = [0, 4, 8, 12, 400, 5000, 1000000, _end div 3, _end div 2, _end - 200000];
        for (var _i = 0; _i < array_length(_places); _i++)
        {
            var _was = buffer_peek(bytes, _places[_i], buffer_u8);
            buffer_poke(bytes, _places[_i], buffer_u8, 255 - _was);
            broken("byte " + string(_places[_i]) + " is wrong", bytes_size);
            buffer_poke(bytes, _places[_i], buffer_u8, _was);
        }
    };
    static step_buffer = function()
    {
        expect(3);
        spare = translate_model_load_buffer(bytes, 0, bytes_size, method(self, function(_i) { check("a model from a buffer", _i.ready && _i.from_language == "es", _i); arrived(); }));
        // the call copied it, so the buffer can go
        buffer_delete(bytes);
        bytes = -1;
        translate_text("La luna brilla sobre el mar.", "es", "en", undefined, method(self, function(_r) { has("asked for while a model loads", _r.text, ["moon", "sea"]); arrived(); }));
        var _m = translate_model_load("translate/es-en.gmtr", method(self, function(_i) { check("freed while it loads", !_i.ready && _i.status == TranslateStatus.Cancelled, _i); arrived(); }));
        check_eq("translate_model_free while it loads", translate_model_free(_m), TranslateStatus.Ok);
    };
    static step_free = function()
    {
        var _me = self;     // inside { } self would be the new struct
        // the older of two equal models goes; the other one does its work
        check_eq("translate_model_free", translate_model_free(global.demo_models[1]), TranslateStatus.Ok);
        check_eq("free it again", translate_model_free(global.demo_models[1]), TranslateStatus.InvalidHandle);
        global.demo_models[1] = spare;
        ask("El tren llega tarde.", "es", "en", method({ checks: _me }, function(_r) { checks.has("the second model takes over", _r.text, ["train", "late"]); }));
    };
    static step_through_english = function()
    {
        var _i = translate_model_get_info(french);
        if (!_i.ready)
        {
            demo_log("NOTE translate/en-fr.gmtr is not there: Spanish -> French through English was not tested");
            translate_model_free(french);
            return;
        }
        var _me = self;
        check_eq("translate_can: through English", translate_can("es", "fr"), TranslateRoute.ViaEnglish);
        check_eq("translate_can: not back", translate_can("fr", "es"), TranslateRoute.None);
        ask("El caballo blanco de {name} corre hacia la montaña.", "es", "fr", method({ checks: _me }, function(_r)
        {
            checks.has("Spanish to French", _r.text, ["cheval blanc", "montagne", "{name}"]);
            check_eq("its route", _r.route, TranslateRoute.ViaEnglish);
            check_eq("translate_model_free: French", translate_model_free(checks.french), TranslateStatus.Ok);
        }));
    };
    static step_speed = function()
    {
        var _me = self;     // inside { } self would be the new struct
        watch = true;
        slowest = 0;
        expect();
        var _t = ["Hello everyone! Who wants to play another round?", "I need help at the north gate, there are too many goblins.", "Good game, that was really close!", "Can you give me some potions before the boss fight?",
            "Wait for me, I am still in the shop.", "Where did you find that sword?", "Let's meet at the old bridge in five minutes.", "Sorry, my internet is very slow today.",
            "Don't open the chest, it is a trap!", "Thank you for your help, my friend.", "We should attack the tower from behind.", "See you tomorrow at the same time."];
        translate_cache_clear();
        translate_batch(_t, "en", "es", undefined, method({ checks: _me, texts: _t }, function(_r)
        {
            var _words = 0, _all = "";
            for (var _i = 0; _i < array_length(texts); _i++)
            {
                _words += string_count(" ", texts[_i]) + 1;
                _all += _r.results[_i].text + "\n";
            }
            checks.watch = false;
            demo_log("SPEED " + string(round(_words / _r.process_ms * 1000)) + " words a second, " + string(round(_r.process_ms / 12)) + " ms for a chat line, slowest frame meanwhile " + string(round(checks.slowest)) + " ms");
            demo_log("SUM " + md5_string_utf8(_all));
            demo_log(string_replace_all(_all, "\n", " | "));
            check("twelve lines", _r.status == TranslateStatus.Ok, _r);
            checks.arrived();
        }));
    };
    static step_shutdown = function()
    {
        // with work to do: it must end, and tell everybody
        expect(2);
        translate_batch(many(200), "en", "es", undefined, method(self, function(_r) { check("translate_shutdown tells the batch", _r.status == TranslateStatus.Cancelled && array_length(_r.results) == 200, _r.status); arrived(); }));
        translate_model_load("translate/es-en.gmtr", method(self, function(_i) { check_eq("translate_shutdown tells the model", _i.status, TranslateStatus.Cancelled); arrived(); }));
        var _t = get_timer();
        check_eq("translate_shutdown", translate_shutdown(), TranslateStatus.Ok);
        check("it doesn't take long", get_timer() - _t < 2000000, get_timer() - _t);
        var _s = translate_get_stats();
        check("after it there is nothing", _s.models == 0 && _s.jobs == 0 && _s.cache_texts == 0, _s);
        check_eq("shut down twice", translate_shutdown(), TranslateStatus.Ok);
    };
    static step_again = function()
    {
        var _me = self;     // inside { } self would be the new struct
        // and everything works again
        expect(2);
        global.demo_models[0] = translate_model_load("translate/en-es.gmtr", method(self, function(_i) { check("a model after translate_shutdown", _i.ready, _i); arrived(); }));
        global.demo_models[1] = translate_model_load("translate/es-en.gmtr", method(self, function(_i) { check("another one", _i.ready, _i); arrived(); }));
        ask("The sun is rising.", "en", "es", method({ checks: _me }, function(_r) { checks.has("it translates again", _r.text, ["sol"]); }));
    };
    static destroy = function()
    {
        if (bytes >= 0) buffer_delete(bytes);
        bytes = -1;
    };

    // last: a static exists only after its line has run
    steps = [
        step_library, step_detect, step_facts, step_text, step_keep, step_lines, step_names, step_auto, step_batch, step_cache, step_cache_again, step_cancel, step_cancel_all,
        step_wrong, step_odd_texts, step_broken_read, step_broken, step_buffer, step_free, step_through_english, step_speed, step_shutdown, step_again
    ];
    for (var _i = 0; _i < array_length(steps); _i++) steps[_i] = method(self, steps[_i]);
}
