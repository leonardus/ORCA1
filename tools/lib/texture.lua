local zlib = require("zlib")

local function colorAdd(op1, op2)
	return {
		R = op1.R + op2.R,
		G = op1.G + op2.G,
		B = op1.B + op2.B,
		A = op1.A + op2.A
	}
end

local function colorSub(op1, op2)
	return {
		R = op1.R - op2.R,
		G = op1.G - op2.G,
		B = op1.B - op2.B,
		A = op1.A - op2.A
	}
end

local function colorMul(op1, op2)
	if type(op1) == "number" then
		_op1 = op1
		op1 = op2
		op2 = _op1
	end
	if type(op2) == "number" then
		return {
			R = op1.R * op2,
			G = op1.G * op2,
			B = op1.B * op2,
			A = op1.A * op2
		}
	else
		return {
			R = op1.R * op2.R,
			G = op1.G * op2.G,
			B = op1.B * op2.B,
			A = op1.A * op2.A
		}
	end
end

local function colorDiv(op1, op2)
	if type(op1) == "number" then
		_op1 = op1
		op1 = op2
		op2 = _op1
	end
	if type(op2) == "number" then
		return {
			R = op1.R / op2,
			G = op1.G / op2,
			B = op1.B / op2,
			A = op1.A / op2
		}
	else
		return {
			R = op1.R / op2.R,
			G = op1.G / op2.G,
			B = op1.B / op2.B,
			A = op1.A / op2.A
		}
	end
end

local function decodePNG(pngBytes)
	local PNG_HEADER = "\x89PNG\r\n\x1a\n"
	assert(pngBytes:sub(1, PNG_HEADER:len()), "Not a PNG file")

	local chunks = {}
	do
		local readStart = PNG_HEADER:len() + 1
		while readStart < pngBytes:len() do
			local chunk = pngBytes:sub(readStart)
			local chunkLength = string.unpack(">I4", chunk)
			local chunkType = chunk:sub(5, 8)
			local chunkData = chunk:sub(9, 9 + chunkLength - 1)

			local crc32_a = chunk:sub(9 + chunkLength, 9 + chunkLength + 3)
			crc32_a = string.unpack(">I4", crc32_a)
			local crc32_b = zlib.crc32()(chunkType .. chunkData)
			assert(crc32_a == crc32_b, "CRC mismatch")

			if chunks[chunkType] ~= nil then
				if chunkType == "IDAT" then
					chunks[chunkType] = chunks[chunkType] .. chunkData
				else
					print(string.format("WARNING: Duplicate chunks of type \"%s\".", chunkType))
				end
			else
				chunks[chunkType] = chunkData
			end

			readStart = readStart + 9 + chunkLength + 3
		end
	end

	local header = chunks["IHDR"]
	local width = string.unpack(">I4", header:sub(1, 4))
	local height = string.unpack(">I4", header:sub(5, 8))
	local bitDepth = string.unpack("B", header:sub(9, 9))
	local colorType = string.unpack("B", header:sub(10, 10))
	local compressionMethod = string.unpack("B", header:sub(11, 11))
	local filterMethod = string.unpack("B", header:sub(12, 12))
	local interlaceMethod = string.unpack("B", header:sub(12, 12))
	assert(compressionMethod == 0, "Compression method is not deflate")
	assert(filterMethod == 0, "Filter method is not adaptive filtering")
	assert(bitDepth == 8, "Bit depths other than 8 are unsupported") -- TODO

	local TRUECOLOR = 2
	local TRUECOLOR_ALPHA = 6
	local bytesPerPixel
	if colorType == TRUECOLOR then
		bytesPerPixel = 3
	elseif colorType == TRUECOLOR_ALPHA then
		bytesPerPixel = 4
	else
		error("Unsupported color type: " .. tostring(colorType)) -- TODO
	end

	local inflated = zlib.inflate()(chunks["IDAT"])

	local filteringMethods = {}
	for row = 1, height do
		local fmByte = (bytesPerPixel*width + 1)*(row - 1) + 1
		filteringMethods[row] = string.unpack("B", inflated:sub(fmByte, fmByte))
	end

	local filtered = {}
	local reconstructed = {}

	-- Row and column "0" need to be filled with zeroes
	-- see: https://www.w3.org/TR/2022/WD-png-3-20221025/#9Filter-types
	for col = 0, width do
		filtered[col] = {}
		reconstructed[col] = {}
		filtered[col][0] = {0, 0, 0, 0}
		reconstructed[col][0] = {0, 0, 0, 0}
	end
	for row = 0, height do
		filtered[0][row] = {0, 0, 0, 0}
		reconstructed[0][row] = {0, 0, 0, 0}
	end

	for row = 1, height do
		for col = 1, width do
			local pixel = {0, 0, 0, 255}

			local pStart = (bytesPerPixel*width + 1)*(row - 1) + 1 + bytesPerPixel*(col - 1) + 1
			pixel[1] = string.unpack("B", inflated:sub(pStart, pStart))
			pixel[2] = string.unpack("B", inflated:sub(pStart + 1, pStart + 1))
			pixel[3] = string.unpack("B", inflated:sub(pStart + 2, pStart + 2))
			if colorType == TRUECOLOR_ALPHA then
				pixel[4] = string.unpack("B", inflated:sub(pStart + 3, pStart + 3))
			end

			filtered[col][row] = pixel
		end
	end

	local function reconstruct(row, col)
		if reconstructed[col][row] then return end

		reconstruct(row, col - 1)
		reconstruct(row - 1, col)
		reconstruct(row - 1, col - 1)
		local recon_a = reconstructed[col - 1][row]
		local recon_b = reconstructed[col][row - 1]
		local recon_c = reconstructed[col - 1][row - 1]
		local filt_x = filtered[col][row]
		local method = filteringMethods[row]
		reconstructed[col][row] = {}
		for ch = 1, bytesPerPixel do
			if method == 0 then
				reconstructed[col][row][ch] = filt_x[ch]
			elseif method == 1 then
				reconstructed[col][row][ch] = filt_x[ch] + recon_a[ch]
			elseif method == 2 then
				reconstructed[col][row][ch] = filt_x[ch] + recon_b[ch]
			elseif method == 3 then
				reconstructed[col][row][ch] = filt_x[ch] + math.floor((recon_a[ch] + recon_b[ch])/2)
			elseif method == 4 then
				local function paethPred(a, b, c)
					-- https://www.w3.org/TR/2022/WD-png-3-20221025/#9Filter-type-4-Paeth
					local p = a + b - c
					local pa = math.abs(p - a)
					local pb = math.abs(p - b)
					local pc = math.abs(p - c)
					local Pr
					if pa <= pb and pa <= pc then
						Pr = a
					elseif pb <= pc then
						Pr = b
					else
						Pr = c
					end
					return Pr
				end
				reconstructed[col][row][ch] = filt_x[ch] + paethPred(recon_a[ch], recon_b[ch], recon_c[ch])
			end
			reconstructed[col][row][ch] = reconstructed[col][row][ch] % 256
		end

		reconstructed[col][row].R = reconstructed[col][row][1]
		reconstructed[col][row].G = reconstructed[col][row][2]
		reconstructed[col][row].B = reconstructed[col][row][3]
		reconstructed[col][row].A = reconstructed[col][row][4] or 255
		setmetatable(reconstructed[col][row], colorOps)
	end
	for row = 1, height do
		for col = 1, width do
			reconstruct(row, col)
		end
	end

	return {
		width = width,
		height = height,
		bitDepth = bitDepth,
		colorType = colorType,
		compressionMethod = compressionMethod,
		filterMethod = filterMethod,
		interlaceMethod = interlaceMethod,
		pixels = reconstructed
	}
end

local texture = {}

texture.pngToRgba = function(pngBytes)
	local bytes = {}
	local image = decodePNG(pngBytes)

	for tileY = 0, image.height/4 - 1 do
	for tileX = 0, image.width/4 - 1 do
		for texelY = 1, 4 do
		for texelX = 1, 4 do
			local srcPixel = image.pixels[tileX*4 + texelX][tileY*4 + texelY]
			table.insert(bytes, string.char(srcPixel.A or 255))
			table.insert(bytes, string.char(srcPixel.R))
		end
		end
		for texelY = 1, 4 do
		for texelX = 1, 4 do
			local srcPixel = image.pixels[tileX*4 + texelX][tileY*4 + texelY]
			table.insert(bytes, string.char(srcPixel.G))
			table.insert(bytes, string.char(srcPixel.B))
		end
		end
	end
	end

	return image.width, image.height, table.concat(bytes)
end

texture.pngToCmpr = function(pngBytes)
	-- Reading list:
	-- https://www.reedbeta.com/blog/understanding-bcn-texture-compression-formats/
	-- https://www.researchgate.net/publication/259000525_Real-Time_DXT_Compression
	-- https://www.gc-forever.com/yagcd/chap17.html#sec17.14

	local function rgb24ToRgb565(r, g, b)
		assert(r < 2^8 and g < 2^8 and b < 2^8, "RGB24 Out of range")
		return r >> 3, g >> 2, b >> 3
	end

	local function rgb565ToU16(r, g, b)
		assert(r < 2^5 and g < 2^6 and b < 2^5, "RGB565 Out of range")
		return (r << 11) | (g << 5) | b
	end

	local function colorDistance(c1, c2)
		return math.sqrt(
			(c1.R - c2.R)^2 +
			(c1.G - c2.G)^2 +
			(c1.B - c2.B)^2
		)
	end

	local function buildTexelBlock(texels)
		-- TODO: Use Principal Component Analysis to derive Color0 and Color3.
		-- Will likely improve visual quality of compressed textures.
		-- Right now this uses the naive approach of finding the two colors with
		-- the furthest distance apart in (R, G, B) 3D space.

		local containsAlpha = false
		for _, t in pairs(texels) do
			if t.A < 255 then
				containsAlpha = true
				break
			end
		end

		local COLOR0, COLOR1 = texels[1], texels[1]
		local highest = 0
		for _, t1 in pairs(texels) do
			for _, t2 in pairs(texels) do
				local distance = colorDistance(t1, t2)
				if distance > highest then
					COLOR0 = t1
					COLOR1 = t2
					highest = distance
				end
			end
		end

		local color0U16 = rgb565ToU16(rgb24ToRgb565(COLOR0.R, COLOR0.G, COLOR0.B))
		local color1U16 = rgb565ToU16(rgb24ToRgb565(COLOR1.R, COLOR1.G, COLOR1.B))
		if (color0U16 > color1U16 and containsAlpha) or (color0U16 <= color1U16 and not containsAlpha) then
			-- for alpha, COLOR1 must be <= COLOR0, so these need to be swapped
			COLOR0, COLOR1 = COLOR1, COLOR0
			color0U16, color1U16 = color1U16, color0U16
		end

		local rows = {0, 0, 0, 0}
		for i, t in pairs(texels) do
			local closestClrCode
			if t.A > 0 and t.A < 255 then
				print("WARNING: Texel block contains partially-transparent pixel.")
			end
			if t.A < 128 then -- transparent pixel
				closestClrCode = 0x3 -- 0b11
			else -- opaque pixel
				local palette = {
					[0] = COLOR0,
					[1] = COLOR1
				}
				if hasAlpha or (color0U16 == color1U16) then
					palette[2] = colorDiv(colorAdd(COLOR0, COLOR1), 2)
				else
					palette[2] = colorDiv(colorAdd(colorMul(2, COLOR0), COLOR1), 3)
					palette[3] = colorDiv(colorAdd(colorMul(2, COLOR1), COLOR0), 3)
				end

				local lowestDistance = math.huge
				for code, color in pairs(palette) do
					local distance = colorDistance(t, color)
					if distance < lowestDistance then
						lowestDistance = distance
						closestClrCode = code
					end
				end
			end

			local row = math.floor((i - 1)/4) + 1
			local col = (i - 1)%4 + 1
			local shiftLeft = 8 - col*2
			rows[row] = rows[row] | (closestClrCode << shiftLeft)
		end
		for k, v in pairs(rows) do rows[k] = string.char(v) end

		return string.pack(">I2>I2", color0U16, color1U16) .. table.concat(rows)
	end

	local image = decodePNG(pngBytes)
	assert(image.width%8 == 0 and image.height%8 == 0,
		"Textures for compression must have dimensions that are multiples of 8")

	local bytes = {}
	for tileY = 0, image.height/8 - 1 do
	for tileX = 0, image.width/8 - 1 do
		for txlBlockY = 0, 1 do
		for txlBlockX = 0, 1 do
			local texels = {}
			for y = 1, 4 do
			for x = 1, 4 do
				table.insert(texels, image.pixels[tileX*8 + txlBlockX*4 + x][tileY*8 + txlBlockY*4 + y])
			end
			end
			table.insert(bytes, buildTexelBlock(texels))
		end
		end
	end
	end

	bytes = table.concat(bytes)
	return image.width, image.height, bytes
end

return texture
