package io.chaofan.gbagfxhelper;

import javax.imageio.ImageIO;
import javax.swing.*;
import java.awt.*;
import java.awt.event.ActionEvent;
import java.awt.event.MouseAdapter;
import java.awt.event.MouseEvent;
import java.awt.image.BufferedImage;
import java.io.*;

public class MapEditor extends JFrame {
    private final JTextField widthTextField;
    private final JTextField heightTextField;
    private final JTextField offsetTextField;
    private final TileSelector tileSelector;
    private final Map map;

    private BufferedImage tileSetImage;
    private int selectedTileIndex = 0;
    private final int[][] mapData = new int[256][256];
    private int mapWidth = 30;
    private int mapHeight = 20;
    private int offset = 0;
    private final JFileChooser fileChooser = new JFileChooser();

    public MapEditor() {
        setTitle("Map Editor");
        setSize(1600, 900);
        setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
        setLocationRelativeTo(null);
        setLayout(new BorderLayout());

        JPanel topPanel = new JPanel();
        topPanel.setLayout(null);
        topPanel.setPreferredSize(new Dimension(30, 30));
        add(topPanel, BorderLayout.NORTH);

        JButton openTileSetButton = new JButton("Open Tile Set");
        openTileSetButton.setLocation(0, 0);
        openTileSetButton.setSize(150, 30);
        openTileSetButton.addActionListener(this::openTileSet);
        topPanel.add(openTileSetButton);

        JButton openBinaryButton = new JButton("Open Binary");
        openBinaryButton.setLocation(150, 0);
        openBinaryButton.setSize(150, 30);
        openBinaryButton.addActionListener(this::openBinary);
        topPanel.add(openBinaryButton);

        JButton saveButton = new JButton("Save");
        saveButton.setLocation(300, 0);
        saveButton.setSize(150, 30);
        saveButton.addActionListener(this::save);
        topPanel.add(saveButton);

        widthTextField = new JTextField();
        widthTextField.setLocation(450, 0);
        widthTextField.setSize(100, 30);
        widthTextField.addActionListener(this::changeMapSize);
        widthTextField.setText("30");
        topPanel.add(widthTextField);

        heightTextField = new JTextField();
        heightTextField.setLocation(550, 0);
        heightTextField.setSize(100, 30);
        heightTextField.addActionListener(this::changeMapSize);
        heightTextField.setText("20");
        topPanel.add(heightTextField);

        offsetTextField = new JTextField();
        offsetTextField.setLocation(650, 0);
        offsetTextField.setSize(100, 30);
        offsetTextField.addActionListener(this::changeOffset);
        offsetTextField.setText("0");
        topPanel.add(offsetTextField);

        tileSelector = new TileSelector();
        JScrollPane tileSelectorOuter = new JScrollPane(tileSelector);
        tileSelectorOuter.setPreferredSize(new Dimension(280, 900));
        add(tileSelectorOuter, BorderLayout.WEST);

        map = new Map();
        map.setPreferredSize(new Dimension(2000, 2000));
        JScrollPane mapOuter = new JScrollPane(map);
        mapOuter.setSize(1400, 900);
        add(mapOuter, BorderLayout.CENTER);
    }

    private void changeMapSize(ActionEvent actionEvent) {
        this.mapWidth = Integer.parseInt(widthTextField.getText());
        this.mapHeight = Integer.parseInt(heightTextField.getText());
        map.repaint();
    }

    private void changeOffset(ActionEvent actionEvent) {
        this.offset = Integer.parseInt(offsetTextField.getText());
        map.repaint();
    }

    private void save(ActionEvent actionEvent) {
        fileChooser.setFileSelectionMode(JFileChooser.FILES_ONLY);
        int returnValue = fileChooser.showSaveDialog(this);
        if (returnValue == JFileChooser.APPROVE_OPTION) {
            try (FileOutputStream fout = new FileOutputStream(fileChooser.getSelectedFile())){
                DataOutputStream out = new DataOutputStream(fout);
                out.writeShort(Short.reverseBytes((short) mapWidth));
                out.writeShort(Short.reverseBytes((short) mapHeight));
                for (int i = 0; i < mapHeight; i++) {
                    for (int j = 0; j < mapWidth; j++) {
                        out.writeShort(Short.reverseBytes((short) mapData[i][j]));
                    }
                }
                out.writeShort(Short.reverseBytes((short) offset));
            } catch (Exception ignored) {
            }
        }
    }

    private void openBinary(ActionEvent actionEvent) {
        fileChooser.setFileSelectionMode(JFileChooser.FILES_ONLY);
        int returnValue = fileChooser.showOpenDialog(this);
        if (returnValue == JFileChooser.APPROVE_OPTION) {
            try (FileInputStream fin = new FileInputStream(fileChooser.getSelectedFile())) {
                DataInputStream in = new DataInputStream(fin);
                mapWidth = Short.reverseBytes(in.readShort()) & 0xFFFF;
                mapHeight = Short.reverseBytes(in.readShort()) & 0xFFFF;
                for (int i = 0; i < mapHeight; i++) {
                    for (int j = 0; j < mapWidth; j++) {
                        mapData[i][j] = Short.reverseBytes(in.readShort()) & 0xFFFF;
                    }
                }
                widthTextField.setText(String.valueOf(mapWidth));
                heightTextField.setText(String.valueOf(mapHeight));
                offset = Short.reverseBytes(in.readShort()) & 0xFFFF;
                offsetTextField.setText(String.valueOf(offset));
            } catch (Exception ignored) {
            } finally {
                map.repaint();
            }
        }
    }

    private void openTileSet(ActionEvent actionEvent) {
        fileChooser.setFileSelectionMode(JFileChooser.FILES_ONLY);
        int returnValue = fileChooser.showOpenDialog(this);
        if (returnValue == JFileChooser.APPROVE_OPTION) {
            try {
                tileSetImage = ImageIO.read(fileChooser.getSelectedFile());
                tileSelector.setPreferredSize(new Dimension(256, tileSetImage.getWidth() * tileSetImage.getHeight() / 8 / 8 / 8 * 32));
                tileSelector.repaint();
                map.repaint();
            } catch (IOException e) {
                tileSetImage = null;
            }
        }
    }

    public static void main(String[] args) throws UnsupportedLookAndFeelException, ClassNotFoundException, InstantiationException, IllegalAccessException {
        UIManager.setLookAndFeel(UIManager.getSystemLookAndFeelClassName());
        MapEditor editor = new MapEditor();
        editor.setVisible(true);
    }

    private class TileSelector extends JPanel {
        private final Color selectedColor = new Color(0x80FFFF00, true);

        public TileSelector() {
            addMouseListener(new MouseAdapter() {
                @Override
                public void mouseClicked(MouseEvent evt) {
                    int index = (evt.getY() / 32) * 8 + (evt.getX() / 32);
                    if (tileSetImage != null && index < tileSetImage.getWidth() * tileSetImage.getHeight() / 8 / 8) {
                        selectedTileIndex = index;
                        repaint();
                    }
                }
            });
        }

        @Override
        public void paint(Graphics g) {
            super.paint(g);
            if (tileSetImage != null) {
                int index = 0;
                for (int i = 0; i < tileSetImage.getHeight(); i += 8) {
                    for (int j = 0; j < tileSetImage.getWidth(); j += 8) {
                        int x = index % 8;
                        int y = index / 8;
                        g.drawImage(tileSetImage, x * 32, y * 32, x * 32 + 32, y * 32 + 32, j, i, j + 8, i + 8, null);
                        if (index == selectedTileIndex) {
                            g.setColor(selectedColor);
                            g.fillRect(x * 32, y * 32, 32, 32);
                        }
                        index++;
                    }
                }
            }
        }
    }

    private class Map extends JPanel {
        public Map() {
            MouseAdapter adapter = new MouseAdapter() {
                private boolean pressed;

                @Override
                public void mouseClicked(MouseEvent evt) {
                    if (evt.getButton() == MouseEvent.BUTTON2) {
                        int x = evt.getX() / 32;
                        int y = evt.getY() / 32;
                        if (x < mapWidth && y < mapHeight && y < mapData.length && x < mapData[y].length) {
                            selectedTileIndex = mapData[y][x];
                            tileSelector.repaint();
                        }
                    } else if (evt.getButton() == MouseEvent.BUTTON3) {
                        int x = evt.getX() / 32;
                        int y = evt.getY() / 32;
                        if (x < mapWidth && y < mapHeight && y < mapData.length && x < mapData[y].length) {
                            int data = mapData[y][x];
                            mapData[y][x] = (data & (~(3 << 10))) | (data + (1 << 10) & (3 << 10));
                            repaint();
                        }
                    }
                }

                @Override
                public void mousePressed(MouseEvent e) {
                    if (e.getButton() == MouseEvent.BUTTON1) {
                        pressed = true;
                    }
                }

                @Override
                public void mouseReleased(MouseEvent e) {
                    this.mouseDragged(e);
                    pressed = false;
                }

                @Override
                public void mouseExited(MouseEvent e) {
                    this.mouseDragged(e);
                    pressed = false;
                }

                @Override
                public void mouseDragged(MouseEvent evt) {
                    if (pressed) {
                        int x = evt.getX() / 32;
                        int y = evt.getY() / 32;
                        if (x < mapWidth && y < mapHeight && y < mapData.length && x < mapData[y].length) {
                            mapData[y][x] = selectedTileIndex + offset;
                            repaint();
                        }
                    }
                }
            };
            addMouseListener(adapter);
            addMouseMotionListener(adapter);
        }

        @Override
        public void paint(Graphics g) {
            super.paint(g);
            if (tileSetImage != null) {
                int tileIndexMask = (1 << 10) - 1;
                int tilesPerRow = tileSetImage.getWidth() / 8;
                for (int i = 0; i < mapHeight && i < mapData.length; i++) {
                    for (int j = 0; j < mapWidth && j < mapData[i].length; j++) {
                        int tileIndex = mapData[i][j] - offset;
                        if (tileIndex < 0) {
                            continue;
                        }
                        int tileX = (tileIndex & tileIndexMask) % tilesPerRow;
                        int tileY = (tileIndex & tileIndexMask) / tilesPerRow;
                        int x = j * 32;
                        int y = i * 32;
                        boolean flipX = (tileIndex & (1 << 10)) != 0;
                        boolean flipY = (tileIndex & (1 << 11)) != 0;
                        int dx1 = flipX ? x + 32 : x;
                        int dy1 = flipY ? y + 32 : y;
                        int dx2 = flipX ? x : x + 32;
                        int dy2 = flipY ? y : y + 32;
                        g.drawImage(tileSetImage, dx1, dy1, dx2, dy2, tileX * 8, tileY * 8, tileX * 8 + 8, tileY * 8 + 8, null);
                    }
                }
            }

            g.setColor(Color.BLACK);
            for (int i = 0; i <= mapWidth; i++) {
                g.drawLine(i * 32, 0, i * 32, mapHeight * 32);
            }
            for (int i = 0; i <= mapHeight; i++) {
                g.drawLine(0, i * 32, mapWidth * 32, i * 32);
            }
        }
    }
}
