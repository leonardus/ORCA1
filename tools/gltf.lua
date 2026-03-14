--[[
Binary data comes IN little-endian, and goes OUT big-endian

Due to limitations of glTF, this script does not detect
or resolve circular references in the node tree.
]]

--[[
Restrictions:
- There cannot be more than 1 skin/skeleton/rig
- There cannot be a mix of skinned and unskinned vertices
  (i.e, if one vertex has skinning information, the rest of them have to, too.)
- Max. 256 joints in a skeleton.
- Buffer data must be exported in the same file.
- Exported model must contain position, UV, and normals data.
- Animation samples must be evenly spaced in time

DCC/Unsupported:
- Buffer byte stride
- Sparse accessors
- Node transformations as matrices
]]

-----------------
-- SCRIPT INIT --
-----------------

local cpml = require("cpml")
local json = require("cjson") -- install this package with "CFLAGS=-O3 -Wall -pedantic -DNDEBUG -DLUA_COMPAT_5_3 -fPIC"
                              -- see: https://github.com/mpx/lua-cjson/issues/56
local base64 = require("base64")
local socket = require("socket")
local t_start = socket.gettime()
local t_end

local action = (arg[1] or ""):lower()
local infile = arg[2]
if (action == nil) or (action == "help") or (action == "--help") or (action == "-h") or (infile == nil) then
	print("Usage: gltf.lua <action> [args]")
	print("------------------")
	print("Available actions:")
	print("------------------")
	print("aclip <input> <clip name> <output>: extract animation clip data")
	print("geometry <input> <output>: extract mesh geometry data")
	return
end

local infd = io.open(infile, "r")
if infd == nil then
	print("Input/output error (infile). Did you type the path correctly?")
	return
end

local data = json.decode(infd:read("*a"))
if data == nil then
	print("Could not parse JSON for file " .. infile)
	return
end

print("(" .. infile .. ") glTF version: " .. data.asset.version)



-------------
-- HELPERS --
-------------

-- cpml.mat4.from_transform() is broken as of writing, so this is a custom implementation of it.
-- see this issue for more information: https://github.com/excessive/cpml/issues/83
local function mat4FromTransform(trans, rot, scale)
	local sm = cpml.mat4.new{
		scale.x, 0,       0,       0,
		0,       scale.y, 0,       0,
		0,       0,       scale.z, 0,
		0,       0,       0,       1,
	}

	local rm = cpml.mat4.from_angle_axis(rot:to_angle_axis())

	local rsm = rm * sm

	rsm[13] = trans.x
	rsm[14] = trans.y
	rsm[15] = trans.z

	return rsm
end

local DATA_TYPES = {
	[5120] = {size = 1, decode = "<b"},  -- signed byte
	[5121] = {size = 1, decode = "<B"},  -- unsigned byte
	[5122] = {size = 2, decode = "<i2"}, -- signed short
	[5123] = {size = 2, decode = "<I2"}, -- unsigned short
	[5125] = {size = 4, decode = "<I4"}, -- unsigned int
	[5126] = {size = 4, decode = "<f"},  -- float
}

local buffers = {}
setmetatable(buffers, {
	__index = function(t, k)
		if rawget(t, k) ~= nil then
			return rawget(t, k)
		end

		local origBuf = data.buffers[k]
		if origBuf.uri == nil or (origBuf.uri:sub(1,5) ~= "data:") then
			error("buffer must contain data URI")
			-- TODO: External resources
			-- realistically just local files but in a perfect world,
			-- network URIs too
		end
		if origBuf.byteStride then
			error("not supported: buffer.byteStride")
		end
		local hOctStream = "data:application/octet-stream;base64,"
		local hgltfbuffer = "data:application/gltf-buffer;base64,"
		local b64offset
		if origBuf.uri:sub(1, hOctStream:len()) == hOctStream then
			b64offset = hOctStream:len()+1
		elseif origBuf.uri:sub(1, hgltfbuffer:len()) == hgltfbuffer then
			b64offset = hgltfbuffer:len()+1
		else
			error("malformed header or mediatype not one of application/octet-stream or application/gltf-buffer")
			-- don't support anything else here/ this is not laziness
			-- spec: When data: URI is used for buffer storage, its
			-- mediatype field MUST be set to application/octet-stream
			-- or application/gltf-buffer.
		end
		t[k] = base64.decode(origBuf.uri:sub(b64offset))
		return t[k]
	end
})

local function getAccessorData(accessor)
	local bin
	if accessor.sparse or accessor.extensions then
		error("not supported: accessor.sparse or accessor.extensions")
	end
	if accessor.bufferView == nil then
		bin = string.rep(
			'\0',
			DATA_TYPES[accessor.componentType].size * accessor.count
		)
	else
		local bufferView = data.bufferViews[accessor.bufferView+1]
		if bufferView.stride ~= nil then
			error("not supported: bufferView.stride")
		end
		local accessorByteOffset = accessor.byteOffset or 0
		local bvByteOffset = bufferView.byteOffset or 0
		local byteOffset = accessorByteOffset + bvByteOffset
		local buffer = buffers[bufferView.buffer+1]
		local dStart = byteOffset + 1
		local dEnd = dStart + bufferView.byteLength
		bin = buffer:sub(dStart, dEnd)
	end

	local elements = {}

	local decode = DATA_TYPES[accessor.componentType].decode
	local componentSize = DATA_TYPES[accessor.componentType].size
	for i = 0, accessor.count - 1 do
		if accessor.type == "SCALAR" then
			table.insert(elements, (string.unpack(decode, bin, i*componentSize + 1)))
		elseif accessor.type == "VEC2" then
			local elemSize = componentSize * 2
			table.insert(elements, cpml.vec2.new(
				(string.unpack(decode, bin, i*elemSize + 0*componentSize + 1)),
				(string.unpack(decode, bin, i*elemSize + 1*componentSize + 1))
			))
		elseif accessor.type == "VEC3" then
			local elemSize = componentSize * 3
			table.insert(elements, cpml.vec3.new(
				(string.unpack(decode, bin, i*elemSize + 0*componentSize + 1)),
				(string.unpack(decode, bin, i*elemSize + 1*componentSize + 1)),
				(string.unpack(decode, bin, i*elemSize + 2*componentSize + 1))
			))
		elseif accessor.type == "VEC4" then
			local elemSize = componentSize * 4
			table.insert(elements, {
				(string.unpack(decode, bin, i*elemSize + 0*componentSize + 1)),
				(string.unpack(decode, bin, i*elemSize + 1*componentSize + 1)),
				(string.unpack(decode, bin, i*elemSize + 2*componentSize + 1)),
				(string.unpack(decode, bin, i*elemSize + 3*componentSize + 1))
			})
		elseif accessor.type == "MAT4" then
			local elemSize = componentSize * 16
			local mat = {}
			for j = 0, 15 do
				table.insert(
					mat,
					(string.unpack(decode, bin, i*elemSize +  j*componentSize + 1))
				)
			end
			table.insert(elements, cpml.mat4.new(mat))
		else
			error("Unknown accessor type \"" .. accessor.type .. "\". Quitting.")
		end
		-- TODO: MAT2, MAT3
	end

	return elements
end



---------------
-- REPACKING --
---------------

-- Build the node tree
local nodeTree = {}
nodeTree.children = {}
for i, node in pairs(data.nodes) do
	setmetatable(node, {
		indexed = false,
		idx = i-1,
		leaf = nil
	})
end
local function index(node, parent)
	local indexed = getmetatable(node).indexed
	local idx = getmetatable(node).idx
	if parent == nil then
		parent = nodeTree
	else
		-- mark for re-indexing; may have already been indexed without knowing parent
		nodeTree.children[idx] = nil
		indexed = false
	end
	if indexed == false then
		parent.children[idx] = {
			node = node,
			parent = parent,
			globalXf = nil,
			children = {}
		}
		getmetatable(node).indexed = true
		getmetatable(node).leaf = parent.children[idx]
		if node.children then
			for _, child in pairs(node.children) do
				index(data.nodes[child+1], parent.children[idx])
			end
		end
	end
end
for _, node in pairs(data.nodes) do
	index(node)
end

-- Calculate cumulative transformations for each node
local function globalXfRecurse(leaf)
	local ancestor = leaf
	local cumulative = cpml.mat4.identity()
	local TTL = 4096
	repeat
		local translation = ancestor.node.translation or {0, 0, 0}
		local rotation = ancestor.node.rotation or {0, 0, 0, 1}
		local scale = ancestor.node.scale or {1, 1, 1}
		local lclXf = mat4FromTransform(
			cpml.vec3.new(translation),
			cpml.quat.new(rotation),
			cpml.vec3.new(scale)
		)

		cumulative = lclXf * cumulative

		TTL = TTL - 1
		assert(TTL ~= 0, "TTL reached 0 (globalXfRecurse)")
		ancestor = ancestor.parent
	until ancestor.node == nil

	leaf.globalXf = cumulative

	for _, child in pairs(leaf.children or {}) do
		globalXfRecurse(child)
	end
end
for _, leaf in pairs(nodeTree.children) do
	globalXfRecurse(leaf)
end

-- Repack animation data
local numSamples = 0
local sampleInterval = 0.0
local samples = {}
local skin
local numJonts = 0
if action == "aclip" then
	if data.animations == nil or #data.animations == 0 then
		error("No animation data is present.")
	end
	local animName = arg[3]
	local anim
	for _, v in pairs(data.animations) do
		if v.name == animName then
			anim = v
		end
	end
	if anim == nil then
		error(string.format("Couldn't find an animation matching the name \"%s\".", animName))
	end

	data.skins = data.skins or {}
	if #data.skins > 1 then
		error("Model cannot contain more than 1 skeleton")
	elseif #data.skins == 1 then
		skin = data.skins[1]
		numJoints = #skin.joints
		assert(numJoints == data.accessors[skin.inverseBindMatrices+1].count)
	end

	assert(#anim.channels > 0, "Animation does not contain any animation data.")
	for _, channel in pairs(anim.channels) do
		local sampler = anim.samplers[channel.sampler + 1]
		local times = getAccessorData(data.accessors[sampler.input + 1])
		assert(#times >= 2, "Animation must have at least two samples.") -- (to calculate the interval)
		if numSamples ~= 0 then
			assert(#times == numSamples, string.format(
				"Sampler %d sample count %d did not match known/existing count %d",
				channel.sampler,
				#times,
				numSamples
			))
		end

		numSamples = #times
		sampleInterval = times[2] - times[1]

		-- ensure all samples are evenly spaced
		for i = numSamples, 2, -1 do
			local function fpEq(fp1, fp2)
				local allowableError = 1e-6
				return math.abs(fp2 - fp1) < allowableError
			end
			assert(fpEq(times[i] - times[i-1], sampleInterval),
				"Animation samples were not exported evenly spaced in time.")
		end
	end

	local nodeIdxToJointIdx = {} -- Map of node 0-index to inverse bind matrix 0-index
	for i, jointNodeIdx in pairs(skin.joints) do
		nodeIdxToJointIdx[jointNodeIdx] = i - 1
	end
	for i = 1, numSamples do
		samples[i] = {}
		for j = 0, numJoints - 1 do
			samples[i][j] = {}
		end
	end
	for _, channel in pairs(anim.channels) do
		local sampler = anim.samplers[channel.sampler + 1]
		local outputs = getAccessorData(data.accessors[sampler.output + 1])
		local jointIdx = nodeIdxToJointIdx[channel.target.node]
		assert(jointIdx ~= nil, "Animation channel referenced node exterior from the skeleton.")
		for i, v in pairs(outputs) do
			if channel.target.path == "translation" then
				samples[i][jointIdx].translation_lcl = v
			elseif channel.target.path == "rotation" then
				samples[i][jointIdx].rotation_lcl = cpml.quat.new(v[1], v[2], v[3], v[4])
			elseif channel.target.path == "scale" then
				samples[i][jointIdx].scale_lcl = v
			end
		end
	end

	for i, sample in pairs(samples) do
		for jointIdx, jointXf in pairs(sample) do
			local node = data.nodes[skin.joints[jointIdx + 1] + 1]

			local translation = {0, 0, 0}
			local rotation = {0, 0, 0, 1}
			local scale = {1, 1, 1}

			local jlt, jlr, jls = jointXf.translation_lcl, jointXf.rotation_lcl, jointXf.scale_lcl
			if jlt then translation = {jlt.x, jlt.y, jlt.z} end
			if jlr then rotation = {jlr.x, jlr.y, jlr.z, jlr.w} end
			if jls then scale = {jls.x, jls.y, jls.z} end

			node.translation = translation
			node.rotation = rotation
			node.scale = scale
		end
		for _, leaf in pairs(nodeTree.children) do
			globalXfRecurse(leaf, i)
		end
		for jointIdx, jointXf in pairs(sample) do
			local node = data.nodes[skin.joints[jointIdx + 1] + 1]
			sample[jointIdx].globalXf = getmetatable(node).leaf.globalXf
		end
	end
end

-- Build an intermediate representation of the geometry data before writing (repack)
local isSkinned
local models = {}
local function buildModelListRecurse(leaf)
	if leaf.node and leaf.node.mesh then
		local mesh = data.meshes[leaf.node.mesh+1]
		for _, primitive in pairs(mesh.primitives) do
			local attrs = primitive.attributes
			if (attrs.POSITION == nil) or (attrs.TEXCOORD_0 == nil)
				or (attrs.NORMAL == nil) or (primitive.indices == nil) then
				io.write("Node \"" .. leaf.node.name .. "\" missing one of the following ")
				io.write("attributes: POSITION, TEXCOORD_0, NORMAL, indices\n")
				print(attrs.POSITION, attrs.TEXCOORD_0, attrs.NORMAL, primitive.indices)
				print("Quitting.")
				error()
			end

			local model = {}
			model.geometry = {}
			model.leaf = leaf
			model.node = leaf.node
			model.globalXf = leaf.globalXf

			model.geometry.pos = getAccessorData(data.accessors[attrs.POSITION+1])
			model.geometry.uv = getAccessorData(data.accessors[attrs["TEXCOORD_0"]+1])
			model.geometry.normals = getAccessorData(data.accessors[attrs.NORMAL+1])
			model.geometry.indices = getAccessorData(data.accessors[primitive.indices+1])

			if attrs["JOINTS_0"] and attrs["WEIGHTS_0"] then
				if isSkinned == false then
					error("Mesh must contain either all skinned or unskinned verts")
				end
				isSkinned = true

				model.geometry.weights = getAccessorData(data.accessors[attrs["WEIGHTS_0"]+1])
				model.geometry.joints = getAccessorData(data.accessors[attrs["JOINTS_0"]+1])
			else
				isSkinned = false
			end

			 -- (#pos == #uv == #nml)
			assert((#model.geometry.pos == #model.geometry.uv) and (#model.geometry.uv == #model.geometry.normals))

			table.insert(models, model)
		end
	end
	for _, child in pairs(leaf.children or {}) do
		buildModelListRecurse(child)
	end
end
buildModelListRecurse(nodeTree)


--------------------
-- FINAL ASSEMBLY --
--------------------

local u32  = ">I4"
local u16  = ">I2"
local u8   = ">B"
local char = u8
local f32  = ">f"

local vec2f = f32..f32
local vec3f = f32..f32..f32
local vec4f = f32..f32..f32..f32
local vec4b = u8..u8..u8..u8

if action == "geometry" or action == "geo" then
	local outfile = arg[3]
	if outfile == nil then
		error("Output file not specified.")
	end
	local outfd = io.open(outfile, "w")
	if outfd == nil then
		error("Input/output error (outfile). Did you type the path correctly?")
	end

	local pos = {}
	local uv = {}
	local normals = {}
	local weights = {}
	local joints = {}
	local indices = {}
	for _, model in pairs(models) do
		local idxOffset = #pos
		local adjustedIndices = {}
		for k, v in pairs(model.geometry.indices) do
			adjustedIndices[k] = v + idxOffset
		end

		local function mergeArrays(t1, t2) -- add elements of t2 into t1
			for _, v in pairs(t2) do
				table.insert(t1, v)
			end
		end

		local adjustedPos = {}
		for i, lclPos in pairs(model.geometry.pos) do
			if not isSkinned then
				adjustedPos[i] = model.globalXf*lclPos
			else
				adjustedPos[i] = lclPos
			end
		end
		mergeArrays(pos, adjustedPos)
		mergeArrays(uv, model.geometry.uv)
		mergeArrays(normals, model.geometry.normals)
		mergeArrays(weights, model.geometry.weights or {})
		mergeArrays(joints, model.geometry.joints or {})
		mergeArrays(indices, adjustedIndices)
	end

	assert(#indices < 65536, "Indices count exceedes 16-bit unsigned integer limit")
	assert(#pos < 65536, "Vertices count exceedes 16-bit unsigned integer limit")

	print("mesh: " .. tostring(#pos) .. " vertices")

	outfd:write("AGEO") -- identifier
	outfd:write(string.pack(u8, isSkinned and 1 or 0)) -- isSkinned
	outfd:write(string.pack(u16, #indices)) -- num_indices
	outfd:write(string.pack(u16, #pos)) -- num_vertices

	for h = 0, #indices/3 - 1 do -- Reverse winding order
		for i = 3, 1, -1 do
			outfd:write(string.pack(u16, indices[h*3 + i]))
		end
	end
	for i = 1, #pos do
		outfd:write(string.pack(vec3f, normals[i].x, normals[i].y, normals[i].z))
		outfd:write(string.pack(vec3f, pos[i].x, pos[i].y, pos[i].z))
		outfd:write(string.pack(vec2f, uv[i].x, uv[i].y))
		if isSkinned then
			local w, j = weights[i], joints[i]
			outfd:write(string.pack(vec3f, w[1], w[2], w[3]))
			outfd:write(string.pack(vec4b, j[1], j[2], j[3], j[4]))
		end
	end
	outfd:close()
	print("model data written to " .. outfile)
elseif action == "aclip" then
	local outfile = arg[4]
	if outfile == nil then
		error("Output file not specified.")
	end
	local outfd = io.open(outfile, "w")
	if outfd == nil then
		error("Input/output error (outfile). Did you type the path correctly?")
	end

	print("animation: " .. tostring(#samples) .. " samples")

	outfd:write("AACLIP")
	outfd:write(string.pack(u8, numJoints))
	outfd:write(string.pack(u16, numSamples))
	outfd:write(string.pack(f32, sampleInterval))

	local ibms = getAccessorData(data.accessors[skin.inverseBindMatrices+1])
	for frameNumber = 1, numSamples do
		for jointIdx = 0, numJoints - 1 do
			local ib = ibms[jointIdx + 1]
			local jointXf = samples[frameNumber][jointIdx].globalXf
			jointXf = jointXf * ib
			for i, row in pairs(cpml.mat4.to_vec4s_cols(jointXf)) do
				if i < 4 then -- skip the last row (0 0 0 1)
					for j = 1,4 do
						outfd:write(string.pack(f32, row[j]))
					end
				end
			end
		end
	end
	print("animation data written to " .. outfile)
	outfd:close()
else
	error("Unknown action: \"" .. action .. "\"")
end

t_end = socket.gettime()
print(string.format("completed (%.1fms)", (t_end-t_start)*1000))
