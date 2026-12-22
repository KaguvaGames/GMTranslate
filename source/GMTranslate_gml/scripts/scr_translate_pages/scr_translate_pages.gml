// The demo's pages. Each has update(), draw(x, y, w, h) and destroy().

// ---- Write: type a text, choose the languages, see the translation and how long it took ---------------------------------------

function WritePage() constructor
{
    static from_codes = ["auto", "en", "es"];
    static from_names = ["Any language", "English", "Español"];
    static to_codes = ["es", "en"];
    static to_names = ["to Español", "to English"];
    static examples = [
        "Hello! Do you want to join our team? We need a healer for the castle.",
        "¿Dónde están todos? He perdido la llave y el dragón me está siguiendo.",
        "DragonSlayer99, take {count} potions and meet me at 10:30 near the [b]old bridge[/b]!"];
    from_choice = 0;
    to_choice = 0;
    text = "";
    wait = -1;          // seconds until the text is translated; -1: nothing to do
    job = -1;
    result = undefined;
    message = "Write something, or press an example.";
    auto_step = 0;
    presser = new DemoPresser();
    keyboard_string = "";

    static write_text = function(_text)
    {
        text = _text;
        keyboard_string = _text;
        wait = 0;
    };
    static start = function()
    {
        wait = -1;
        translate_cancel(job);      // an answer to an older text is of no use any more
        if (string_trim(text) == "")
        {
            result = undefined;
            return;
        }
        job = translate_text(text, from_codes[from_choice], to_codes[to_choice], undefined, method(self, answered));
        if (job < 0) message = translate_last_error();
    };
    static answered = function(_r)
    {
        if (_r.job != job) return;
        result = _r;
        if (_r.status != TranslateStatus.Ok)
        {
            message = _r.error_message;
            return;
        }
        var _from = from_codes[from_choice] == "auto" && _r.from_language != "" ? translate_get_language_name(_r.from_language) + " (" + string(round(_r.from_probability * 100)) + "% sure). " : "";
        message = _from + (_r.route == TranslateRoute.Same ? "Nothing to translate." : (_r.cached ? "Remembered from before." : string_format(_r.process_ms, 1, 1) + " ms on this device."));
    };
    static update = function()
    {
        if (!demo_ready()) return;
        if (!global.autotest && keyboard_string != text)
        {
            if (string_length(keyboard_string) > 400) keyboard_string = string_copy(keyboard_string, 1, 400);
            text = keyboard_string;
            wait = 0.25;            // not after every single letter
        }
        if (wait >= 0)
        {
            wait -= delta_time / 1000000;
            if (wait < 0) start();
        }
        if (global.autotest) act();
    };
    static act = function()
    {
        if (auto_step == 0)
        {
            write_text(examples[0]);
            auto_step = 1;
        }
        else if (auto_step == 1 && result != undefined)
        {
            check("Write: a translation", result.status == TranslateStatus.Ok && result.from_language == "en" && string_pos("equipo", result.text) > 0, result);
            auto_step = 10;
            presser.pause = 0.4;    // until it is on the screen
        }
        else if (auto_step == 10)
        {
            presser.pause -= delta_time / 1000000;
            if (presser.pause > 0) return;
            demo_screenshot("write");
            auto_step = 2;
        }
        else if (auto_step == 2 && presser.update()) auto_step = 3;
        else if (auto_step == 3 && !translate_is_active(job) && wait < 0)
        {
            check("Write: every button was pressed", array_length(presser.pressed) >= 8, presser.pressed);
            check("Write: no problem after it", result == undefined || result.status == TranslateStatus.Ok, result);
            auto_step = 4;
            demo_next();
        }
    };
    static draw = function(_x, _y, _w, _h)
    {
        var _b = (_w - 20) / 3;
        for (var _i = 0; _i < 3; _i++)
            if (demo_button(_x + _i * (_b + 10), _y, _b, 50, from_names[_i], from_choice == _i))
            {
                from_choice = _i;
                wait = 0;
            }
        _y += 60;
        _b = (_w - 10) / 2;
        for (var _i = 0; _i < 2; _i++)
            if (demo_button(_x + _i * (_b + 10), _y, _b, 50, to_names[_i], to_choice == _i))
            {
                to_choice = _i;
                wait = 0;
            }
        _y += 64;
        draw_set_colour(#232833);
        demo_box(_x, _y, _x + _w, _y + 150);
        if (os_type == os_android || os_type == os_ios)
            if (point_in_rectangle(device_mouse_x_to_gui(0), device_mouse_y_to_gui(0), _x, _y, _x + _w, _y + 150) && mouse_check_button_pressed(mb_left))
                keyboard_virtual_show(kbv_type_default, kbv_returnkey_default, kbv_autocapitalize_sentences, true);
        demo_text(_x + 14, _y + 10, _w - 28, text + (current_time mod 1000 < 500 ? "|" : ""));
        _y += 164;
        if (result != undefined) _y = max(_y + 90, demo_text(_x + 14, _y, _w - 28, result.text, #9BE28A, string_length(result.text) < 90 ? fnt_translate_big : fnt_translate));
        else _y += 90;
        _y = demo_text(_x + 14, _y, _w - 28, message, #A0A8B8);
        _b = (_w - 30) / 4;
        for (var _i = 0; _i < 3; _i++)
            if (demo_button(_x + _i * (_b + 10), _y, _b, 50, "Example " + string(_i + 1))) write_text(examples[_i]);
        if (demo_button(_x + 3 * (_b + 10), _y, _b, 50, "Clear")) write_text("");
    };
    static destroy = function() { translate_cancel(job); };
}

// ---- Chat: players write in their own language, everybody reads in theirs -------------------------------------------------------

function ChatPage() constructor
{
    static script = [
        ["Mateo_77", "¡Hola a todos! ¿Quién quiere jugar otra partida?"],
        ["Emma", "Me! But this time I want to be the archer."],
        ["Lucía", "Emma, tú cubres la torre y yo busco el tesoro."],
        ["DragonSlayer99", "Careful, there are 12 goblins behind the gate."],
        ["Mateo_77", "Ya los veo. ¡Necesito ayuda, me queda poca vida!"],
        ["Emma", "Hold on, Mateo_77, I am coming with the potions!"],
        ["Lucía", "¡Lo tengo! El tesoro es nuestro. Buen trabajo, equipo."],
        ["DragonSlayer99", "That was close. Same time tomorrow?"]];
    static name_colours = [ #F2B75B, #7FC8F8, #E58FB9, #9BE28A];
    static players = ["Mateo_77", "Emma", "Lucía", "DragonSlayer99"];
    mine = "en";
    lines = [];
    next = 0;
    clock = 0;
    total_ms = 0;
    answers = 0;
    auto_step = 0;
    presser = new DemoPresser();
    translate_set_names(players);

    static add_line = function(_i)
    {
        var _l = { who: script[_i][0], said: script[_i][1], shown: "" };
        array_push(lines, _l);
        if (array_length(lines) > 6) array_delete(lines, 0, 1);
        ask(_l);
    };
    static ask = function(_line)
    {
        var _me = self;     // inside { } self would be the new struct
        _line.shown = "...";
        translate_text(_line.said, "auto", mine, undefined, method({ line: _line, page: _me }, function(_r)
        {
            // when it did not work, the player still sees what was said
            line.shown = _r.status == TranslateStatus.Ok ? _r.text : line.said;
            page.total_ms += _r.process_ms;
            page.answers++;
        }));
    };
    static speak = function(_language)
    {
        mine = _language;
        for (var _i = 0; _i < array_length(lines); _i++) ask(lines[_i]);
    };
    static restart = function()
    {
        translate_cancel_all();
        lines = [];
        next = 0;
        clock = 0;
    };
    // true when every line has its answer: a job leaves translate_get_stats().jobs when it is done,
    // and its callback comes one frame later
    static answered = function()
    {
        if (translate_get_stats().jobs != 0) return false;
        for (var _i = 0; _i < array_length(lines); _i++) if (lines[_i].shown == "...") return false;
        return true;
    };
    static update = function()
    {
        if (!demo_ready()) return;
        clock -= delta_time / 1000000;
        if (clock <= 0 && next < array_length(script))
        {
            add_line(next);
            next++;
            clock = global.autotest ? 0.3 : 2.2;
        }
        if (!global.autotest) return;
        if (auto_step == 0 && next == array_length(script) && answered())
        {
            var _last = lines[array_length(lines) - 2];
            check("Chat: Spanish line in English", string_pos("treasure", string_lower(_last.shown)) > 0, _last);
            check("Chat: a name stays", string_pos("Mateo_77", lines[array_length(lines) - 3].shown) > 0, lines[array_length(lines) - 3]);
            check("Chat: my own language stays", lines[array_length(lines) - 1].shown == lines[array_length(lines) - 1].said, lines[array_length(lines) - 1]);
            auto_step = 10;
            presser.pause = 0.4;    // until it is on the screen
        }
        else if (auto_step == 10)
        {
            presser.pause -= delta_time / 1000000;
            if (presser.pause > 0) return;
            demo_screenshot("chat");
            auto_step = 1;
        }
        else if (auto_step == 1 && presser.update()) auto_step = 2;
        else if (auto_step == 2 && next == array_length(script) && answered())
        {
            check("Chat: every button was pressed", array_length(presser.pressed) >= 3, presser.pressed);
            auto_step = 3;
            demo_next();
        }
    };
    static draw = function(_x, _y, _w, _h)
    {
        var _b = (_w - 20) / 3;
        if (demo_button(_x, _y, _b, 50, "I read English", mine == "en")) speak("en");
        if (demo_button(_x + _b + 10, _y, _b, 50, "Leo español", mine == "es")) speak("es");
        if (demo_button(_x + 2 * (_b + 10), _y, _b, 50, "Start again")) restart();
        _y += 64;
        for (var _i = 0; _i < array_length(lines); _i++)
        {
            var _l = lines[_i], _p = max(0, array_get_index(players, _l.who));
            draw_set_colour(name_colours[_p]);
            draw_text(_x, _y, _l.who);
            var _in = _x + string_width("DragonSlayer99") + 24;
            _y = demo_text(_in, _y, _x + _w - _in, _l.shown);
            if (_l.shown != _l.said) _y = demo_text(_in, _y - 8, _x + _w - _in, _l.said, #697184);
        }
        if (answers > 0) demo_text(_x, global.gui_h - 44, _w, "No text left this device. " + string_format(total_ms / answers, 1, 1) + " ms for a line on average.", #A0A8B8);
    };
    static destroy = function()
    {
        translate_cancel_all();
        translate_set_names([]);
    };
}

// ---- Game texts: a whole list in one job ----------------------------------------------------------------------------------------

function GamePage() constructor
{
    static texts = [
        "New game", "Continue", "Settings", "Quit",
        "The old lighthouse has been dark for years.", "Find {count} pieces of wood to repair the boat.",
        "You found a rusty key!", "This door is locked.", "Press [E] to talk to the fisherman.",
        "Good evening, traveler. The storm will arrive before midnight.", "Your backpack is full.",
        "Sword of the north wind: +%d damage against ice monsters", "Level %d completed in %s", "Do you really want to delete this saved game?"];
    result = undefined;
    job = -1;
    message = "";
    auto_step = 0;
    presser = new DemoPresser();

    static start = function(_remember)
    {
        var _o = new TranslateOptions();
        _o.cache = _remember;
        translate_cancel(job);
        job = translate_batch(texts, "en", "es", _o, method(self, answered));
        message = job < 0 ? translate_last_error() : "Translating " + string(array_length(texts)) + " texts...";
    };
    static answered = function(_r)
    {
        if (_r.job != job) return;
        if (_r.status != TranslateStatus.Ok)
        {
            message = _r.error_message;
            return;
        }
        result = _r;
        var _n = 0;
        for (var _i = 0; _i < array_length(_r.results); _i++) _n += _r.results[_i].cached;
        message = string(array_length(_r.results)) + " texts in " + string(round(_r.process_ms)) + " ms" + (_n > 0 ? ", " + string(_n) + " of them remembered." : ".");
    };
    static update = function()
    {
        if (!global.autotest || !demo_ready()) return;
        if (auto_step == 0)
        {
            start(false);
            auto_step = 1;
        }
        else if (auto_step == 1 && result != undefined)
        {
            check_eq("Game texts: all are there", array_length(result.results), array_length(texts));
            check("Game texts: placeholders stay", string_pos("{count}", result.results[5].text) > 0 && string_pos("%d", result.results[11].text) > 0, result.results[5].text + " / " + result.results[11].text);
            auto_step = 10;
            presser.pause = 0.4;    // until it is on the screen
        }
        else if (auto_step == 10)
        {
            presser.pause -= delta_time / 1000000;
            if (presser.pause > 0) return;
            demo_screenshot("game");
            auto_step = 2;
        }
        else if (auto_step == 2 && presser.update()) auto_step = 3;
        else if (auto_step == 3 && translate_get_stats().jobs == 0)
        {
            check("Game texts: every button was pressed", array_length(presser.pressed) >= 4, presser.pressed);
            auto_step = 4;
            demo_next();
        }
    };
    static draw = function(_x, _y, _w, _h)
    {
        var _b = (_w - 30) / 4;
        if (demo_button(_x, _y, _b, 50, "Translate")) start(true);
        if (demo_button(_x + _b + 10, _y, _b, 50, "Without memory")) start(false);
        if (demo_button(_x + 2 * (_b + 10), _y, _b, 50, "Forget")) translate_cache_clear();
        if (demo_button(_x + 3 * (_b + 10), _y, _b, 50, "Cancel")) translate_cancel(job);
        _y = demo_text(_x, _y + 60, _w, message, #A0A8B8);
        var _half = _w / 2 - 10, _line = min(36, (_h - 110) / array_length(texts));
        for (var _i = 0; _i < array_length(texts); _i++)
        {
            demo_fit(_x, _y, _half, texts[_i], #A0A8B8);
            if (result != undefined) demo_fit(_x + _half + 20, _y, _half, result.results[_i].text, #9BE28A);
            _y += _line;
        }
    };
    static destroy = function() { translate_cancel(job); };
}

/// One line of text, made smaller when it is too long for its place
function demo_fit(_x, _y, _w, _str, _col)
{
    var _s = min(0.85, _w / max(1, string_width(_str)));
    draw_set_colour(_col);
    draw_text_transformed(_x, _y, _str, _s, _s, 0);
    draw_set_colour(c_white);
}

// ---- Test: the self-test ----------------------------------------------------------------------------------------------------------

function TestPage() constructor
{
    checks = undefined;
    ended = false;
    static update = function()
    {
        if (global.autotest && checks == undefined && demo_ready()) checks = new TranslateChecks();
        if (checks == undefined || ended) return;
        checks.update();
        if (!checks.done) return;
        ended = true;
        if (!global.autotest) return;
        demo_screenshot("tests");
        demo_next();
    };
    static draw = function(_x, _y, _w, _h)
    {
        if (!global.autotest && checks == undefined)
        {
            if (demo_button(_x, _y, _w, 60, "Run the self-test")) checks = new TranslateChecks();
            demo_text(_x, _y + 74, _w, "Calls every function, with good and with wrong input. It takes a few seconds.", #A0A8B8);
            return;
        }
        _y = demo_text(_x, _y, _w, string(global.demo_passed) + " passed, " + string(global.demo_failed) + " failed" + (ended ? ". Done." : ""), global.demo_failed > 0 ? #FF8080 : #9BE28A, fnt_translate_big);
        var _n = floor((_h - 80) / 26), _all = array_length(global.demo_lines);
        for (var _i = max(0, _all - _n); _i < _all; _i++)
        {
            demo_fit(_x, _y, _w, string_copy(global.demo_lines[_i], 1, 160), string_pos("FAIL", global.demo_lines[_i]) == 1 ? #FF8080 : #A0A8B8);
            _y += 26;
        }
    };
    static destroy = function() { if (checks != undefined) checks.destroy(); };
}
