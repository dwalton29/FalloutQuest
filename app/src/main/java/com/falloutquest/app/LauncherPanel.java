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
    private static final int GOLD = 0xffffd60a, AMBER = 0xffe07d02, WHITE = 0xffffffff,
            GREEN = 0xff47cd6d, ORANGE = 0xffff7c21, MUTED = 0xffa8adb1, INK = 0xff111315;
    private final Activity activity;
    private final ExecutorService files = Executors.newSingleThreadExecutor();
    private final File folder;
    private boolean busy, access, closed, returning;
    private int revision;
    private String error;
    private GameInstall.Check fo3, nv;
    private Bitmap bitmap, logo, questLogo;
    private ByteBuffer buffer;
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
    private final Typeface bold, regular;
    private Canvas canvas;
    private MediaPlayer latch;

    LauncherPanel(Activity activity) {
        this.activity = activity;
        folder = new File(Environment.getExternalStorageDirectory(), "FalloutQuest");
        regular = face(Typeface.NORMAL);
        bold = face(Typeface.BOLD);
        scan();
    }
    private boolean permitted() {
        return Build.VERSION.SDK_INT >= 30 ? Environment.isExternalStorageManager() :
            activity.checkSelfPermission(Manifest.permission.READ_EXTERNAL_STORAGE) == PackageManager.PERMISSION_GRANTED &&
            activity.checkSelfPermission(Manifest.permission.WRITE_EXTERNAL_STORAGE) == PackageManager.PERMISSION_GRANTED;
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
                    error = "Open Quest settings to allow file access, then return here.";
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
            if (questLogo != null) questLogo.recycle();
            bitmap = logo = questLogo = null;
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
    private Typeface face(int style) {
        String suffix = style == Typeface.BOLD ? "Bold" : "Regular";
        // Prefer an installed Helvetica family. Quest builds without it use
        // the bundled, metrically compatible sans for consistent line widths.
        Typeface system = Typeface.create("Helvetica", style);
        if (!system.equals(Typeface.defaultFromStyle(style))) return system;
        return Typeface.createFromAsset(activity.getAssets(), "fonts/LiberationSans-" + suffix + ".ttf");
    }

    private void lettering(String s, float x, float baseline, float size, int color,
                           float width, boolean heavy, float offset, int shadow) {
        paint.setTypeface(heavy ? bold : regular);
        paint.setTextAlign(Paint.Align.CENTER);
        paint.setLetterSpacing(offset > 0 ? -.020f : -.012f);
        paint.setTextSize(size);
        float measured = paint.measureText(s);
        if (measured > width) paint.setTextSize(size * width / measured);
        paint.setFakeBoldText(offset > 0);
        if (offset > 0) {
            paint.setColor(shadow);
            canvas.drawText(s, x + offset, baseline + offset, paint);
        }
        paint.setColor(color);
        canvas.drawText(s, x, baseline, paint);
        paint.setFakeBoldText(false);
    }

    private void text(String s, int x, int y, int size, int color, int width, boolean heavy) {
        lettering(s, x, y, size, color, width, heavy, 0, 0);
    }

    private void wordmark() {
        lettering("FalloutQuest", 635, 145, 118, GOLD, 1080, true, 118 * .05f, AMBER);
    }

    // Twelve teeth, circular bore and a single hard offset print.
    private void cog(float x, float y, float r, int color) {
        Path gear = new Path();
        gear.setFillType(Path.FillType.EVEN_ODD);
        for (int tooth = 0; tooth < 12; ++tooth) {
            for (int corner = 0; corner < 4; ++corner) {
                double angle = Math.toRadians(tooth * 30 + (corner == 0 ? -10 : corner == 1 ? -6 : corner == 2 ? 6 : 10));
                float radius = corner == 0 || corner == 3 ? r * .81f : r;
                float px = x + radius * (float)Math.cos(angle);
                float py = y + radius * (float)Math.sin(angle);
                if (tooth == 0 && corner == 0) gear.moveTo(px, py);
                else gear.lineTo(px, py);
            }
        }
        gear.close();
        gear.addCircle(x, y, .46f * r, Path.Direction.CCW);
        canvas.save();
        canvas.translate(10, 11);
        paint.setColor(WHITE);
        canvas.drawPath(gear, paint);
        canvas.restore();
        paint.setColor(color);
        canvas.drawPath(gear, paint);
    }

    private void game(int index, int selected) {
        boolean vegas = index == 1, active = selected == index;
        boolean playable = !vegas && fo3 != null && fo3.valid();
        int x = vegas ? 930 : 350;
        int accent = vegas ? ORANGE : GREEN;
        cog(x - 5, 367, active ? 134 : 119, accent);
        lettering(vegas ? "New Vegas" : "Fallout 3", x - 2, 594, 74, accent, 485, true, 4, WHITE);
        // Keep both brand colours. Disable only the play affordance for missing games.
        String status = playable ? "Play" : busy ? "Checking…" : !access ? "Allow access" :
                (vegas && nv != null && nv.valid()) ? "Coming soon" :
                "Not installed".equals(detail(index)) ? "Not installed" : "Check files";
        text(status, x, 658, 34, playable ? WHITE : MUTED, 495, true);
        if (active) {
            paint.setColor(accent);
            canvas.drawRoundRect(x - 34, 680, x + 34, 686, 3, 3, paint);
        }
        text("Installation guide", x, 747, 27, MUTED, 414, false);
    }

    private void actions(String primary, int accent) {
        paint.setColor(accent);
        canvas.drawRoundRect(125, 644, 616, 741, 48, 48, paint);
        text(primary, 370, 705, 34, INK, 450, true);
        paint.setColor(0xff2e3032);
        canvas.drawRoundRect(664, 644, 1155, 741, 48, 48, paint);
        text("Back to games", 910, 705, 34, WHITE, 450, true);
    }

    private void guide(int selected) {
        boolean vegas = selected == 1;
        int accent = vegas ? ORANGE : GREEN;
        lettering(vegas ? "New Vegas" : "Fallout 3", 638, 103, 72, accent, 1120, true, 4, WHITE);
        text(detail(selected), 640, 175, 36, WHITE, 1160, true);
        String game = vegas ? "FalloutNV" : "Fallout3";
        if (!access) {
            text("1   Select Allow storage access below.", 640, 262, 36, WHITE, 1160, false);
            text(Build.VERSION.SDK_INT >= 30 ? "2   Turn on All files access for " + activity.getTitle() + "." :
                    "2   Allow access to files when prompted.", 640, 330, 36, WHITE, 1160, false);
            text("3   Return here to see where to copy your game files.", 640, 398, 36, WHITE, 1160, false);
            text("FalloutQuest needs this permission to create the game folder", 640, 505, 31, MUTED, 1160, false);
            text("and read your PC game files from shared storage.", 640, 550, 31, MUTED, 1160, false);
        } else {
            text("1   Connect your Quest to your PC by USB. Allow file transfer in the headset.",
                    640, 249, 33, WHITE, 1180, false);
            text("2   In File Explorer, copy your PC game’s entire Data folder into", 640, 313, 34, WHITE, 1160, false);
            text("Internal shared storage / FalloutQuest / " + game + " /", 640, 372, 39, accent, 1160, true);
            text("Check that Data contains " + game + ".esm and the original archives.", 640, 429, 30, MUTED, 1160, false);
            text("3   When the transfer finishes, select Recheck files.", 640, 504, 34, WHITE, 1160, false);
            text(vegas ? "New Vegas support is in development. Launch is disabled." :
                    "When ready, press B to go back and select Fallout 3 to play.", 640, 562, 31, MUTED, 1160, false);
        }
        actions(busy ? "Checking…" : access ? "Recheck files" : "Allow storage access", accent);
    }

    synchronized ByteBuffer draw(int page, int selected) {
        if (bitmap == null) {
            bitmap = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888);
            buffer = ByteBuffer.allocateDirect(bitmap.getByteCount());
            canvas = new Canvas(bitmap);
        }
        canvas.drawColor(Color.BLACK);
        switch (page) {
            case 0:
                if (logo == null) logo = BitmapFactory.decodeResource(activity.getResources(), R.drawable.d29);
                canvas.drawBitmap(logo, null, new Rect(420, 180, 860, 620), paint);
                break;
            case 1:
                if (questLogo == null) questLogo = BitmapFactory.decodeResource(activity.getResources(), R.drawable.falloutquest);
                // Match the artwork’s outer colour in the letterbox bars.
                // Keep its 16:9 aspect and original pixels on the 1280-wide panel.
                canvas.drawColor(questLogo.getPixel(0, 0));
                canvas.drawBitmap(questLogo, null, new Rect(0, 40, W, H - 40), paint);
                break;
            case 2:
                wordmark();
                game(0, selected);
                game(1, selected);
                break;
            case 3: guide(selected); break;
            case 4:
                text("Fallout 3 menu unavailable", 640, 290, 68, WHITE, 1150, true);
                text("Check the Misc and Textures archives, then try again.", 640, 390, 40, MUTED, 1130, false);
                actions("Retry menu", GREEN);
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
