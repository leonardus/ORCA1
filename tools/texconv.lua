local textureTools = require("lib.texture")

if arg[1] == nil or arg[2] == nil or arg[3] == nil or arg[1] == "help" or arg[1] == "--help" or arg[1] == "-h" then
	print("Usage: texconv.lua <input.png> <rgba | cmpr> <output.texture>")
end

local formatter, fmtByte
if arg[1]:lower() == "rgba8" then
	formatter = textureTools.pngToRgba
	fmtByte = 8
elseif arg[1]:lower() == "cmpr" then
	formatter = textureTools.pngToCmpr
	fmtByte = 9
else
	error("Unknown texture format: \"" .. arg[1] .. "\"")
end

local infd = io.open(arg[2], "r")
local outfd = io.open(arg[3], "w")
if infd == nil then
	print("Input/output error (infile). Did you type the path correctly?")
	return
end
if outfd == nil then
	print("Input/output error (outfile). Did you type the path correctly?")
	return
end

io.write(string.format("(texconv.lua) %s -> %s... ", arg[1], arg[3]))
io.flush()

local pngBytes = infd:read("*a")
infd:close()

local width, height, contents = formatter(pngBytes)
outfd:write("AMT")
outfd:write(string.pack(">B", fmtByte))
outfd:write(string.pack(">I2", width))
outfd:write(string.pack(">I2", height))
outfd:write(string.pack(">I4", contents:len()))
outfd:write(contents)

outfd:close()
io.write(string.format("Done (%d bytes).\n", contents:len()))
