package io.chaofan.gbagfxhelper;

import javax.imageio.ImageIO;
import java.awt.image.BufferedImage;
import java.io.*;

public class PaletteMerger {
    public static void main(String[] args) throws IOException {
        if (args.length < 2) {
            System.out.println("Usage: java -jar PaletteMerger.jar <palette1> [palette2] ... <output>");
            return;
        }

        File outFile = new File(args[args.length - 1]);
        DataOutputStream paletteOut = new DataOutputStream(new BufferedOutputStream(new FileOutputStream(outFile)));

        for (int i = 0; i < args.length - 1; i++) {
            File paletteFile = new File(args[i]);
            BufferedImage palette = ImageIO.read(paletteFile);
            if (palette.getWidth() != 16) {
                System.out.println("Palette width must be 16. " + args[i]);
                continue;
            }

            for (int y = 0; y < palette.getHeight(); y++) {
                for (int x = 0; x < 16; x++) {
                    int color = palette.getRGB(x, y);
                    int r, g, b;
                    r = (color >> 16) & 0xFF;
                    g = (color >> 8) & 0xFF;
                    b = color & 0xFF;
                    int littleEndianShort = ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3);
                    int bigEndianShort = ((littleEndianShort & 0xFF) << 8) | ((littleEndianShort >> 8) & 0xFF);
                    paletteOut.writeShort(bigEndianShort);
                }
            }
        }

        paletteOut.close();
    }
}
