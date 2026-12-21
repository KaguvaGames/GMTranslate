// GMTranslate: helpers in GML. Part of the extension: copy this script together with GMTranslate_API.

/// @ignore GMTranslate_API writes its texts with this: in a browser, string_byte_length and buffer_write disagree about emoji
function __translate_put_text(_buffer, _text)
{
    if (os_browser == browser_not_a_browser)
    {
        buffer_write(_buffer, buffer_u32, string_byte_length(_text));
        buffer_write(_buffer, buffer_string, _text);
        return;
    }
    var _start = buffer_tell(_buffer);
    buffer_write(_buffer, buffer_u32, 0);
    buffer_write(_buffer, buffer_string, _text);
    buffer_poke(_buffer, _start, buffer_u32, buffer_tell(_buffer) - _start - 5);
}
