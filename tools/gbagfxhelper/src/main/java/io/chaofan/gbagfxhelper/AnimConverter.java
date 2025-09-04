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

public class AnimConverter {
    public static void main(String[] args) throws IOException {
        if (args.length < 2) {
            System.out.println("Usage: java -jar AnimConverter.jar <input> <outdir>");
            return;
        }

        Properties properties = new Properties();
        File txtFile = new File(args[0]);
        properties.load(new FileInputStream(txtFile));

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
        for (AnimImageFrameData frameData : imageFrameDataSet) {
            imageFrames[frameIndex] = frameData;
            imageFrameIndexMap.put(frameData, frameIndex);
            frameIndex++;
        }

        // load image
        PaletteData paletteData = new PaletteData(paletteFile);
        BufferedImage image = ImageIO.read(imageFile);
        byte[][] imageBuffer = new byte[image.getHeight()][(image.getWidth() + 7) / 8 * 8];
        for (AnimImageFrameData imageFrame : imageFrames) {
            for (int y = imageFrame.y; y < imageFrame.y + imageFrame.h; y++) {
                for (int x = imageFrame.x; x < imageFrame.x + imageFrame.w; x++) {
                    int color = image.getRGB(x, y);
                    int minIndex = paletteData.findNearestColorIndex(color, imageFrame.palette);
                    imageBuffer[y][x] = (byte) minIndex;
                }
            }
        }

        // begin output
        File outDir = new File(args[1]);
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
            //out.writeByte(frameData.palette);
            out.writeByte(frameData.x);
            out.writeByte(frameData.y);
            out.writeByte(frameData.w);
            out.writeByte(frameData.h);
            bytesWritten += 4;
        }

        // padding
        int targetBytes = (bytesWritten + 3) / 4 * 4;
        while (bytesWritten < targetBytes) {
            out.writeByte(0);
            bytesWritten++;
        }

        // image
        out.writeShort(reverseShort(imageBuffer[0].length / 2));
        out.writeShort(reverseShort(image.getWidth()));
        out.writeShort(reverseShort(image.getHeight()));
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
