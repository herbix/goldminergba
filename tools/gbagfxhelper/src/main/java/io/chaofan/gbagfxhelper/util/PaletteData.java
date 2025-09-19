package io.chaofan.gbagfxhelper.util;

import javax.imageio.ImageIO;
import java.awt.image.BufferedImage;
import java.io.*;

public class PaletteData {
    // [paletteIndex][0~15][rgba]
    private final int[][][] data;

    public PaletteData(File paletteImageFile) throws IOException {
        BufferedImage palette = ImageIO.read(paletteImageFile);
        if (palette.getWidth() != 16) {
            throw new IOException("Palette width must be 16.");
        }

        this.data = new int[palette.getHeight()][16][4];
        for (int y = 0; y < palette.getHeight(); y++) {
            for (int x = 0; x < 16; x++) {
                int color = palette.getRGB(x, y);
                data[y][x][0] = (color >> 24) & 0xFF; // a
                data[y][x][1] = (color >> 16) & 0xFF; // r
                data[y][x][2] = (color >> 8) & 0xFF;  // g
                data[y][x][3] = color & 0xFF;         // b
            }
        }
    }

    public void outputToFile(File output) throws IOException {
        DataOutputStream paletteOut = new DataOutputStream(new BufferedOutputStream(new FileOutputStream(output)));

        for (int[][] palette : this.data) {
            for (int x = 0; x < 16; x++) {
                int r = palette[x][1];
                int g = palette[x][2];
                int b = palette[x][3];
                int littleEndianShort = ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3);
                int bigEndianShort = ((littleEndianShort & 0xFF) << 8) | ((littleEndianShort >> 8) & 0xFF);
                paletteOut.writeShort(bigEndianShort);
            }
        }

        paletteOut.close();
    }

    public void outputToFile(File output, int paletteIndex) throws IOException {
        if (paletteIndex < 0) {
            outputToFile(output);
            return;
        }

        DataOutputStream paletteOut = new DataOutputStream(new BufferedOutputStream(new FileOutputStream(output)));

        int[][] palette = this.data[paletteIndex];
        for (int x = 0; x < 16; x++) {
            int r = palette[x][1];
            int g = palette[x][2];
            int b = palette[x][3];
            int littleEndianShort = ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3);
            int bigEndianShort = ((littleEndianShort & 0xFF) << 8) | ((littleEndianShort >> 8) & 0xFF);
            paletteOut.writeShort(bigEndianShort);
        }

        paletteOut.close();
    }

    public int findNearestColorIndex8bpp(int color) {
        int minDistance = Integer.MAX_VALUE;
        int minIndex = 0;
        int index = 0;
        for (int[][] palette : this.data) {
            for (int k = 0; k < palette.length; k++, index++) {
                int distance = 0;
                if (palette[k][0] != 0 || (((color >> 24) & 0xFF) != 0)) {
                    for (int l = 0; l < 4; l++) {
                        distance += Math.abs(((color >> (8 * (3 - l))) & 0xFF) - palette[k][l]);
                    }
                }
                if (distance < minDistance) {
                    minDistance = distance;
                    minIndex = index;
                }
            }
        }

        return minIndex;
    }

    public int findNearestColorIndex(int color) {
        int minDistance = Integer.MAX_VALUE;
        int minIndex = 0;
        for (int[][] palette : this.data) {
            for (int k = 0; k < palette.length; k++) {
                int distance = 0;
                if (palette[k][0] != 0 || (((color >> 24) & 0xFF) != 0)) {
                    for (int l = 0; l < 4; l++) {
                        distance += Math.abs(((color >> (8 * (3 - l))) & 0xFF) - palette[k][l]);
                    }
                }
                if (distance < minDistance) {
                    minDistance = distance;
                    minIndex = k;
                }
            }
        }

        return minIndex;
    }

    public int findNearestColorIndex(int color, int paletteIndex) {
        if (paletteIndex < 0) {
            return findNearestColorIndex(color);
        }

        int minDistance = Integer.MAX_VALUE;
        int minIndex = 0;
        int[][] palette = this.data[paletteIndex];
        for (int k = 0; k < palette.length; k++) {
            int distance = 0;
            if (palette[k][0] != 0 || (((color >> 24) & 0xFF) != 0)) {
                for (int l = 0; l < 4; l++) {
                    distance += Math.abs(((color >> (8 * (3 - l))) & 0xFF) - palette[k][l]);
                }
            }
            if (distance < minDistance) {
                minDistance = distance;
                minIndex = k;
            }
        }

        return minIndex;
    }
}
