package com.falloutquest.app;
import java.io.File;
import java.util.ArrayList;
import java.util.List;

/** Data directly, or inside one untouched Steam install folder. */
final class GameInstall {
    enum Game {
        FALLOUT3("Fallout3", "Fallout3.esm"), NEW_VEGAS("FalloutNV", "FalloutNV.esm");
        final String folder, master;
        Game(String folder, String master) { this.folder = folder; this.master = master; }
    }
    static File child(File parent, String name) {
        File exact = new File(parent, name);
        if (exact.exists()) return exact;
        File[] children = parent.listFiles();
        if (children != null) for (File file : children)
            if (file.getName().equalsIgnoreCase(name)) return file;
        return exact;
    }
    static List<File> candidates(File gameFolder, Game game) {
        List<File> candidates = new ArrayList<>();
        File direct = child(gameFolder, "Data");
        if (readable(child(direct, game.master))) candidates.add(direct);
        File[] children = gameFolder.listFiles();
        if (children != null) for (File install : children) {
            if (!install.isDirectory() || install.equals(direct)) continue;
            File data = child(install, "Data");
            if (readable(child(data, game.master))) candidates.add(data);
        }
        return candidates;
    }
    static File findData(File gameFolder, Game game) {
        List<File> candidates = candidates(gameFolder, game);
        // Do not silently choose between multiple installations.
        return candidates.size() == 1 ? candidates.get(0) : null;
    }
    static boolean readable(File file) {
        return file.isFile() && file.canRead() && file.length() > 0;
    }
    static boolean directory(File file) {
        return file.isDirectory() && file.canRead();
    }
    static boolean fallout3VoicesPresent(File data) {
        if (readable(child(data, "Fallout - Voices.bsa"))) return true;
        File sound=child(data,"Sound");
        File voice=child(sound,"Voice");
        return directory(child(voice,"Fallout3.esm"));
    }
    static String missing(File data, Game game) {
        if (data == null) return "No unique readable " + game.master +
            " found. Copy one Steam install into " + game.folder + ".";
        for (String name : new String[]{game.master, "Fallout - Meshes.bsa",
                "Fallout - Textures.bsa", "Fallout - Misc.bsa"})
            if (!readable(child(data, name))) return "Missing or unreadable: " + name;
        if (game == Game.FALLOUT3 && !fallout3VoicesPresent(data))
            return "Missing Fallout 3 dialogue audio: copy Fallout - Voices.bsa " +
                "or extracted Sound/Voice/Fallout3.esm into Data.";
        return "";
    }

    static final class Check {
        final File data;
        final String detail;
        Check(File data, String detail) { this.data = data; this.detail = detail; }
        boolean valid() { return data != null; }
    }
    // Cheap format check only. The engine still validates records when it reads them.
    static boolean header(File file, String signature) {
        if (!readable(file) || file.length() < (signature.startsWith("BSA") ? 36 : 24)) return false;
        try (java.io.DataInputStream in = new java.io.DataInputStream(new java.io.FileInputStream(file))) {
            for (int i = 0; i < signature.length(); ++i)
                if (in.read() != signature.charAt(i)) return false;
            return !signature.startsWith("BSA") || Integer.reverseBytes(in.readInt()) == 104;
        } catch (java.io.IOException ex) { return false; }
    }
    static Check inspect(File root, Game game) {
        File folder = child(root, game.folder);
        if (!folder.exists()) folder.mkdirs();
        if (!directory(folder))
            return new Check(null, "Cannot open FalloutQuest/" + game.folder + ". Check storage access.");
        List<File> found = candidates(folder, game);
        if (found.size() > 1) return new Check(null, "Multiple copies found. Keep one installation.");
        if (found.isEmpty()) {
            File direct = child(folder, "Data");
            return new Check(null, direct.exists() ? "Missing or unreadable " + game.master : "Not installed");
        }
        File data = found.get(0);
        String issue = missing(data, game);
        if (!issue.isEmpty()) return new Check(null, issue.startsWith("Missing Fallout 3 dialogue") ?
                "Missing Voices.bsa or loose dialogue files" : issue);
        if (!header(child(data, game.master), "TES4"))
            return new Check(null, "Invalid master file " + game.master);
        for (String name : new String[]{"Fallout - Meshes.bsa", "Fallout - Textures.bsa", "Fallout - Misc.bsa"})
            if (!header(child(data, name), "BSA\0")) return new Check(null, "Invalid archive " + name);
        if (game == Game.FALLOUT3 && !header(child(data, "Fallout - Voices.bsa"), "BSA\0") &&
                !directory(child(child(child(data, "Sound"), "Voice"), "Fallout3.esm")))
            return new Check(null, "Invalid archive Fallout - Voices.bsa");
        return new Check(data, game == Game.FALLOUT3 ? "Ready to play" : "Files found. Runtime unavailable.");
    }
}
