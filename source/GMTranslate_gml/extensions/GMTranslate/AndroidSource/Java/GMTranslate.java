package ${YYAndroidPackageName};

import com.gamemaker.translate.GMTranslateEngine;

// The translate_* functions are C++ (GMTranslateInternal calls them). This class only gives the C++ side the app's included
// files and its folder.
public final class GMTranslate extends GMTranslateInternal {
    public GMTranslate() {
        GMTranslateEngine.attach(RunnerActivity.CurrentActivity);
    }
}
