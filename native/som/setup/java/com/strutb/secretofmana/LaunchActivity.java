/* LaunchActivity.java: what the app's icon starts: the game, or, where its data has not been made on this device, is another version's or is to
 * have another language, the setup. It shows nothing itself. */
package com.strutb.secretofmana;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.os.Bundle;

public final class LaunchActivity extends Activity {
    static final int ASK = 0, ADD = 1, READY = 4;       /* setup.h */

    static { System.loadLibrary("som"); }

    private static native int look(String home);        /* android.c */

    static int look(Context c) {
        return look(c.getNoBackupFilesDir().getAbsolutePath());
    }

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        startActivity(new Intent(this, look(this) == READY ? GameActivity.class : SetupActivity.class));
        finish();
    }
}
