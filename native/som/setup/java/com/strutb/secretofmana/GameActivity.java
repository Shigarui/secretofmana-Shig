/* GameActivity.java: the system's native activity. The game is in the library, which is told first where its data is: the system can bring this
 * one back by itself, without LaunchActivity. */
package com.strutb.secretofmana;

import android.app.NativeActivity;
import android.os.Bundle;

public final class GameActivity extends NativeActivity {
    static { System.loadLibrary("som"); }

    private static native void home(String home);       /* android.c */

    @Override
    protected void onCreate(Bundle state) {
        home(getNoBackupFilesDir().getAbsolutePath());
        super.onCreate(state);
    }
}
