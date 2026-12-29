extends SceneTree

func _initialize():
	var args = OS.get_cmdline_user_args()
	ResourceLoader.set_abort_on_missing_resources(false)
	if not ProjectSettings.load_resource_pack(args[0], false):
		quit(1)
		return
	var ids = {"dealer head rigged1":"face", "shotgun main1":"gun", "dealer hands on table1":"hands",
		"single shell main1":"shell", "tabletop standalone export2":"table", "dealer head crushed test1":"hurt",
		"main items1":"items", "new items main1":"extra", "handsaw1":"saw",
		"backroom blockout6":"room", "tabletop health counter export1":"health",
		"health counter main1":"counter", "tabletop briefcase1":"case", "shotgun with hands2":"arms",
		"backroom upper cables1":"wires", "main hand instance_L":"hand"}
	for file in DirAccess.get_files_at("res://.godot/imported"):
		if file.begins_with("temp gunshot_") or file.begins_with("health counter beep2.wav-"):
			var sample = load("res://.godot/imported/" + file)
			sample.save_to_wav(args[1] + "/" + file.get_slice(".wav-", 0) + ".wav")
		if not file.ends_with(".scn"): continue
		var id = file.get_slice(".glb-", 0)
		if not id in ids: continue
		var model = load("res://.godot/imported/" + file).instantiate()
		var out = FileAccess.open(args[1] + "/" + ids[id] + ".mesh", FileAccess.WRITE)
		var nodes = FileAccess.open(args[1] + "/" + ids[id] + ".names", FileAccess.WRITE)
		var count = 0
		for node in model.find_children("*", "MeshInstance3D"):
			var m = node.mesh
			var xf = node.transform
			var parent = node.get_parent()
			while parent != model and parent is Node3D:
				xf = parent.transform * xf
				parent = parent.get_parent()
			for i in m.get_surface_count():
				var a = m.surface_get_arrays(i)
				var mat = m.surface_get_material(i)
				var vertices: PackedVector3Array = xf * a[Mesh.ARRAY_VERTEX]
				var normals: PackedVector3Array = a[Mesh.ARRAY_NORMAL]
				for k in normals.size():
					normals[k] = (xf.basis * normals[k]).normalized()
				var indices = a[Mesh.ARRAY_INDEX]
				if not indices: indices = PackedInt32Array(range(vertices.size()))
				var uv = a[Mesh.ARRAY_TEX_UV]
				if not uv:
					uv = PackedVector2Array()
					uv.resize(vertices.size())
				out.store_pascal_string(mat.resource_name if mat else "-")
				nodes.store_line(node.name)
				out.store_32(vertices.size())
				out.store_32(indices.size())
				out.store_buffer(vertices.to_byte_array())
				out.store_buffer(normals.to_byte_array())
				out.store_buffer(uv.to_byte_array())
				out.store_buffer(indices.to_byte_array())
				count += indices.size()/3
		out.close()
		nodes.close()
		print(id, ": ", count, " triangles")
		model.free()
	quit(0)
