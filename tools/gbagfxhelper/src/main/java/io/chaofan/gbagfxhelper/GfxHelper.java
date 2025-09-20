package io.chaofan.gbagfxhelper;

import io.chaofan.gbagfxhelper.util.PaletteData;

import javax.imageio.ImageIO;
import java.awt.image.BufferedImage;
import java.io.*;
import java.util.HashMap;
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
        String type = properties.getProperty("type", "image");
        File outDir = new File(args[1]);
        switch (type) {
            case "image":
                outputAsImage(properties, txtFile, outDir);
                break;
            case "font":
                outputAsFont(properties, txtFile, outDir);
                break;
            case "tileset":
                outputAsTileSet(properties, txtFile, outDir);
                break;
            case "animv2":
                AnimConverterV2.outputAsAnimV2(properties, txtFile, outDir);
                break;
            default:
                System.out.println("Unsupported type: " + type);
                break;
        }
    }

    private static void outputAsImage(Properties properties, File txtFile, File outDir) throws IOException {
        File baseDirectory = txtFile.getParentFile();
        File imageFile = new File(baseDirectory, properties.getProperty("input"));
        File paletteFile = new File(baseDirectory, properties.getProperty("palette"));
        int paletteIndex = Integer.parseInt(properties.getProperty("paletteIndex", "-1"));
        boolean bpp8 = Integer.parseInt(properties.getProperty("bpp", "4")) == 8;
        // Only used in bpp8
        int paletteOffset = Integer.parseInt(properties.getProperty("paletteOffset", "0"));
        int[] remapPalette = new int[bpp8 ? 256 : 16];
        for (int i = 0; i < remapPalette.length; i++) {
            String key = "remapPalette." + i;
            remapPalette[i] = Integer.parseInt(properties.getProperty(key, String.valueOf(i)));
        }

        BufferedImage image = ImageIO.read(imageFile);
        DataOutputStream imageOut = new DataOutputStream(new BufferedOutputStream(new FileOutputStream(new File(outDir, imageFile.getName() + ".bin"))));

        PaletteData paletteData = new PaletteData(paletteFile);

        int imageWidth = image.getWidth();
        int bytesPerRow = bpp8 ? ((imageWidth + 3) / 4 * 4) : ((imageWidth + 7) / 8 * 4);
        imageOut.writeShort(Short.reverseBytes((short) bytesPerRow));
        imageOut.writeShort(Short.reverseBytes((short) imageWidth));
        imageOut.writeShort(Short.reverseBytes((short) image.getHeight()));
        imageOut.writeShort(Short.reverseBytes((short)(bpp8 ? 1 : 0))); // 1-bit bpp 15-bits padding

        for (int y = 0; y < image.getHeight(); y++) {
            int dataCache = 0;
            for (int x = 0; x < imageWidth; x++) {
                int color = image.getRGB(x, y);
                if (!bpp8) {
                    int minIndex = paletteData.findNearestColorIndex(color, paletteIndex);
                    minIndex = remapPalette[minIndex];
                    if (x % 2 == 0) {
                        dataCache = minIndex;
                    } else {
                        dataCache = (minIndex << 4) | dataCache;
                        imageOut.writeByte(dataCache);
                    }
                } else {
                    int minIndex = paletteData.findNearestColorIndex8bpp(color);
                    minIndex = remapPalette[minIndex + paletteOffset];
                    imageOut.writeByte(minIndex);
                }
            }
            int maxImageWidth = bytesPerRow * (bpp8 ? 1 : 2);
            for (int x = imageWidth; x < maxImageWidth; x++) {
                if (!bpp8) {
                    if (x % 2 == 0) {
                        dataCache = 0;
                    } else {
                        imageOut.writeByte(dataCache);
                    }
                } else {
                    imageOut.writeByte(0);
                }
            }
        }

        imageOut.close();
    }

    private static void outputAsFont(Properties properties, File txtFile, File outDir) throws IOException {
        File baseDirectory = txtFile.getParentFile();
        File imageFile = new File(baseDirectory, properties.getProperty("input"));
        int charWidth = Integer.parseInt(properties.getProperty("charWidth", "8"));
        int charHeight = Integer.parseInt(properties.getProperty("charHeight", "8"));
        int fontStart = Integer.parseInt(properties.getProperty("fontStart", "32"));

        BufferedImage image = ImageIO.read(imageFile);
        DataOutputStream imageOut = new DataOutputStream(new BufferedOutputStream(new FileOutputStream(new File(outDir, imageFile.getName() + ".bin"))));

        int charPerRow = image.getWidth() / charWidth;
        int numRows = image.getHeight() / charHeight;

        imageOut.writeByte(fontStart);
        imageOut.writeByte(numRows * charPerRow);
        imageOut.writeByte(charWidth); // padding
        imageOut.writeByte(charHeight);

        int[] charWidths = new int[128];

        for (int i = 0, charIndex = fontStart; i < numRows; i++) {
            for (int j = 0; j < charPerRow; j++, charIndex++) {
                for (int x = j * charWidth, x1 = 0; x < (j + 1) * charWidth; x++, x1++) {
                    for (int y = i * charHeight; y < (i + 1) * charHeight; y++) {
                        int color = image.getRGB(x, y);
                        if (((color >> 24) & 0xFF) > 0x80) {
                            charWidths[charIndex] = x1 + 1;
                            break;
                        }
                    }
                }
            }
        }

        for (int i = 0; i < charWidths.length; i++) {
            if (properties.containsKey("charWidth" + i)) {
                charWidths[i] = Integer.parseInt(properties.getProperty("charWidth" + i));
            }

            imageOut.writeByte(charWidths[i]);
        }

        // Image
        int imageWidth = image.getWidth();
        int bytesPerRow = (imageWidth + 7) / 8 * 4;
        imageOut.writeShort(Short.reverseBytes((short) bytesPerRow));
        imageOut.writeShort(Short.reverseBytes((short) imageWidth));
        imageOut.writeShort(Short.reverseBytes((short) image.getHeight()));
        imageOut.writeShort(0); // padding

        for (int y = 0; y < image.getHeight(); y++) {
            int dataCache = 0;
            for (int x = 0; x < imageWidth; x++) {
                int color = image.getRGB(x, y);
                int colorIndex = ((color >> 24) & 0xFF) < 0x80 ? 0 : 1;
                if (x % 2 == 0) {
                    dataCache = colorIndex;
                } else {
                    dataCache = (colorIndex << 4) | dataCache;
                    imageOut.writeByte(dataCache);
                }
            }
            int maxImageWidth = bytesPerRow * 2;
            for (int x = imageWidth; x < maxImageWidth; x++) {
                if (x % 2 == 0) {
                    dataCache = 0;
                } else {
                    imageOut.writeByte(dataCache);
                }
            }
        }

        imageOut.close();
    }

    private static void outputAsTileSet(Properties properties, File txtFile, File outDir) throws IOException {
        File baseDirectory = txtFile.getParentFile();
        File imageFile = new File(baseDirectory, properties.getProperty("input"));
        File paletteFile = new File(baseDirectory, properties.getProperty("palette"));
        int paletteIndex = Integer.parseInt(properties.getProperty("paletteIndex", "-1"));
        boolean bpp8 = Integer.parseInt(properties.getProperty("bpp", "4")) == 8;
        // Only used in bpp8
        int paletteOffset = Integer.parseInt(properties.getProperty("paletteOffset", "0"));
        int[] remapPalette = new int[bpp8 ? 256 : 16];
        for (int i = 0; i < remapPalette.length; i++) {
            String key = "remapPalette." + i;
            remapPalette[i] = Integer.parseInt(properties.getProperty(key, String.valueOf(i)));
        }

        BufferedImage image = ImageIO.read(imageFile);
        if (image.getWidth() % 8 != 0 || image.getHeight() % 8 != 0) {
            throw new IOException("Tile set image width and height must be multiple of 8.");
        }

        DataOutputStream imageOut = new DataOutputStream(new BufferedOutputStream(new FileOutputStream(new File(outDir, imageFile.getName() + ".bin"))));
        PaletteData paletteData = new PaletteData(paletteFile);

        imageOut.writeShort(Short.reverseBytes((short)(image.getWidth() / 8 * (image.getHeight() / 8))));
        imageOut.writeShort(Short.reverseBytes((short)(bpp8 ? 1 : 0))); // 1-bit bpp 15-bits padding

        for (int y = 0; y < image.getHeight(); y += 8) {
            for (int x = 0; x < image.getWidth(); x += 8) {
                for (int i = 0; i < 8; i++) {
                    int dataCache = 0;
                    for (int j = 0; j < 8; j++) {
                        int color = image.getRGB(x + j, y + i);
                        if (!bpp8) {
                            int minIndex = paletteData.findNearestColorIndex(color, paletteIndex);
                            minIndex = remapPalette[minIndex];
                            if (j % 2 == 0) {
                                dataCache = minIndex;
                            } else {
                                dataCache = (minIndex << 4) | dataCache;
                                imageOut.writeByte(dataCache);
                            }
                        } else {
                            int minIndex = paletteData.findNearestColorIndex8bpp(color);
                            minIndex = remapPalette[minIndex + paletteOffset];
                            imageOut.writeByte(minIndex);
                        }
                    }
                }
            }
        }

        imageOut.close();
    }
}
