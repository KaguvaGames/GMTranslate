draw_clear(#14171D);
draw_set_font(fnt_translate);
draw_set_halign(fa_left);
draw_set_valign(fa_top);
global.demo_buttons = [];
var _n = array_length(global.demo_pages), _w = (global.gui_w - 20) / _n;
for (var _i = 0; _i < _n; _i++)
    if (demo_button(10 + _i * _w + 4, 10, _w - 8, 64, global.demo_pages[_i].title, _i == global.demo_page)) global.demo_go = _i;
global.demo_buttons = [];   // the autotest goes from page to page by itself
var _y = 92;
if (translate_get_support() != TranslateStatus.Ok) _y = demo_text(20, _y, global.gui_w - 40, translate_get_support_reason(), c_yellow);
else if (global.demo_problem != "") _y = demo_text(20, _y, global.gui_w - 40, "A model did not load: " + global.demo_problem, c_yellow);
else if (!demo_ready()) _y = demo_text(20, _y, global.gui_w - 40, "Loading the models...", c_yellow);
page.draw(20, _y, global.gui_w - 40, global.gui_h - _y - 12);
global.demo_press = "";
