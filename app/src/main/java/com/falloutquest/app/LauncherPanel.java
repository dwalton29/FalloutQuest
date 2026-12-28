package com.falloutquest.app;

import android.Manifest;
import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.*;
import android.media.MediaPlayer;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.provider.Settings;
import android.util.Log;
import java.io.File;
import java.nio.ByteBuffer;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/** Rasterise only on a page/selection change. XR places the result in both eyes. */
final class LauncherPanel {
    private static final int W = 1280, H = 800;
    private static final int GOLD = 0xffffbf30, GREEN = 0xffb5f89a, WHITE = 0xfff4f2e6,
            MUTED = 0xffb3b9b9, INK = 0xff101519;
    private final Activity activity;
    private final ExecutorService files = Executors.newSingleThreadExecutor();
    private final File folder = new File(Environment.getExternalStorageDirectory(), "FalloutQuest");
    private boolean busy, access, closed, returning;
    private int revision;
    private String error;
    private GameInstall.Check fo3, nv;
    private Bitmap bitmap, logo;
    private ByteBuffer buffer;
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
    private final Typeface bold = Typeface.create("sans-serif-condensed", Typeface.BOLD);
    private final Typeface regular = Typeface.create("sans-serif", Typeface.NORMAL);
    private Canvas canvas;
    private MediaPlayer latch;

    LauncherPanel(Activity activity) {
        this.activity = activity;
        scan();
    }
    private boolean permitted() {
        return Build.VERSION.SDK_INT >= 30 ? Environment.isExternalStorageManager() :
            activity.checkSelfPermission(Manifest.permission.READ_EXTERNAL_STORAGE) == PackageManager.PERMISSION_GRANTED;
    }
    private synchronized void scan() {
        if (closed || busy) return;
        access = permitted();
        error = null;
        fo3 = nv = null;
        ++revision;
        if (!access) return;
        busy = true;
        files.execute(() -> {
            GameInstall.Check first = null, second = null;
            try {
                first = GameInstall.inspect(folder, GameInstall.Game.FALLOUT3);
                second = GameInstall.inspect(folder, GameInstall.Game.NEW_VEGAS);
            } catch (RuntimeException e) {
                Log.w("FalloutQuest", "Launcher file scan", e);
            }
            synchronized (LauncherPanel.this) {
                fo3 = first;
                nv = second;
                if (first == null || second == null) error = "Cannot read game folders. Check storage access.";
                busy = false;
                ++revision;
                Log.i("FalloutQuest", "SETUP Fallout3=" + detail(0) + " NewVegas=" + detail(1));
            }
        });
    }
    synchronized void resume() {
        if (returning || access != permitted()) {
            returning = false;
            scan();
        }
    }
    private void requestAccess() {
        returning = true;
        activity.runOnUiThread(() -> {
            try {
                if (Build.VERSION.SDK_INT < 30) {
                    activity.requestPermissions(new String[]{Manifest.permission.READ_EXTERNAL_STORAGE,
                            Manifest.permission.WRITE_EXTERNAL_STORAGE}, 1);
                } else {
                    try {
                        activity.startActivity(new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION,
                                Uri.parse("package:" + activity.getPackageName())));
                    } catch (android.content.ActivityNotFoundException e) {
                        activity.startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION));
                    }
                }
            } catch (RuntimeException e) {
                synchronized (LauncherPanel.this) {
                    returning = false;
                    error = "Settings unavailable. Use the PC command below.";
                    ++revision;
                }
            }
        });
    }
    synchronized String root() {
        if (!busy && fo3 != null && fo3.valid() && permitted()) return fo3.data.getAbsolutePath();
        return null;
    }
    // Low bits are shared with startup-state.h. Publish the check and revision together.
    synchronized int command(int op) {
        if (op == 1) scan();
        if (op == 2) {
            if (!permitted()) requestAccess();
            else scan();
        }
        if (op == 3) activity.runOnUiThread(() -> {
            if (activity.isFinishing() || activity.isDestroyed() || latch != null) return;
            try {
                latch = MediaPlayer.create(activity, R.raw.d29_latch);
                if (latch != null) {
                    latch.setVolume(.45f, .45f);
                    latch.setOnCompletionListener(player -> { player.release(); latch = null; });
                    latch.start();
                }
            } catch (RuntimeException e) { Log.w("FalloutQuest", "Startup sound", e); }
        });
        if (op == 5) {
            error = "Install folder changed. Close and restart FalloutQuest.";
            fo3 = null;
            ++revision;
        }
        if (op == 4) {
            if (bitmap != null) bitmap.recycle();
            if (logo != null) logo.recycle();
            bitmap = logo = null;
            canvas = null;
            buffer = null;
        }
        return (revision << 3) | (busy ? 1 : 0) | (access ? 2 : 0) |
                (fo3 != null && fo3.valid() ? 4 : 0);
    }
    synchronized void close() {
        closed = true;
        files.shutdownNow();
        if (latch != null) { latch.release(); latch = null; }
        command(4);
    }
    private String detail(int game) {
        if (error != null) return error;
        if (!access) return "Storage access required";
        if (busy) return "Checking files…";
        GameInstall.Check check = game == 0 ? fo3 : nv;
        return check != null ? check.detail : "Check installation";
    }
    private void text(String s, float x, float y, int size, int color, float maxWidth, boolean heavy) {
        paint.setColor(color);
        paint.setTypeface(heavy ? bold : regular);
        paint.setTextAlign(Paint.Align.CENTER);
        paint.setTextSize(size);
        float w = paint.measureText(s);
        if (w > maxWidth) paint.setTextSize(size * maxWidth / w);
        canvas.drawText(s, x, y, paint);
    }
    private void box(float x, float y, float w, float h, int c) {
        paint.setColor(c);
        canvas.drawRect(x, y, x + w, y + h, paint);
    }
    private void brand(int top, int size) {
        if (logo == null) logo = BitmapFactory.decodeResource(activity.getResources(), R.drawable.d29);
        if (logo != null) canvas.drawBitmap(logo, null,
                new Rect(640 - size / 2, top, 640 + size / 2, top + size), null);
    }
    private void card(int game, int selected) {
        boolean vegas = game == 1, active = game == selected;
        boolean ready = !vegas && fo3 != null && fo3.valid();
        int accent = vegas ? GOLD : GREEN, ink = ready ? accent : MUTED;
        int left = vegas ? 664 : 56;
        canvas.save();
        canvas.translate(left, 172);
        box(0, 0, 560, 472, active ? accent : 0xff374249);
        box(4, 4, 552, 464, 0xff151b20);
        // Original launcher illustrations stay available without installed game art.
        canvas.save();
        canvas.clipRect(6, 6, 554, 290);
        paint.setShader(new LinearGradient(0, 6, 0, 290, 0xff101519,
                ready ? 0xff56765b : 0xff4d5256, Shader.TileMode.CLAMP));
        box(6, 6, 548, 284, WHITE);
        paint.setShader(null);
        paint.setColor(ready ? 0xffa3cca1 : 0xff71767a);
        canvas.drawCircle(vegas ? 389 : 175, 179, 95, paint);
        for (int i = 0; i < 30; ++i) {
            float h = 20 + (i * 83 % (vegas ? 83 : 30));
            box(i * 19, 292 - h, 20, h, 0xff252d30);
        }
        if (vegas) {
            box(375, 135, 11, 145, INK);
            box(379, 89, 3, 60, INK);
            box(351, 148, 59, 17, INK);
            for (int i = 0; i < 9; ++i) box(90 + i * 19, 217, 6, 7, MUTED);
        } else {
            paint.setColor(INK);
            canvas.drawCircle(279, 249, 62, paint);
            box(265, 170, 28, 25, INK);
            box(277, 145, 4, 30, INK);
            box(181, 244, 196, 46, INK);
            for (int i = 0; i < 10; ++i) box(193 + i * 18, 255, 6, 23, ink);
        }
        for (int y = 6; y < 290; y += 5) box(6, y, 548, 1, 0x24000000);
        text(vegas ? "NEW VEGAS" : "FALLOUT 3", 280, 110, 76, ready ? WHITE : 0xffd0d2d2, 500, true);
        canvas.restore();
        text(detail(game), 280, 345, 31, ink, 510, false);
        box(38, 377, 484, 63, active ? accent : 0xff30383e);
        text(ready ? "PLAY  FALLOUT 3" : "INSTALLATION GUIDE", 280, 420, 32,
                active ? INK : WHITE, 465, true);
        canvas.restore();
    }
    private void guide(int selected) {
        boolean vegas = selected == 1;
        int accent = vegas ? GOLD : GREEN;
        text(vegas ? "FALLOUT  •  NEW VEGAS" : "FALLOUT 3", 640, 96, 62, WHITE, 1120, true);
        text(detail(selected), 640, 161, 37, accent, 1150, true);
        box(90, 199, 1100, 2, 0xff465057);
        text("1   Connect your Quest to a PC and allow USB file access.", 640, 264, 34, WHITE, 1170, false);
        text("2   Copy your PC game's complete Data folder into", 640, 332, 34, WHITE, 1170, false);
        text("Internal shared storage / FalloutQuest / " + (vegas ? "FalloutNV" : "Fallout3") + " /", 640, 390, 40, accent, 1170, true);
        text("3   Check Data contains " + (vegas ? "FalloutNV.esm" : "Fallout3.esm") + " and the original archives.", 640, 452, 34, WHITE, 1180, false);
        if (!access) {
            text("Enable all files access for FalloutQuest, or run this from a PC", 640, 525, 31, MUTED, 1170, false);
            text("adb shell appops set --uid com.falloutquest.app MANAGE_EXTERNAL_STORAGE allow", 640, 572, 30, WHITE, 1200, true);
        } else {
            text(vegas ? "New Vegas support is in development. Launch is disabled." :
                    "Include Meshes, Textures, Misc and Voices. Keep only one copy.", 640, 548, 32, MUTED, 1160, false);
        }
        box(90, 625, 1100, 2, 0xff465057);
        text((access ? "A   Recheck files" : "A   Allow storage access") + "          B   Back to games", 640, 716, 36, accent, 1150, true);
    }
    synchronized ByteBuffer draw(int page, int selected) {
        if (bitmap == null) {
            bitmap = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888);
            buffer = ByteBuffer.allocateDirect(bitmap.getByteCount());
            canvas = new Canvas(bitmap);
        }
        canvas.drawColor(page < 2 ? Color.BLACK : 0xff090d10);
        switch (page) {
            case 0:
                brand(157, 354);
                text("Dwalton29 Presents...", 640, 600, 48, WHITE, 1100, true);
                break;
            case 1:
                text("FalloutQuest", 640, 444, 154, WHITE, 1130, true);
                box(490, 496, 300, 6, GOLD);
                break;
            case 2:
                text("FalloutQuest", 640, 108, 80, WHITE, 990, true);
                card(0, selected);
                card(1, selected);
                text("Right stick   Choose      A   Select      Down   Guide      B   Exit", 640, 739, 32, MUTED, 1220, false);
                break;
            case 3: guide(selected); break;
            case 4:
                text("Fallout 3 menu unavailable", 640, 290, 68, WHITE, 1150, true);
                text("Check the Misc and Textures archives, then try again.", 640, 390, 40, MUTED, 1130, false);
                text("A   Retry menu         B   Back to games", 640, 545, 39, GREEN, 1120, true);
                break;
            default:
                text("Checking Fallout 3…", 640, 418, 64, GREEN, 1100, true);
        }
        buffer.rewind();
        bitmap.copyPixelsToBuffer(buffer);
        buffer.rewind();
        return buffer;
    }
}
