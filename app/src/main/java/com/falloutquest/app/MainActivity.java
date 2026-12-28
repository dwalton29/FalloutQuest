package com.falloutquest.app;

import android.app.Activity;
import android.content.Intent;
import android.os.Bundle;

/** Quest's 2D app entry hands off to VR even on a completely empty headset. */
public final class MainActivity extends Activity {
    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        Intent intent = new Intent(this, FalloutNativeActivity.class);
        intent.setAction(Intent.ACTION_MAIN);
        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        startActivity(intent);
        finishAndRemoveTask();
    }
}
