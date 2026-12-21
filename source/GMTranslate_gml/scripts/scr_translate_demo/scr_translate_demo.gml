// GMTranslate demo: screen helpers, the log and the autotest.

// ---- the screen: it has the shape of the window, and is 720 units wide or high, so letters are readable on a phone --------

function demo_screen()
{
    var _w = os_browser == browser_not_a_browser ? window_get_width() : browser_width, _h = os_browser == browser_not_a_browser ? window_get_height() : browser_height;
    if (_w < 8 || _h < 8) return;
    if (os_browser != browser_not_a_browser && (window_get_width() != _w || window_get_height() != _h)) window_set_size(_w, _h);
    var _scale = min(_w, _h) / 720;
    global.gui_w = round(_w / _scale);
    global.gui_h = round(_h / _scale);
    if (_w == global.window_w && _h == global.window_h) return;
    global.window_w = _w;
    global.window_h = _h;
    surface_resize(application_surface, _w, _h);
    display_set_gui_size(global.gui_w, global.gui_h);
}

/// Text in a column of _w units. Returns where the next line starts
function demo_text(_x, _y, _w, _str, _col = c_white, _font = fnt_translate)
{
    draw_set_font(_font);
    var _line = _font == fnt_translate ? 34 : 54;
    draw_set_colour(_col);
    draw_text_ext(_x, _y, _str, _line, _w);
    draw_set_colour(c_white);
    var _h = string_height_ext(_str, _line, _w);
    draw_set_font(fnt_translate);
    return _y + max(_line, _h) + 6;
}

/// A button; true in the frame it is pressed
function demo_button(_x, _y, _w, _h, _label, _on = false, _font = fnt_translate)
{
    var _over = point_in_rectangle(device_mouse_x_to_gui(0), device_mouse_y_to_gui(0), _x, _y, _x + _w, _y + _h);
    draw_set_colour(_on ? #2F6FD0 : #30353F);
    draw_roundrect_ext(_x, _y, _x + _w, _y + _h, 16, 16, false);
    draw_set_font(_font);
    draw_set_colour(c_white);
    draw_set_halign(fa_center);
    draw_set_valign(fa_middle);
    draw_text_ext(_x + _w / 2, _y + _h / 2, _label, 30, _w - 12);
    draw_set_halign(fa_left);
    draw_set_valign(fa_top);
    draw_set_font(fnt_translate);
    array_push(global.demo_buttons, _label);
    if (global.autotest) return _label == global.demo_press;
    return _over && mouse_check_button_pressed(mb_left);
}

/// Presses every button of a page once, one after the other. update() is true when all were pressed
function DemoPresser() constructor
{
    pressed = [];
    pause = 0;
    static update = function()
    {
        pause -= delta_time / 1000000;
        if (pause > 0) return false;
        pause = 0.25;
        for (var _i = 0; _i < array_length(global.demo_buttons); _i++)
        {
            var _b = global.demo_buttons[_i];
            if (array_contains(pressed, _b)) continue;
            array_push(pressed, _b);
            global.demo_press = _b;
            return false;
        }
        return true;
    };
}

/// Are the demo's two models loaded?
function demo_ready() { return translate_can("en", "es") == TranslateRoute.Direct && translate_can("es", "en") == TranslateRoute.Direct; }

function demo_bar(_x, _y, _w, _h, _value, _col)
{
    draw_set_colour(#30353F);
    demo_box(_x, _y, _x + _w, _y + _h);
    draw_set_colour(_col);
    if (_value > 0) demo_box(_x, _y, _x + _w * clamp(_value, 0, 1), _y + _h);
    draw_set_colour(c_white);
}

// ---- the log and the autotest -----------------------------------------------------------------------------------------

function demo_log(_str)
{
    show_debug_message("GMTranslate " + _str);
    array_push(global.demo_lines, _str);
    if (os_browser != browser_not_a_browser) return;    // there the test script reads the console
    var _name = "gmtranslate_autotest_log.txt", _f = array_length(global.demo_lines) == 1 ? file_text_open_write(_name) : file_text_open_append(_name);
    if (_f < 0) return;
    file_text_write_string(_f, _str);
    file_text_writeln(_f);
    file_text_close(_f);
}

function demo_screenshot(_tag)
{
    // in a browser the test script takes the picture when it sees the line in the console
    if (os_browser == browser_not_a_browser) screen_save("gmtranslate_autotest_" + _tag + ".png");
    else global.demo_hold = current_time + 4000;
    demo_log("screenshot " + _tag);
}

function check(_name, _good, _detail = "")
{
    if (_good) global.demo_passed++;
    else global.demo_failed++;
    demo_log((_good ? "PASS " : "FAIL ") + _name + (_good || _detail == "" ? "" : ": " + string(_detail)));
    return _good;
}
function check_eq(_name, _got, _want) { return check(_name, _got == _want, "got " + string(_got) + ", want " + string(_want)); }

/// Autotest: the next page, or the end
function demo_next()
{
    var _n = global.demo_page + 1;
    if (_n < array_length(global.demo_pages))
    {
        global.demo_go = _n;
        return;
    }
    global.autotest = false;
    demo_log("done RESULT=" + (global.demo_failed == 0 ? "PASS" : "FAIL") + " passed=" + string(global.demo_passed) + " failed=" + string(global.demo_failed));
    if (os_browser == browser_not_a_browser) game_end();
}

/// A filled rectangle. Not draw_rectangle: in the iOS simulator, one that follows a circle is full of holes
function demo_box(_x1, _y1, _x2, _y2)
{
    var _y = (_y1 + _y2) / 2;
    if (_x2 > _x1 && _y2 > _y1) draw_line_width(_x1, _y, _x2, _y, _y2 - _y1);
}
