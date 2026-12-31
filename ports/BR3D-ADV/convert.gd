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
		"backroom upper cables1":"wires", "main hand instance_L":"hand",
		"restroom1":"rest","lobby area blockout5":"club","player leg1":"leg",
		"smoking dude12":"smoker","briefcase machine1":"machine","player vehicle1":"car",
		"dealer hands main1":"palms","release form patched2":"paper","double nothing machine1":"double",
		"smoker dude revive player1":"rescue","crt main1":"crt","player defib device3":"paddles",
		"signature machine2":"sign","vehicle backdrop1":"street","orange3":"orange","shell waterfall2":"waterfall"}
	ids.merge({"heaven1":"gates","heaven pokers reimport1":"spikes","bird copy1":"bird",
		"signature machine lid1":"lid","signature machine writer1":"writer"})
	for file in DirAccess.get_files_at("res://localization"):
		if not file.ends_with(".translation") or not "Sheet26." in file: continue
		var translation = load("res://localization/"+file)
		var lines = {}
		for key in ["START","MP_UI MULTIPLAYER","OPTIONS","CREDITS","EXIT","AUDIO/VIDEO","OPTIONS LANGUAGE","CONTROLLER","RETURN","COLORBLIND_MODE","MP_TOGGLE BW","MAIN CREDITS","ATTRIBUTION SPECIAL THANKS","REBINDING","SELECT DEVICE","NAVIGATE UP","NAVIGATE DOWN","NAVIGATE LEFT","NAVIGATE RIGHT","SELECT","RESTART","BACK","RESET KEYBINDS","ENGLISH","ESTONIA","FRENCH","SPANISH","SPANISH_LATIN AMERICA","ITALIAN","GERMAN","PORTUGUESE_BRAZIL","PORTUGUESE_PORTUGAL","CHINESE_SIMPLIFIED","CHINESE_TRADITIONAL","JAPANESE","KOREAN","RUSSIAN","UKRANIAN","TURKISH","POLISH","MUSIC","ON","OFF","YES","NO","CONTINUE","NEW GAME"]:
			lines[key] = translation.get_message(key)
		var locale = file.get_slice("Sheet26.",1)
		var sheet = load("res://localization/"+file.replace("Sheet26","Sheet47"))
		var multi = load("res://multiplayer/mp_localization/"+file.replace("Sheet26","multiplayer24"))
		for key in ["RETRY","DEAD","WELCOME","WAIVER","SHELL INSERT1","SHELL INSERT2","MORE INTERESTING","MORE ITEMS","FINAL SHOW1","FINAL SHOW2","FINAL SHOW3","BETTER NOT","YOURE LUCKY","THE NIGHT","DEALER","SELF","YOU","CONSUME","IMPAIR","PLAYER WINS","DOUBLE","LIVEROUND","BLANKROUND","LIVEROUNDS","BLANKROUNDS","SHOTS FIRED","DOORS KICKED","SHELLS EJECTED","ML DRANK","ROUNDS BEAT","TOTAL CASH","CIGS SMOKED","PRESS ANY BUTTON REMAP","ARE YOU READY","CONGRATULATIONS","GET UP","ITEMS EACH"]:
			lines[key] = translation.get_message(key)
		for item in ["HANDSAW","MAGNIFIER","BEER","CIGARETTE","HANDCUFFS","MEDICINE","PHONE","ADRENALINE","INVERTER","SHOTGUN"]:
			lines[item] = translation.get_message(item)
			lines[item+" DESC"] = translation.get_message(item+" DESC")
		for key in lines:
			if sheet.get_message(key): lines[key] = sheet.get_message(key)
			if multi.get_message(key): lines[key] = multi.get_message(key)
		var out = FileAccess.open(args[1]+"/"+locale+".json",FileAccess.WRITE)
		out.store_string(JSON.stringify(lines))
		out.close()
	for file in DirAccess.get_files_at("res://.godot/imported"):
		if file.ends_with(".fontdata") and (file.begins_with("fake receipt") or file.begins_with("Fake Receipt") or file.begins_with("NotoSans") or file.begins_with("DOTMATRI.TTF-") or file.begins_with("hydrogen.ttf-")):
			var font = load("res://.godot/imported/"+file)
			var fontfile = FileAccess.open(args[1]+"/"+file.get_slice(".ttf-",0).get_slice(".otf-",0).get_slice(".TTF-",0)+".font",FileAccess.WRITE)
			fontfile.store_buffer(font.data)
			fontfile.close()
		if file.ends_with(".ctex") and file.get_slice(".png-",0) in ["logo1 main buckshot2","ratchet 1080 posterized","options_vinyl disk2","monitor_windowed","monitor_fullscreen","master vol2","CR White 1024","logo_sandbox strategies2","logo_arcus key3","logo_freesound","checkmark_active2","checkmark_inactive","cursor xp_hover","menu vignette1"]:
			var image = load("res://.godot/imported/"+file).get_image()
			if image.is_compressed(): image.decompress()
			image.save_png(args[1]+"/"+file.get_slice(".png-",0)+".png")
		if file.begins_with("temp gunshot_") or file.begins_with("health counter beep2.wav-"):
			var sample = load("res://.godot/imported/" + file)
			sample.save_to_wav(args[1] + "/" + file.get_slice(".wav-", 0) + ".wav")
		if not file.ends_with(".scn"): continue
		var id = file.get_slice(".glb-", 0)
		if not id in ids: continue
		var model = load("res://.godot/imported/" + file).instantiate()
		var out = FileAccess.open(args[1] + "/" + ids[id] + ".mesh", FileAccess.WRITE)
		var nodes = FileAccess.open(args[1] + "/" + ids[id] + ".names", FileAccess.WRITE)
		var maps = FileAccess.open(args[1] + "/" + ids[id] + ".maps", FileAccess.WRITE)
		var pivots = FileAccess.open(args[1] + "/" + ids[id] + ".pivot", FileAccess.WRITE)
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
				var albedo = mat.albedo_texture if mat is StandardMaterial3D else null
				maps.store_line(albedo.resource_path.get_file() if albedo else "-")
				if ids[id] in ["smoker","rescue"] and node.skin and a[Mesh.ARRAY_BONES]:
					var f = FileAccess.open(args[1]+"/"+ids[id]+str(nodes.get_position())+".skin",FileAccess.WRITE)
					var skin = node.skin
					print(ids[id], " ", nodes.get_position(), " ", node.name, " ", skin.get_bind_count())
					f.store_32(skin.get_bind_count())
					for j in skin.get_bind_count():
						f.store_pascal_string(skin.get_bind_name(j))
						var bind = skin.get_bind_pose(j)
						f.store_buffer(PackedVector3Array([bind.origin,bind.basis.x,bind.basis.y,bind.basis.z]).to_byte_array())
					f.store_32(a[Mesh.ARRAY_VERTEX].size())
					f.store_buffer(a[Mesh.ARRAY_VERTEX].to_byte_array())
					f.store_buffer(a[Mesh.ARRAY_BONES].to_byte_array())
					f.store_buffer(a[Mesh.ARRAY_WEIGHTS].to_byte_array())
					f.close()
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
				pivots.store_buffer(PackedVector3Array([xf.origin,xf.basis.x,xf.basis.y,xf.basis.z]).to_byte_array())
				out.store_32(vertices.size())
				out.store_32(indices.size())
				out.store_buffer(vertices.to_byte_array())
				out.store_buffer(normals.to_byte_array())
				out.store_buffer(uv.to_byte_array())
				out.store_buffer(indices.to_byte_array())
				count += indices.size()/3
		out.close()
		nodes.close()
		maps.close()
		pivots.close()
		print(id, ": ", count, " triangles")
		model.free()
	quit(0)
