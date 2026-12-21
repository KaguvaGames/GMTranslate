// GMTranslate: finding and reading the game's files on every platform
#pragma once
#include <string>

namespace tl::files
{
    // A path as GML gives it: an included file ("translate/en-es.gmtr"), or a full path (game_save_id + ...). False: no such file
    bool read(const std::string& path, std::string& bytes);
}
