package io.chaofan.gbagfxhelper;

import io.chaofan.gbagfxhelper.util.PaletteData;

import javax.imageio.ImageIO;
import java.awt.image.BufferedImage;
import java.io.*;
import java.util.Properties;

public class GfxHelper {
    public static void main(String[] args) throws IOException {
        if (args.length < 2) {
            System.out.println("Usage: java -jar GfxHelper.jar <input> <outdir>");
            return;
        }

        Properties properties = new Properties();
        File txtFile = new File(args[0]);
        properties.load(new FileInputStream(txtFile));

        File baseDirectory = txtFile.getParentFile();
        File imageFile = new File(baseDirectory, properties.getProperty("input"));
        File paletteFile = new File(baseDirectory, properties.getProperty("palette"));
        boolean isTile = Boolean.parseBoolean(properties.getProperty("tile", "false"));
        boolean outputPalette = Boolean.parseBoolean(properties.getProperty("outputPalette", "false"));
        int paletteIndex = Integer.parseInt(properties.getProperty("paletteIndex", "-1"));

        File outDir = new File(args[1]);

        if (isTile) {
            outputAsTiles(imageFile, paletteFile, outDir, outputPalette, paletteIndex);
        } else {
            outputAsImage(imageFile, paletteFile, outDir, outputPalette, paletteIndex);
        }
    }

    private static void outputAsImage(File imageFile, File paletteFile, File outDir, boolean outputPalette, int paletteIndex) throws IOException {
        /*System.out.println("Output as image");
        System.out.println("Image: " + imageFile.getPath());
        System.out.println("Palette: " + paletteFile.getPath());
        System.out.println("Out dir: " + outDir.getPath());*/

        BufferedImage image = ImageIO.read(imageFile);
        DataOutputStream imageOut = new DataOutputStream(new BufferedOutputStream(new FileOutputStream(new File(outDir, imageFile.getName() + ".bin"))));

        PaletteData paletteData = getAndOutputPaletteData(paletteFile, outDir, outputPalette, paletteIndex);

        int imageWidth = image.getWidth();
        imageOut.writeShort(Short.reverseBytes((short) ((imageWidth + 7) / 8 * 4)));
        imageOut.writeShort(Short.reverseBytes((short) imageWidth));
        imageOut.writeShort(Short.reverseBytes((short) image.getHeight()));
        imageOut.writeShort(0); // padding

        for (int y = 0; y < image.getHeight(); y++) {
            int dataCache = 0;
            for (int x = 0; x < imageWidth; x++) {
                int color = image.getRGB(x, y);
                int minIndex = paletteData.findNearestColorIndex(color, paletteIndex);
                if (x % 2 == 0) {
                    dataCache = minIndex;
                } else {
                    dataCache = (minIndex << 4) | dataCache;
                    imageOut.writeByte(dataCache);
                }
            }
            for (int x = imageWidth; x < (imageWidth + 7) / 8; x++) {
                if (x % 2 == 0) {
                    dataCache = 0;
                } else {
                    imageOut.writeByte(dataCache);
                }
            }
        }

        imageOut.close();
    }

    private static void outputAsTiles(File imageFile, File paletteFile, File outDir, boolean outputPalette, int paletteIndex) throws IOException {
        System.out.println("Output as tiles");
        System.out.println("Image: " + imageFile.getPath());
        System.out.println("Palette: " + paletteFile.getPath());
        System.out.println("Out dir: " + outDir.getPath());

        BufferedImage image = ImageIO.read(imageFile);
        if (image.getWidth() % 8 != 0 || image.getHeight() % 8 != 0) {
            System.out.println("Image width and height must be multiples of 8.");
            return;
        }

        DataOutputStream imageOut = new DataOutputStream(new BufferedOutputStream(new FileOutputStream(new File(outDir, imageFile.getName() + ".bin"))));

        PaletteData paletteData = getAndOutputPaletteData(paletteFile, outDir, outputPalette, paletteIndex);

        for (int y = 0; y < image.getHeight(); y += 8) {
            for (int x = 0; x < image.getWidth(); x += 8) {
                for (int i = 0; i < 8; i++) {
                    int dataCache = 0;
                    for (int j = 0; j < 8; j++) {
                        int color = image.getRGB(x + j, y + i);
                        int minIndex = paletteData.findNearestColorIndex(color, paletteIndex);
                        if (j % 2 == 0) {
                            dataCache = minIndex;
                        } else {
                            dataCache = (minIndex << 4) | dataCache;
                            imageOut.writeByte(dataCache);
                        }
                    }
                }
            }
        }

        imageOut.close();
    }

    private static PaletteData getAndOutputPaletteData(File paletteFile, File outDir, boolean outputPalette, int paletteIndex) throws IOException {
        PaletteData paletteData = new PaletteData(paletteFile);
        if (outputPalette) {
            paletteData.outputToFile(new File(outDir, paletteFile.getName() + ".bin"), paletteIndex);
        }

        return paletteData;
    }
}
