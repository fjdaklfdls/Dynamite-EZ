package org.dynamiteez.android;

import java.io.File;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;

public final class StartupConfigTest {
    static void check(boolean ok) { if(!ok) throw new AssertionError(); }

    public static void main(String[] args) throws Exception {
        File root = Files.createTempDirectory("ez-config-").toFile();
        Path config = new File(root, "explode_config.json").toPath();
        Path index = new File(root, "__rena_index_2").toPath();
        byte[] data = new byte[]{123,125};
        Files.write(index,data);
        check(!StartupConfig.recover(null));
        check(!StartupConfig.recover(root));
        Files.createDirectory(config);
        check(!StartupConfig.recover(root));
        Files.delete(config);
        for(byte[] sample : new byte[][]{data,new byte[]{32},new byte[]{0}}) {
            Files.write(config,sample);
            check(!StartupConfig.recover(root));
            check(Arrays.equals(Files.readAllBytes(config),sample));
        }
        for(int n=1;n<=2;n++){
            Files.write(config,new byte[0]);
            check(StartupConfig.recover(root));
            check(Files.notExists(config));
            check(!StartupConfig.recover(root));
            File[] backups = root.listFiles((folder,name)->name.startsWith(".ez-empty-config-"));
            check(backups!=null && backups.length==n);
            for(File file : backups) check(file.isFile() && file.length()==0);
            check(Arrays.equals(Files.readAllBytes(index),data));
        }
        for(File file : root.listFiles()) Files.delete(file.toPath());
        Files.delete(root.toPath());
        System.out.println("Empty config recovery, repeated recovery, missing paths, index and non-empty files passed");
    }
}
