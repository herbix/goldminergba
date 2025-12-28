-- Copyright (C) 2020  David Capello
--
-- This file is released under the terms of the MIT license.

local spr = app.activeSprite
local lay = app.activeLayer
if not spr then return print "No active sprite" end

if ColorMode.TILEMAP == nil then ColorMode.TILEMAP = 4 end
assert(ColorMode.TILEMAP == 4)

local fs = app.fs
local pc = app.pixelColor
local image_n = 0
local output_folder = fs.filePath(spr.filename)

local function write_short(file, short)
  file:write(string.char(short & 0xFF, (short >> 8) & 0xFF))
end

local function export_cel(layer_name, cel)
  local filename =  fs.joinPath(output_folder, app.fs.fileTitle(lay.sprite.filename) .. "_" .. layer_name .. "_" .. (cel.frameNumber-1) .. ".bin")

  if cel.image.colorMode == ColorMode.TILEMAP then
    local tilemap = cel.image
    local file = io.open(filename, "wb")
    write_short(file, tilemap.width)
    write_short(file, tilemap.height)
    -- save tilemap
    for it in tilemap:pixels() do
      local tile = it()
      local flag = pc.tileF(tile)
      local xFlip = (flag >> 31) & 1
      local yFlip = (flag >> 30) & 1
      write_short(file, (xFlip << 10) | (yFlip << 11) | pc.tileI(tile))
    end
    file:close()
  end
end

local function export_cels(layer_name, cels)
  for _,cel in ipairs(cels) do
    export_cel(layer_name, cel)
  end
end

local function export_layer(layer, export_layers)
  if layer.isImage then
    if #layer.cels >= 1 then
      export_cels(layer.name, layer.cels)
    end
  elseif layer.isGroup then
    export_layers(layer.layers)
  end
end

local function export_layers(layers)
  for _,layer in ipairs(layers) do
    if layer.isTilemap then
      export_layer(layer, export_layers)
    end
  end
end

-----------------------------------

export_layers(spr.layers)
