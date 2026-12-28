package com.falloutquest.app;
import java.io.File;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Comparator;

public final class GameInstallTests {
    static void require(boolean value) { if (!value) throw new AssertionError(); }
    static File fixture(Path data, String master) throws Exception {
        Files.createDirectories(data);
        for (String name : new String[]{master, "Fallout - Meshes.bsa",
                "Fallout - Textures.bsa", "Fallout - Misc.bsa"})
            Files.write(data.resolve(name), new byte[]{1});
        if (master.equalsIgnoreCase("Fallout3.esm"))
            Files.write(data.resolve("Fallout - Voices.bsa"), new byte[]{1});
        return data.toFile();
    }
    static void writeHeaders(File data) throws Exception {
        for (File file : data.listFiles()) {
            byte[] bytes = new byte[40];
            boolean archive = file.getName().endsWith(".bsa");
            System.arraycopy((archive ? "BSA\0" : "TES4").getBytes(), 0, bytes, 0, 4);
            if (archive) bytes[4] = 104;
            Files.write(file.toPath(), bytes);
        }
    }
    public static void main(String[] args) throws Exception {
        Path temp = Files.createTempDirectory("fq-install");
        try {
            Path shared = temp.resolve("FalloutQuest");
            File sharedRoot = shared.toFile();
            require(GameInstall.inspect(sharedRoot, GameInstall.Game.FALLOUT3).detail.equals("Not installed"));
            require(Files.isDirectory(shared.resolve("Fallout3")));
            require(!Files.exists(shared.resolve("Fallout3/Data")));
            File direct = fixture(shared.resolve("Fallout3/Data"), "Fallout3.esm");
            writeHeaders(direct);
            require(direct.equals(GameInstall.inspect(sharedRoot, GameInstall.Game.FALLOUT3).data));
            Files.createFile(shared.resolve("FalloutNV"));
            require(GameInstall.inspect(sharedRoot, GameInstall.Game.NEW_VEGAS).detail.contains("Cannot open"));
            require(GameInstall.inspect(sharedRoot, GameInstall.Game.FALLOUT3).valid());

            File fo3 = temp.resolve("Fallout3").toFile();
            require(GameInstall.findData(fo3, GameInstall.Game.FALLOUT3) == null);
            File nested = fixture(temp.resolve("Fallout3/Fallout 3 goty/data"), "fallout3.ESM");
            require(nested.equals(GameInstall.findData(fo3, GameInstall.Game.FALLOUT3)));
            require(GameInstall.missing(nested, GameInstall.Game.FALLOUT3).isEmpty());
            require(!GameInstall.inspect(temp.toFile(), GameInstall.Game.FALLOUT3).valid());
            writeHeaders(nested);
            require(GameInstall.inspect(temp.toFile(), GameInstall.Game.FALLOUT3).valid());
            Files.delete(nested.toPath().resolve("Fallout - Voices.bsa"));
            require(!GameInstall.inspect(temp.toFile(), GameInstall.Game.FALLOUT3).valid());
            require(GameInstall.missing(nested, GameInstall.Game.FALLOUT3).contains("dialogue audio"));
            Files.createDirectories(nested.toPath().resolve("Sound/Voice/Fallout3.esm"));
            require(GameInstall.missing(nested, GameInstall.Game.FALLOUT3).isEmpty());
            require(GameInstall.findData(fo3, GameInstall.Game.NEW_VEGAS) == null);
            fixture(temp.resolve("Fallout3/Data"), "Fallout3.esm");
            require(GameInstall.findData(fo3, GameInstall.Game.FALLOUT3) == null);
            require(GameInstall.inspect(temp.toFile(), GameInstall.Game.FALLOUT3).detail.contains("Multiple"));
            File nv = fixture(temp.resolve("FalloutNV/Data"), "FalloutNV.esm");
            require(nv.equals(GameInstall.findData(temp.resolve("FalloutNV").toFile(), GameInstall.Game.NEW_VEGAS)));
            Files.delete(nv.toPath().resolve("Fallout - Meshes.bsa"));
            require(GameInstall.missing(nv, GameInstall.Game.NEW_VEGAS).contains("Meshes.bsa"));
            Files.write(nv.toPath().resolve("FalloutNV.esm"), new byte[0]);
            require(GameInstall.findData(temp.resolve("FalloutNV").toFile(), GameInstall.Game.NEW_VEGAS) == null);
            System.out.println("Install discovery, case, validation, ambiguity and game isolation passed");
        } finally {
            try (var paths = Files.walk(temp)) {
                paths.sorted(Comparator.reverseOrder()).forEach(path -> path.toFile().delete());
            }
        }
    }
}
