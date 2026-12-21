/// The demo: tabs at the top, one page (scr_translate_pages) below. The models are loaded once, for all pages
global.demo_lines = [];
global.demo_passed = 0;
global.demo_failed = 0;
global.demo_hold = 0;       // a browser is being photographed until then
global.demo_go = -1;
global.demo_press = "";     // the autotest presses this button
global.demo_buttons = [];   // the buttons of this frame
global.window_w = 0;
global.window_h = 0;
global.gui_w = 1280;
global.gui_h = 720;
global.autotest = environment_get_variable("GMTRANSLATE_AUTOTEST") != "" || os_get_config() == "Autotest";    // phones have no environment variables
for (var _i = 0; _i <= parameter_count(); _i++) if (string_pos("autotest", parameter_string(_i)) > 0) global.autotest = true;
exception_unhandled_handler(function(_e)
{
    demo_log("GML ERROR " + string(_e[$ "longMessage"]) + " " + string(_e));
    demo_log("done RESULT=FAIL");
    return 0;
});
demo_log("GMTranslate " + translate_get_version() + ", os_type " + string(os_type));
demo_screen();

// One file for each direction, made by tools/get_model.py. Spanish <-> English come with the demo
global.demo_problem = "";
global.demo_models = [];
var _files = ["en-es", "es-en"];
for (var _i = 0; _i < array_length(_files); _i++)
    array_push(global.demo_models, translate_model_load("translate/" + _files[_i] + ".gmtr", function(_m)
    {
        if (_m.ready) demo_log("model: " + _m.from_language + " -> " + _m.to_language + ", " + string(round(_m.memory_bytes / 1000000)) + " MB, " + string(round(_m.load_ms)) + " ms");
        else global.demo_problem = _m.error_message;
    }));

global.demo_pages = [
    { title: "Write", make: function() { return new WritePage(); } },
    { title: "Chat", make: function() { return new ChatPage(); } },
    { title: "Game texts", make: function() { return new GamePage(); } },
    { title: "Test", make: function() { return new TestPage(); } }
];
global.demo_page = 0;
page = global.demo_pages[0].make();
page_time = 0;
