package io.chaofan.gbagfxhelper;

import com.google.gson.Gson;
import io.chaofan.gbagfxhelper.util.FileIO;
import io.chaofan.gbagfxhelper.util.PaletteData;

import javax.imageio.ImageIO;
import java.awt.image.BufferedImage;
import java.io.DataOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.util.*;

public class AnimConverterV2 {
    public static void outputAsAnimV2(Properties properties, File txtFile, File outDir) throws IOException {
        File baseDirectory = txtFile.getParentFile();
        File imageFile = new File(baseDirectory, properties.getProperty("img"));
        File animFile = new File(baseDirectory, properties.getProperty("anim"));
        File paletteFile = new File(baseDirectory, properties.getProperty("palette"));
        int paletteIndex = Integer.parseInt(properties.getProperty("paletteIndex", "0"));

        String animJson = FileIO.readFileAsText(animFile);
        Gson gson = new Gson();
        AnimFile animData = gson.fromJson(animJson, AnimFile.class);

        // load layer -> palette
        Map<String, Integer> paletteIndexByLayer = new HashMap<>();
        for (AnimLayer layer : animData.meta.layers) {
            String layerName = layer.name;
            String key = "paletteIndex." + layerName;
            if (properties.containsKey(key)) {
                int layerPaletteIndex = Integer.parseInt(properties.getProperty(key));
                paletteIndexByLayer.put(layerName, layerPaletteIndex);
            } else {
                paletteIndexByLayer.put(layerName, paletteIndex);
            }
        }

        // load image frames
        int width = 0;
        int height = 0;
        int layerNum = animData.meta.layers.length;
        int frameNum = animData.frames.size() / layerNum;
        HashSet<AnimImageFrameData> imageFrameDataSet = new HashSet<>();
        AnimLayerFrameData[][] layerFrameData = new AnimLayerFrameData[layerNum][frameNum];
        for (int layer = 0; layer < layerNum; layer++) {
            for (int frame = 0; frame < frameNum; frame++) {
                String layerName = animData.meta.layers[layer].name;
                AnimFrame animFrame = animData.frames.get(layerName + "-" + frame);
                AnimImageFrameData frameData = new AnimImageFrameData(paletteIndexByLayer.get(layerName), animFrame.frame);
                AnimLayerFrameData layerData = new AnimLayerFrameData();
                layerData.img = frameData;
                layerData.offsetX = animFrame.spriteSourceSize.x;
                layerData.offsetY = animFrame.spriteSourceSize.y;
                layerFrameData[layer][frame] = layerData;
                imageFrameDataSet.add(frameData);
                if (animFrame.sourceSize.w > width) {
                    width = animFrame.sourceSize.w;
                }
                if (animFrame.sourceSize.h > height) {
                    height = animFrame.sourceSize.h;
                }
            }
        }

        int frameIndex = 0;
        AnimImageFrameData[] imageFrames = new AnimImageFrameData[imageFrameDataSet.size()];
        HashMap<AnimImageFrameData, Integer> imageFrameIndexMap = new HashMap<>();
        int[] widthHeight = new int[2];
        int numTiles = 0;
        for (AnimImageFrameData frameData : imageFrameDataSet) {
            imageFrames[frameIndex] = frameData;
            imageFrameIndexMap.put(frameData, frameIndex);
            findTileWidthHeight(frameData.w, frameData.h, widthHeight);
            frameData.tileWidth = widthHeight[0];
            frameData.tileHeight = widthHeight[1];
            frameData.tileIndex = numTiles;
            numTiles += frameData.tileWidth * frameData.tileHeight;
            frameIndex++;
        }

        // load image
        PaletteData paletteData = new PaletteData(paletteFile);
        BufferedImage image = ImageIO.read(imageFile);
        byte[][] imageBuffer = new byte[numTiles][64];
        for (AnimImageFrameData imageFrame : imageFrames) {
            for (int y = imageFrame.y, dy = 0; y < imageFrame.y + imageFrame.h; y++, dy++) {
                for (int x = imageFrame.x, dx = 0; x < imageFrame.x + imageFrame.w; x++, dx++) {
                    int color = image.getRGB(x, y);
                    int minIndex = paletteData.findNearestColorIndex(color, imageFrame.palette);
                    int tileIndex = (dx / 8) + (dy / 8) * imageFrame.tileWidth + imageFrame.tileIndex;
                    int pixelIndex = (dx % 8) + (dy % 8) * 8;
                    imageBuffer[tileIndex][pixelIndex] = (byte) minIndex;
                }
            }
        }

        // begin output
        File outputFile = new File(outDir, txtFile.getName().replace(".txt", ".bin"));
        DataOutputStream out = FileIO.dataOutputStream(outputFile);
        int bytesWritten = 0;

        out.writeShort(reverseShort(width));
        out.writeShort(reverseShort(height));
        out.writeShort(reverseShort(layerNum));
        out.writeShort(reverseShort(frameNum));
        out.writeShort(reverseShort(imageFrames.length));
        bytesWritten += 10;

        // layers
        for (int layer = 0; layer < layerNum; layer++) {
            int maxWidth = 0;
            int maxHeight = 0;
            for (int frame = 0; frame < frameNum; frame++) {
                AnimLayerFrameData layerData = layerFrameData[layer][frame];
                if (layerData.img.w > maxWidth) {
                    maxWidth = layerData.img.w;
                }
                if (layerData.img.h > maxHeight) {
                    maxHeight = layerData.img.h;
                }
            }
            String layerName = animData.meta.layers[layer].name;
            out.writeShort(reverseShort(maxWidth));
            out.writeShort(reverseShort(maxHeight));
            out.writeShort(reverseShort(paletteIndexByLayer.get(layerName)));
            bytesWritten += 6;
        }

        // frames
        for (int layer = 0; layer < layerNum; layer++) {
            for (int frame = 0; frame < frameNum; frame++) {
                AnimLayerFrameData layerData = layerFrameData[layer][frame];
                out.writeShort(reverseShort(imageFrameIndexMap.get(layerData.img)));
                out.writeShort(reverseShort(layerData.offsetX));
                out.writeShort(reverseShort(layerData.offsetY));
                bytesWritten += 6;
            }
        }

        // image frames
        for (AnimImageFrameData frameData : imageFrames) {
            out.writeShort(reverseShort(frameData.tileIndex));
            out.writeByte(frameData.tileWidth);
            out.writeByte(frameData.tileHeight);
            bytesWritten += 4;
        }

        // padding
        int targetBytes = (bytesWritten + 3) / 4 * 4;
        while (bytesWritten < targetBytes) {
            out.writeByte(0);
            bytesWritten++;
        }

        // image
        out.writeShort(reverseShort(imageBuffer.length));
        out.writeShort(0); // padding
        for (byte[] bytes : imageBuffer) {
            for (int x = 0; x < bytes.length; x += 2) {
                int dataByte = (bytes[x] & 0xF) | ((bytes[x + 1] & 0xF) << 4);
                out.writeByte(dataByte);
            }
        }

        // complete output
        out.close();
    }

    private static void findTileWidthHeight(int width, int height, int[] widthHeight) {
        if (width <= 8 && height <= 8) {
            widthHeight[0] = 1; widthHeight[1] = 1;
        } else if (width <= 16 && height <= 8) {
            widthHeight[0] = 2; widthHeight[1] = 1;
        } else if (width <= 32 && height <= 8) {
            widthHeight[0] = 4; widthHeight[1] = 1;
        } else if (width <= 8 && height <= 16) {
            widthHeight[0] = 1; widthHeight[1] = 2;
        } else if (width <= 8 && height <= 32) {
            widthHeight[0] = 1; widthHeight[1] = 4;
        } else if (width <= 16 && height <= 16) {
            widthHeight[0] = 2; widthHeight[1] = 2;
        } else if (width <= 32 && height <= 16) {
            widthHeight[0] = 4; widthHeight[1] = 2;
        } else if (width <= 16 && height <= 32) {
            widthHeight[0] = 2; widthHeight[1] = 4;
        } else if (width <= 32 && height <= 32) {
            widthHeight[0] = 4; widthHeight[1] = 4;
        } else if (width <= 64 && height <= 32) {
            widthHeight[0] = 8; widthHeight[1] = 4;
        } else if (width <= 32 && height <= 64) {
            widthHeight[0] = 4; widthHeight[1] = 8;
        } else if (width <= 64 && height <= 64) {
            widthHeight[0] = 8; widthHeight[1] = 8;
        } else {
            // larger than 64x64 is not supported
            widthHeight[0] = 8; widthHeight[1] = 8;
        }
    }

    private static int reverseShort(int v) {
        return (v & 0xFF) << 8 | v >> 8 & 0xFF;
    }

    private static class AnimLayerFrameData {
        AnimImageFrameData img;
        int offsetX, offsetY;
    }

    private static class AnimImageFrameData {
        int palette;
        int x, y, w, h;

        int tileIndex;
        int tileWidth;
        int tileHeight;

        public AnimImageFrameData(int palette, AnimRect rect) {
            this.palette = palette;
            this.x = rect.x;
            this.y = rect.y;
            this.w = rect.w;
            this.h = rect.h;
        }

        @Override
        public boolean equals(Object o) {
            if (o == null || getClass() != o.getClass()) return false;
            AnimImageFrameData that = (AnimImageFrameData) o;
            return palette == that.palette && x == that.x && y == that.y && w == that.w && h == that.h;
        }

        @Override
        public int hashCode() {
            return Objects.hash(palette, x, y, w, h);
        }
    }

    private static class AnimFile {
        Map<String, AnimFrame> frames;
        AnimMeta meta;
    }

    private static class AnimFrame {
        AnimRect frame;
        AnimRect spriteSourceSize;
        AnimRect sourceSize;
    }

    private static class AnimMeta {
        AnimLayer[] layers;
    }

    private static class AnimLayer {
        String name;
    }

    private static class AnimRect {
        int x, y, w, h;
    }
}
