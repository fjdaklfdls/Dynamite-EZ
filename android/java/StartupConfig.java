package org.dynamiteez.android;

import java.io.File;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.nio.file.attribute.BasicFileAttributes;
import java.util.UUID;

final class StartupConfig {
    // An interrupted first write can leave an empty file. ExplodeConfig's
    // static initializer fails on that file and disables the song list
    // until the entire process exits. The player creates missing defaults.
    static boolean recover(File root) throws IOException {
        if (root == null) return false;
        Path config = new File(root, "explode_config.json").toPath();
        if (Files.notExists(config, LinkOption.NOFOLLOW_LINKS)) return false;
        BasicFileAttributes file = Files.readAttributes(config, BasicFileAttributes.class,
                                                       LinkOption.NOFOLLOW_LINKS);
        if (!file.isRegularFile() || file.size() != 0) return false;
        // This runs before the player starts, while no game writer is active.
        // Keep the empty file under a unique name. Never replace a backup.
        Files.move(config, config.resolveSibling(".ez-empty-config-" + UUID.randomUUID()));
        return true;
    }
    private StartupConfig() {}
}
