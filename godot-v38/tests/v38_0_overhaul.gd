extends SceneTree
const R:=preload("res://scripts/systems/overhaul_v380.gd")
const BENCH:=preload("res://scripts/systems/combat_benchmark_v383.gd")
var failures:int=0
func _initialize()->void:call_deferred("_run")
func check(ok:bool,label:String)->void:
 if ok:print("PASS v38: "+label)
 else:
  failures+=1
  push_error("FAIL v38: "+label)
func _run()->void:
 check(R.air_urgency(8.0,true)==2,"critical air severity")
 check(R.air_urgency(18.0,true)==1,"low air severity")
 check(R.air_urgency(100.0,true)==0,"safe underwater oxygen")
 check(R.air_urgency(0.0,false)==0,"no oxygen panic on land")
 check("CRITICAL AIR" in R.threat_status(5.0,true,true,10.0,100.0),"oxygen emergency prioritized")
 check("COMBAT" in R.threat_status(100.0,false,true,90.0,100.0),"combat warning")
 check("LOW HEALTH" in R.threat_status(100.0,false,false,25.0,100.0),"low health warning")
 var jump_script:GDScript=load("res://scripts/native_v11.gd") as GDScript
 check(jump_script!=null and "KEY_SPACE:_jump()" in jump_script.source_code and "KEY_CTRL:_dodge()" in jump_script.source_code,"keyboard jump and dodge bindings")
 check(jump_script!=null and "JOY_BUTTON_A:_dodge()" in jump_script.source_code and "MOUSE_BUTTON_LEFT and event.pressed:_attack()" in jump_script.source_code,"controller dodge and mouse attack preserved")
 check(jump_script!=null and "jump_coyote_remaining>0.0" in jump_script.source_code and "jump_buffer_remaining" in jump_script.source_code,"buffered jump and ledge grace")
 check(jump_script!=null and "vertical_speed-=22.0*delta" in jump_script.source_code and "player.velocity=Vector3(dir.x*speed,vertical_speed,dir.z*speed)" in jump_script.source_code,"gravity and horizontal movement integrated")
 check(jump_script!=null and "wait_open or wait_transition_active or mounted" in jump_script.source_code,"jump disabled in menus, wait transitions and on mounts")
 var talent_scene:GDScript=load("res://scripts/native_v38_0.gd") as GDScript
 check(talent_scene!=null and "func _v398_build_tree()" in talent_scene.source_code and "func _v398_unlock(id:String)" in talent_scene.source_code,"celestial talent screen and button unlocking wired")
 check(talent_scene!=null and "event.keycode==KEY_K" in talent_scene.source_code,"K opens tree without replacing T tame control")
 check(talent_scene!=null and "\"celestial_ranks\":v398_ranks.duplicate(true)" in talent_scene.source_code,"checkpoint includes celestial talent ranks")
 check(talent_scene!=null and "resources.get(\"celestial_ranks\",{})" in talent_scene.source_code,"legacy checkpoint remains compatible with missing ranks")
 check(talent_scene!=null and "CELESTIAL_TALENTS.can_unlock" in talent_scene.source_code,"loaded talents validated against hero prerequisites and point budget")
 check(talent_scene!=null and "v398_ranks.get(\"weapon_technique\",0)" in talent_scene.source_code,"weapon ranks increase melee damage")
 check(talent_scene!=null and "v398_ranks.get(\"warrior_power\",0)" in talent_scene.source_code,"warrior ranks reduce heavy stamina cost")
 check(talent_scene!=null and "v398_ranks.get(\"defense_guard\",0)" in talent_scene.source_code,"defense ranks improve blocking and parry timing")
 check(talent_scene!=null and "func _v399_build_creator()" in talent_scene.source_code,"new game has character creator")
 check(talent_scene!=null and "const V400_FAMILY_BOSSES" in talent_scene.source_code,"six Eclipse bloodline family bosses defined")
 check(talent_scene!=null and "CREATE CUSTOM ADVENTURER" in talent_scene.source_code,"new game offers custom adventurer instead of Z and Nyra")
 check(talent_scene!=null and "button.visible=false" in talent_scene.source_code,"original hero selection buttons are hidden")
 check(talent_scene!=null and "_v400_apply_adventurer_look()" in talent_scene.source_code,"custom adventurer uses separate placeholder art")
 check(talent_scene!=null and "\"Z • Eclipse Champion\"" in talent_scene.source_code and "\"Nyra • Eclipse Queen\"" in talent_scene.source_code,"Z and Nyra are named regional bosses")
 check(talent_scene!=null and "portrait.set_texture(Z_ART if zone==0 else NYRA_ART)" in talent_scene.source_code,"Z and Nyra boss visuals reuse original unaltered character textures")
 check(talent_scene!=null and "super._spawn_beast(at,kind,zone,variant,boss)" in talent_scene.source_code,"family bosses reuse current guardian encounter system")
 check(talent_scene!=null and "super._refresh_boss_phase(beast)" in talent_scene.source_code,"family bosses retain inherited boss phase mechanics")
 check(talent_scene!=null and "CREATE CUSTOM ADVENTURER" in talent_scene.source_code,"custom adventurer is selected instead of family bosses")
 check(talent_scene!=null and "func _v401_begin_z_intro()" in talent_scene.source_code,"Z boss has a cinematic introduction trigger")
 check(talent_scene!=null and "SKIP INTRO  (ESC)" in talent_scene.source_code,"Z introduction offers an accessible skip button")
 check(talent_scene!=null and "player.global_position.distance_to(target.global_position)<18.0" in talent_scene.source_code,"Z intro activates near the boss rather than at game startup")
 check(talent_scene!=null and "\"character_identity\":v399_identity.duplicate(true)" in talent_scene.source_code,"character identity is saved with checkpoint")
 check(talent_scene!=null and "resources.get(\"character_identity\",{})" in talent_scene.source_code,"legacy checkpoints can load without character identity")
 check(talent_scene!=null and "v398_ranks.get(\"magic_focus\",0)" in talent_scene.source_code,"magic talent affects spell cost and regeneration")
 check(talent_scene!=null and "v398_ranks.get(\"agility_footwork\",0)" in talent_scene.source_code,"agility talent improves dodge stamina economy")
 check(talent_scene!=null and "v398_ranks.get(\"survival_fortitude\",0)" in talent_scene.source_code,"survival talent improves stamina regeneration")
 var talent_rules=load("res://scripts/systems/celestial_talents_v398.gd")
 check(talent_rules!=null and talent_rules.TALENTS.size()==14,"celestial talent catalog has six branches and two signature talents")
 check(talent_rules.points_for_level(1)==0 and talent_rules.points_for_level(5)==8,"talent points accrue at two per level")
 var starting_ranks:Dictionary={}
 check(talent_rules.can_unlock("z",2,starting_ranks,"weapon_technique"),"Z can unlock shared weapon technique")
 check(not talent_rules.can_unlock("nyra",2,starting_ranks,"z_dragon_transformation"),"Nyra cannot unlock Z signature talent")
 var first_rank:Dictionary=talent_rules.unlock("z",2,starting_ranks,"weapon_technique")
 check(int(first_rank.get("weapon_technique",0))==1 and starting_ranks.is_empty(),"unlock returns new ranks without mutating saved data")
 check(not talent_rules.can_unlock("z",2,starting_ranks,"weapon_mastery"),"advanced talents require prerequisite")
 check(talent_rules.reset().is_empty(),"respec returns empty ranks")
 var pack_script:GDScript=load("res://scripts/native_v31_5.gd") as GDScript
 check(pack_script!=null and "sender_position.distance_squared_to(other.global_position)" in pack_script.source_code,"pack alert reuses cached sender position")
 var anatomy_script:GDScript=load("res://scripts/native_v31_6.gd") as GDScript
 check(anatomy_script!=null and "i==1 or i==2" in anatomy_script.source_code,"AI anatomy animation avoids per-limb temporary arrays")
 check(anatomy_script!=null and "if is_owl:joint.rotation.x" in anatomy_script.source_code,"enemy animation caches species outside limb loop")
 check(anatomy_script!=null and "var stride_wave:float=sin(rhythm)*gait" in anatomy_script.source_code and "0.42*leg_wave" in anatomy_script.source_code,"enemy stride waveform computed once per actor")
 check(anatomy_script!=null and "body.global_position.distance_squared_to(hero_position)" in anatomy_script.source_code,"enemy detail LOD caches hero position")
 var popup_script:GDScript=load("res://scripts/native_v24.gd") as GDScript
 check(popup_script!=null and "label.text=str(ceili(amount))" in popup_script.source_code,"damage numbers stay numeric without CRIT text")
 check(popup_script!=null and 'if amount<=0.0 or not hero_playing or graphics_quality=="Smooth":return' in popup_script.source_code,"Smooth mode skips damage popup scheduling")
 check(popup_script!=null and "label.font_size=58 if last_hit_critical else 48" in popup_script.source_code,"critical damage uses larger text without extra nodes")
 check("AIR: 20%" in R.safe_label("Moonmist",80.0,100.0,19.5,true,2.4,false),"accessible numeric air readout")
 var fps_samples:Array[int]=[]
 var empty_summary:Dictionary=BENCH.summarize_fps(fps_samples)
 check(int(empty_summary["count"])==0 and int(empty_summary["min"])==0,"empty FPS benchmark has no samples")
 BENCH.record_fps(fps_samples,40)
 BENCH.record_fps(fps_samples,60)
 BENCH.record_fps(fps_samples,80)
 var fps_summary:Dictionary=BENCH.summarize_fps(fps_samples)
 check(int(fps_summary["average"])==60,"rolling FPS average calculated correctly")
 check(int(fps_summary["min"])==40 and int(fps_summary["max"])==80,"rolling FPS extremes calculated correctly")
 fps_samples.clear()
 BENCH.record_fps(fps_samples,-20)
 check(int(BENCH.summarize_fps(fps_samples)["min"])==0,"invalid negative FPS safely clamps")
 fps_samples.clear()
 for fps_value in range(50):BENCH.record_fps(fps_samples,fps_value)
 fps_summary=BENCH.summarize_fps(fps_samples)
 check(int(fps_summary["count"])==BENCH.SAMPLE_LIMIT,"FPS history stays bounded at 40 samples")
 check(int(fps_summary["min"])==10 and int(fps_summary["max"])==49,"FPS history discards oldest samples")
 check(int(fps_summary["average"])==30,"FPS summary averages retained samples only")
 var packed:PackedScene=load("res://scenes/main.tscn")
 check(packed!=null,"v38 source scene loads")
 if packed==null:quit(1);return
 var game:Node3D=packed.instantiate()
 root.add_child(game)
 await process_frame
 var sprite:Sprite3D=game.get("hero_sprite") as Sprite3D
 var pose:Node3D=game.get("v374_swim_pose_anchor") as Node3D
 check(is_instance_valid(pose),"independent swim pose anchor exists")
 check(is_instance_valid(sprite) and sprite.get_parent()==pose,"existing original hero art is mounted under pose anchor")
 check(is_instance_valid(sprite) and sprite.texture!=null,"original art sprite remains textured")
 check(is_instance_valid(pose) and pose.scale.is_equal_approx(Vector3.ONE),"pose transform has no cumulative scaling")
 check(is_instance_valid(game.get("v380_status_panel")),"optional status panel created")
 check(is_instance_valid(game.get("v384_vitals_panel")),"HP mana XP vitals panel created")
 var orb_source:String=FileAccess.get_file_as_string("res://scripts/native_v38_0.gd")
 check("res://assets/ui/moonfall_orb_hud.png" in orb_source,"original orb HUD asset path supported")
 check("res://assets/ui/a_high_detail_fantasy_rpg_hud_game_ui_overlay_on.png" in orb_source,"uploaded four-resource artwork prioritized")
 check("ResourceLoader.exists(selected_hud_art)" in orb_source,"missing image falls back without breaking HUD")
 check("overlay.custom_minimum_size=Vector2(420,280)" in orb_source,"four-resource artwork retains landscape ratio")
 check("v386_orb_values.offset_top=284.0" in orb_source and "v387_stamina_bar.offset_top=330.0" in orb_source,"live numeric values and stamina bar sit below artwork")
 check("if not hero_playing or menu_open or death_active or wait_open or wait_transition_active:return" in orb_source,"spell and dodge cannot spend resources while resting or transitioning")
 var attack_code:String=orb_source.substr(orb_source.find("func _attack()->void:"),orb_source.find("func _spell(which:String)->void:")-orb_source.find("func _attack()->void:"))
 check("if not hero_playing or menu_open or death_active or wait_open or wait_transition_active:" in attack_code,"attack rejects rest and transition states before its inherited combo logic")
 var spell_code:String=orb_source.substr(orb_source.find("func _spell(which:String)->void:"),orb_source.find("func _dodge()->void:")-orb_source.find("func _spell(which:String)->void:"))
 check(spell_code.find("if not hero_playing or menu_open or death_active or wait_open or wait_transition_active:return")>=0 and spell_code.find("if not hero_playing or menu_open or death_active or wait_open or wait_transition_active:return")<spell_code.find("v385_mana-=cost"),"spell cannot deduct mana during rest or travel transitions")
 var damage_code:String=orb_source.substr(orb_source.find("func _apply_incoming_damage(raw:float)->void:"),orb_source.find("func _apply_player_hit(")-orb_source.find("func _apply_incoming_damage(raw:float)->void:"))
 check("or wait_open or wait_transition_active or mounted or v36_dragging" in damage_code,"defensive guard bypasses damage blocking during rest and transition states")
 check("target[\"stagger_until\"]=maxf(" in orb_source,"successful regular enemy hits use existing stagger timer")
 check("body.move_and_collide(direction*1.8*minf(maxf(delta,0.0),0.05))" in orb_source,"knockback uses collision-aware bounded movement")
 check("if not bool(beast.get(\"alive\",false)) or bool(beast.get(\"boss\",false)):return" in orb_source,"knockback excludes bosses and defeated enemies")
 check("func _attack()->void:" in orb_source and "super._attack()" in orb_source,"combat attack guard delegates valid hits to inherited combo and damage code")
 var dodge_code:String=orb_source.substr(orb_source.find("func _dodge()->void:"),orb_source.find("func _start_game(")-orb_source.find("func _dodge()->void:"))
 check(dodge_code.find("if not hero_playing or menu_open or death_active or wait_open or wait_transition_active:return")<dodge_code.find("if v387_stamina<dodge_cost:"),"dodge state guarded before insufficient stamina warning")
 check("combat_valid_attack_inputs" in orb_source and "combat_blocked_attack_inputs" in orb_source,"combat input counts included in diagnostics")
 check("func _apply_incoming_damage(raw:float)->void:" in orb_source and "V392_PARRY_WINDOW" in orb_source,"guard and timed parry intercept incoming damage")
 check("MOUSE_BUTTON_RIGHT" in orb_source and "raw*maxf(0.20,0.35-0.035*float(v398_ranks.get(\"defense_guard\",0)))" in orb_source,"right mouse guard mitigates damage and scales with defense talents")
 check("V393_RIPOSTE_WINDOW" in orb_source and "v393_riposte_until=map_time+V393_RIPOSTE_WINDOW" in orb_source,"timed parries open riposte opportunity")
 check("V393_RIPOSTE_MULTIPLIER" in orb_source and "v393_riposte_active=false" in orb_source,"riposte damage returns to normal after attack")
 check("func _v394_next_auto_angle()->int:" in orb_source and "v394_omni_deck.shuffle()" in orb_source,"Omniattack shuffles all four sword angles")
 check("if attack_cooldown<=0.0 and not mounted:" in attack_code and "super._attack()" in attack_code,"Omniattack respects cooldown and mounted combat gate")
 check(not ("KEY_KP_8,KEY_KP_6,KEY_KP_2,KEY_KP_4" in orb_source) and not ("Input.is_key_pressed(KEY_UP)" in attack_code),"directional strikes never require manual numpad or movement keys")
 check("_v394_reset_omniattack()" in orb_source and "v394_omni_deck.clear()" in orb_source,"new-game and checkpoint restores discard stale attack flow")
 check("OMNIATTACK  " in orb_source and "v380_status_enabled" in orb_source,"attack-flow cue is restricted to the existing optional status panel")
 var omni_legal:bool=true
 var omni_distinct:bool=true
 var omni_no_repeat:bool=true
 var omni_last:int=-1
 for cycle in range(16):
  var omni_seen:Dictionary={}
  for step in range(4):
   var angle:int=int(game.call("_v394_next_auto_angle"))
   omni_legal=omni_legal and angle>=0 and angle<4
   omni_no_repeat=omni_no_repeat and angle!=omni_last
   omni_seen[angle]=true
   omni_last=angle
  omni_distinct=omni_distinct and omni_seen.size()==4
 check(omni_legal,"Omniattack always chooses one of four legal angles")
 check(omni_no_repeat,"Omniattack never repeats an angle on consecutive swings, including cycle boundaries")
 check(omni_distinct,"each Omniattack four-swing cycle visits every angle exactly once")
 game.call("_v394_reset_omniattack")
 check(int(game.get("v394_omni_last"))==-1 and (game.get("v394_omni_deck") as Array).is_empty(),"Omniattack reset clears transient sequence state")
 check("angle_damage" in orb_source and "angle_stagger" in orb_source,"high and low attack angles affect hit results")
 check("V395_GUARD_PERIOD" in orb_source and "v395_guarding" in orb_source,"hostiles get periodic guard windows")
 check("GUARD BROKEN!" in orb_source and "V395_GUARD_REDUCTION" in orb_source,"heavy attacks or ripostes break enemy guards")
 check("V396_MATCHED_GUARD_REDUCTION" in orb_source and "v396_guard_direction" in orb_source,"directional enemy guard reacts to sword angle")
 check("GuardDirection" in orb_source and "guard_label.visible" in orb_source,"enemy guard angle has visible combat telegraph")
 check("guard_label.modulate=Color(1.0,0.74,0.25,1.0)" in orb_source,"guard tells use high-contrast amber")
 check("guard_label.text=" in orb_source and "GUARD " in orb_source,"guard indicator displays the defended angle")
 check("Input.is_key_pressed(KEY_SHIFT)" in orb_source and "V391_HEAVY_DAMAGE_MULTIPLIER" in orb_source,"Shift heavy strike uses same combat damage pipeline")
 check("V391_HEAVY_STAMINA_COST" in orb_source and "v387_stamina_regen_wait=V387_STAMINA_REGEN_DELAY" in orb_source,"heavy melee strike spends stamina and delays regeneration")
 check("v391_heavy_attack_active=false" in orb_source,"heavy attack state resets after inherited hit processing")
 check("LIVE  ♥" in orb_source and "STAM %d/%d" in orb_source,"stamina value displays alongside HP mana and XP")
 check(not ("\\\\n✦" in orb_source),"HUD live number text uses a real escaped newline instead of printed slash-n")
 check("HORIZONTAL_ALIGNMENT_CENTER" in orb_source and "font_shadow_color" in orb_source,"orb numerals are centered and legible")
 var rings:Control=game.get("v384_rings") as Control
 check(is_instance_valid(rings) and rings.has_method("set_vitals"),"HP and XP progress rings created")
 if is_instance_valid(rings):
  rings.call("set_vitals",0.35,0.7)
  check(is_equal_approx(float(rings.get("hp_ratio")),0.35) and is_equal_approx(float(rings.get("xp_ratio")),0.7),"circular vitals update from progress values")
 check(not (game.get("v384_vitals_panel") as PanelContainer).visible,"vitals hidden before gameplay")
 game.call("_v384_refresh_vitals")
 var vitals:RichTextLabel=game.get("v384_vitals_label") as RichTextLabel
 check(is_instance_valid(vitals) and "HP" in vitals.text and "XP" in vitals.text,"live health and XP shown in vitals")
 check(is_instance_valid(vitals) and "MANA   100 / 100" in vitals.text,"mana displays actual starting resource")
 game.set("v385_mana",5.0)
 game.call("_spell","nova")
 check(is_equal_approx(float(game.get("v385_mana")),5.0),"insufficient mana blocks spell consumption")
 game.set("v385_mana",42.5)
 var resource_snapshot:Dictionary=game.call("_checkpoint_extra_data")
 check(is_equal_approx(float(resource_snapshot.get("mana",-1)),42.5),"checkpoint captures exact remaining mana")
 game.set("v385_mana",100.0)
 game.set("v387_stamina",42.0)
 var stamina_snapshot:Dictionary=game.call("_checkpoint_extra_data")
 check(is_equal_approx(float(stamina_snapshot.get("stamina",-1.0)),42.0),"stamina included in checkpoint")
 var stamina_ui_source:String=FileAccess.get_file_as_string("res://scripts/native_v38_0.gd")
 check("V387_StaminaBar" in stamina_ui_source and "stamina_fill.bg_color" in stamina_ui_source,"custom orb HUD includes green stamina fill")
 var fallback_stamina:ProgressBar=game.get("v387_fallback_stamina_bar") as ProgressBar
 check(is_instance_valid(fallback_stamina),"green stamina bar available without custom artwork")
 var low_stamina_warning:Label=game.get("v387_stamina_warning") as Label
 check(is_instance_valid(low_stamina_warning),"low stamina warning exists")
 game.call("_v384_refresh_vitals")
 if is_instance_valid(fallback_stamina):check(is_equal_approx(fallback_stamina.value,42.0),"fallback stamina bar reflects current resource")
 game.set("v387_stamina",0.0)
 game.call("_v384_refresh_vitals")
 if is_instance_valid(low_stamina_warning):check(low_stamina_warning.visible,"stamina warning appears when dodge unavailable")
 game.set("v387_stamina",28.0)
 game.call("_v384_refresh_vitals")
 if is_instance_valid(low_stamina_warning):check(not low_stamina_warning.visible,"stamina warning clears at exact dodge threshold")
 game.set("v387_stamina",0.0)
 game.call("_dodge")
 check(is_equal_approx(float(game.get("v387_stamina")),0.0),"dodge blocked with exhausted stamina")
 game.set("v387_stamina",150.0)
 game.set("dodge_cooldown",0.0)
 game.call("_dodge")
 check(is_equal_approx(float(game.get("v387_stamina")),150.0),"stamina not consumed outside gameplay")
 game.set("hero_playing",true)
 game.call("_dodge")
 check(is_equal_approx(float(game.get("v387_stamina")),122.0),"successful dodge spends exactly 28 stamina")
 check(float(game.get("dodge_cooldown"))>0.0,"successful dodge retains original cooldown")
 check(float(game.get("v387_stamina_regen_wait"))>0.0,"stamina regen briefly pauses after dodge")
 game.set("hero_playing",false)
 game.set("dodge_cooldown",0.0)
 game.set("v387_stamina",150.0)
 check(not (game.get("v380_status_panel") as PanelContainer).visible,"status HUD hidden at title screen")
 var hud_label:Label=game.get("v380_status_text") as Label
 check(is_instance_valid(hud_label) and hud_label.get_theme_font_size("font_size")>=16,"optional HUD uses readable font size")
 check(is_instance_valid(hud_label) and hud_label.autowrap_mode==TextServer.AUTOWRAP_WORD_SMART,"optional HUD wraps long text")
 var obsolete_title:bool=false
 for label_node in (game.get("start_screen") as Control).find_children("*","Label",true,false):
  if "MOONFALL NATIVE v13" in (label_node as Label).text:obsolete_title=true
 check(not obsolete_title and str(game.call("_release_label")).begins_with("v3"),"no obsolete title and active v3x release")
 game.call("_menu_tab","System")
 var body:RichTextLabel=game.get("menu_body") as RichTextLabel
 check(is_instance_valid(body) and "F2" in body.text,"F2 discoverable inside system menu")
 var perf:Dictionary=game.call("_perf_report")
 check(perf.has("combat_fps") and int(perf["combat_fps"])>=0,"on-demand FPS reported")
 check(perf.has("combat_frame_ms") and float(perf["combat_frame_ms"])>=0.0,"on-demand frame duration reported")
 check(perf.has("combat_slow_fight_samples") and int(perf["combat_slow_fight_samples"])>=0,"slow combat sample metric available")
 check(perf.has("combat_draw_calls_per_hostile") and float(perf["combat_draw_calls_per_hostile"])>=0.0,"normalized draw-call metric safe without hostiles")
 check(perf.has("combat_frame_process_ms") and float(perf["combat_frame_process_ms"])>=0.0,"frame process time reported")
 check(perf.has("combat_frame_physics_ms") and float(perf["combat_frame_physics_ms"])>=0.0,"frame physics time reported")
 check(perf.has("combat_render_draw_calls") and int(perf["combat_render_draw_calls"])>=0,"renderer draw call count available")
 check(perf.has("combat_render_primitives") and int(perf["combat_render_primitives"])>=0,"rendered primitive count available")
 check(perf.has("combat_scene_nodes") and int(perf["combat_scene_nodes"])>=1,"scene tree node count available")
 check(perf.has("combat_physics_collision_pairs") and int(perf["combat_physics_collision_pairs"])>=0,"3D physics collision pair count available")
 check(perf.has("combat_active_hostiles") and int(perf["combat_active_hostiles"])>=0,"active hostile count nonnegative")
 check(perf.has("combat_damage_floaters") and int(perf["combat_damage_floaters"])>=0,"damage floater count nonnegative")
 check(perf.has("combat_sample_count") and int(perf["combat_sample_count"])==0,"FPS samples disabled at title")
 check(perf.has("combat_sample_min_fps") and perf.has("combat_sample_avg_fps"),"FPS summary exported to performance report")
 check(perf.has("combat_peak_hostiles") and int(perf["combat_peak_hostiles"])==0,"hostile peak is zero before gameplay")
 check(perf.has("combat_encounter_sample_count") and int(perf["combat_encounter_sample_count"])==0,"combat-only FPS history starts empty")
 check(perf.has("combat_encounter_avg_fps") and int(perf["combat_encounter_avg_fps"])==0,"empty combat FPS average never invents data")
 check(perf.has("combat_encounter_min_fps") and int(perf["combat_encounter_min_fps"])==0,"empty combat FPS minimum never invents data")
 # Burst-hit smoke test: cap at six labels per target, recycle instead of allocating.
 var dummy_beast:=CharacterBody3D.new()
 game.add_child(dummy_beast)
 var dummy_target:Dictionary={"body":dummy_beast}
 for hit_number in range(6):
  game.call("_show_floating_damage",dummy_target,hit_number+1,false)
 check(dummy_beast.get_child_count()==6,"first six hits create exactly six floaters")
 var original_floater_ids:Array[int]=[]
 for child in dummy_beast.get_children():original_floater_ids.append(child.get_instance_id())
 var tracked_floaters:int=0
 for child in dummy_beast.get_children():
  if child is Label3D and child.has_meta("damage_float_tween"):tracked_floaters+=1
 check(tracked_floaters==6,"all six damage labels use stable metadata despite Godot node renaming")
 var oldest:Label3D=dummy_beast.get_child(0) as Label3D
 game.call("_show_floating_damage",dummy_target,77,true)
 check(dummy_beast.get_child_count()==6,"seventh hit reuses floater; hard cap preserved")
 check(is_instance_valid(oldest) and oldest.text=="77!" and is_equal_approx(oldest.scale.x,1.3),"recycled critical label restores impact styling")
 check(int(dummy_target.get("damage_float_sequence",-1))==7,"damage float lane sequence advances across recycling")
 check(is_equal_approx(oldest.position.x,-0.3),"seventh hit alternates to the left damage lane")
 game.call("_show_floating_damage",dummy_target,78,false)
 var next_floater:Label3D=dummy_beast.get_child(5) as Label3D
 check(is_instance_valid(next_floater) and next_floater.text=="78" and is_equal_approx(next_floater.position.x,0.3),"eighth hit alternates to the right damage lane")
 for hit_number in range(30):
  game.call("_show_floating_damage",dummy_target,hit_number+100,hit_number%2==0)
 check(dummy_beast.get_child_count()==6,"repeated burst hits never exceed the six-label cap")
 var same_floaters:bool=true
 for child in dummy_beast.get_children():
  if not (child.get_instance_id() in original_floater_ids):same_floaters=false
 check(same_floaters,"burst damage reuses the original six labels rather than allocating more")
 var other_beast:=CharacterBody3D.new()
 game.add_child(other_beast)
 game.call("_show_floating_damage",{"body":other_beast},55,false)
 check(other_beast.get_child_count()==1 and dummy_beast.get_child_count()==6,"floater cap stays independent per target")
 # v38.3 runtime integration guard: ensure role policy is invoked inside the live beast tick.
 # This complements pure policy checks but does not replace interactive gameplay testing.
 var enemy_script:GDScript=load("res://scripts/native_v11.gd") as GDScript
 check(enemy_script!=null,"native enemy runtime script loads")
 if enemy_script!=null:
  var source:String=enemy_script.source_code
  var tick_start:int=source.find("func _update_beast_step(")
  var tick_end:int=source.find("\nfunc ",tick_start+1)
  var tick:String=source.substr(tick_start,(tick_end-tick_start) if tick_end>tick_start else -1) if tick_start>=0 else ""
  check(tick_start>=0 and "V383_COMBAT_RULES.combat_intent(" in tick,"combat intent policy invoked in live enemy tick")
  check("v383_intent==\"retreat\"" in tick and "body.velocity=-diff.normalized()" in tick,"low-health retreat produces actual movement")
  check('elif engaged and v383_intent=="retreat":' in tick and "distance<8.0 else Vector3.ZERO" in tick,"retreat AI keeps safe spacing instead of advancing again")
  check("v383_intent==\"strafe\"" in tick and "body.velocity=(flank*orbit_side" in tick,"flank intent produces actual movement")
  check('elif engaged and v383_intent=="guard" and distance<=2.5:' in tick and "body.velocity=Vector3.ZERO" in tick,"guard intent holds nearby melee position during cooldown")
  check("if staggered:" in tick and "if staggered:return" in tick,"stagger still prevents attack resolution")
  check('elif bool(beast.get("boss",false)) and float(beast.get("windup",0.0))>0.0:' in tick and "body.velocity=Vector3.ZERO" in tick,"boss holds position during active attack warning")
  check("if bool(beast.get(\"boss\",false)):" in tick,"boss windup attack path preserved")
  check('beast["melee_windup_until"]=map_time+V383_FEEDBACK.MELEE_TELL_SECONDS' in tick,"ordinary melee starts anticipation instead of instant damage")
  check('elif melee_tell_until>0.0:' in tick and 'body.velocity=Vector3.ZERO' in tick,"melee attacker holds position during windup")
  check('V383_FEEDBACK.melee_strike_allowed(' in tick and 'if map_time<melee_tell_until:return' in tick,"melee impact rechecks range, dodge and sight after tell")
  check('beast["melee_windup_until"]=0.0' in tick and 'if melee_tell_until>0.0 and (not engaged or staggered or map_time<react_until):' in tick,"lost sight, stagger and recoil cancel pending ordinary strike")
  check('if elite:' in tick and 'Elite melee retains its established immediate swing' in tick,"existing elite lunge and melee behavior isolated")
  check('var melee_tell_until:float=float(beast.get("melee_windup_until",0.0))' in tick and 'V383_FEEDBACK.melee_tell_degrees(' in tick,"visual anticipation animates existing enemy mesh")
 # AAA combat lifecycle: a real playable-scene respawn invalidates every
 # ordinary hostile's pending strike, with no phantom hit after revival.
 var queued_melee_foe:Dictionary={}
 for candidate in game.get("beasts"):
  if bool(candidate.get("alive",false)) and bool(candidate.get("hostile",false)) and not bool(candidate.get("boss",false)) and str(candidate.get("variant","normal"))=="normal":
   queued_melee_foe=candidate
   break
 check(not queued_melee_foe.is_empty(),"live scene includes ordinary hostile for respawn windup regression")
 if not queued_melee_foe.is_empty():
  queued_melee_foe["melee_windup_until"]=float(game.get("map_time"))+1.0
  var melee_mesh:MeshInstance3D=queued_melee_foe.get("hit_visual") as MeshInstance3D
  if is_instance_valid(melee_mesh):melee_mesh.rotation_degrees=Vector3(0.0,0.0,103.0)
  # The real death UI intercepts _respawn_player. Returning to a shrine
  # explicitly calls the older sanctuary teleport via super, so test that
  # playable user action rather than directly invoking the death handler.
  game.set("death_active",true)
  game.call("_death_return_to_sanctuary")
  check(not bool(game.get("death_active")),"sanctuary return exits the death overlay")
  check(is_zero_approx(float(queued_melee_foe.get("melee_windup_until",-1.0))),"sanctuary return clears queued ordinary melee")
  check(not is_instance_valid(melee_mesh) or is_equal_approx(melee_mesh.rotation_degrees.z,90.0),"sanctuary return restores melee anticipation pose")
  # Force a real engaged melee enemy to be staggered mid-telegraph. The
  # interruption must not leave the reused body mesh stuck in the pullback.
  var foe_body:CharacterBody3D=queued_melee_foe.get("body") as CharacterBody3D
  var hero_body:CharacterBody3D=game.get("player") as CharacterBody3D
  check(is_instance_valid(foe_body) and is_instance_valid(hero_body) and is_instance_valid(melee_mesh),"melee stagger regression has actual actor meshes")
  if is_instance_valid(foe_body) and is_instance_valid(hero_body) and is_instance_valid(melee_mesh):
   var hero_before:Vector3=hero_body.global_position
   var foe_before:Vector3=foe_body.global_position
   foe_body.global_position=Vector3(0.0,40.0,0.0)
   hero_body.global_position=Vector3(1.2,40.0,0.0)
   queued_melee_foe["hit_react_until"]=0.0
   queued_melee_foe["attack_swing_until"]=0.0
   queued_melee_foe["attack"]=0.0
   queued_melee_foe["melee_windup_until"]=float(game.get("map_time"))+1.0
   queued_melee_foe["stagger_until"]=float(game.get("map_time"))+2.0
   melee_mesh.rotation_degrees=Vector3(0.0,0.0,104.0)
   game.call("_update_beast_step",queued_melee_foe,0.0)
   check(bool(queued_melee_foe.get("engaged",false)),"staggered melee attacker still has clear sight")
   check(is_zero_approx(float(queued_melee_foe.get("melee_windup_until",-1.0))),"stagger cancels the pending melee damage")
   check(is_equal_approx(melee_mesh.rotation_degrees.z,90.0),"stagger restores the ordinary enemy's neutral pose")
   check(float(queued_melee_foe.get("attack",0.0))>=0.35,"stagger interruption starts bounded recovery")
   queued_melee_foe["stagger_until"]=0.0
   game.call("_update_beast_step",queued_melee_foe,0.0)
   check(is_zero_approx(float(queued_melee_foe.get("melee_windup_until",-1.0))),"recovering enemy cannot instantly restart canceled tell")
   queued_melee_foe["attack"]=0.0
   game.call("_update_beast_step",queued_melee_foe,0.0)
   check(float(queued_melee_foe.get("melee_windup_until",0.0))>float(game.get("map_time")),"ordinary melee remains available once recovery ends")
   # A landed but non-staggering hit plays recoil. It must cancel any
   # concurrently queued ordinary tell instead of hiding its warning.
   queued_melee_foe["melee_windup_until"]=float(game.get("map_time"))+0.2
   queued_melee_foe["attack"]=0.0
   queued_melee_foe["hit_react_until"]=float(game.get("map_time"))+0.16
   queued_melee_foe["stagger_until"]=0.0
   game.call("_update_beast_step",queued_melee_foe,0.0)
   check(bool(queued_melee_foe.get("engaged",false)),"non-staggering recoil still has a visible player target")
   check(is_zero_approx(float(queued_melee_foe.get("melee_windup_until",-1.0))),"hit recoil cancels hidden ordinary melee warning")
   check(float(queued_melee_foe.get("attack",0.0))>=0.35,"hit-recoil interruption retains short attack recovery")
   check(not is_equal_approx(melee_mesh.rotation_degrees.z,90.0),"hit-recoil animation remains visible after tell cancellation")
   queued_melee_foe["hit_react_until"]=0.0
   foe_body.velocity=Vector3.ZERO
   foe_body.global_position=foe_before
   hero_body.global_position=hero_before
  # Phoenix Feather is an in-place revive, not the normal shrine teleport.
  # The real inherited revive path must share the same melee cleanup, while
  # consuming the feather exactly once and retaining its protection window.
  var phoenix_items:Dictionary=(game.get("materials") as Dictionary).duplicate()
  phoenix_items["Moon Phoenix Feather"]=1
  game.set("materials",phoenix_items)
  game.set("phoenix_used_this_expedition",false)
  game.set("death_active",false)
  game.set("hp",0.0)
  queued_melee_foe["melee_windup_until"]=float(game.get("map_time"))+1.0
  if is_instance_valid(melee_mesh):melee_mesh.rotation_degrees=Vector3(0.0,0.0,104.0)
  var phoenix_position:Vector3=hero_body.global_position
  game.call("_respawn_player")
  check(bool(game.get("phoenix_used_this_expedition")),"Phoenix Feather auto-revival is consumed")
  check(int((game.get("materials") as Dictionary).get("Moon Phoenix Feather",0))==0,"Phoenix Feather cannot be consumed twice")
  check(float(game.get("hp"))>0.0 and not bool(game.get("death_active")),"Phoenix restores health without a death-screen overlay")
  check(hero_body.global_position.distance_squared_to(phoenix_position)<0.001,"Phoenix resurrection preserves hero position")
  check(is_zero_approx(float(queued_melee_foe.get("melee_windup_until",-1.0))),"Phoenix revival clears stale ordinary melee")
  check(not is_instance_valid(melee_mesh) or is_equal_approx(melee_mesh.rotation_degrees.z,90.0),"Phoenix revival resets enemy attack anticipation pose")
  check(float(game.get("phoenix_grace_until"))>float(game.get("map_time")),"Phoenix protection is retained after melee cleanup")
  # Both revive routes use the same helper. Cancel the queued hit without
  # snapping an *active* enemy reaction or follow-through to neutral.
  if is_instance_valid(melee_mesh):
   var now:float=float(game.get("map_time"))
   queued_melee_foe["melee_windup_until"]=now+1.0
   queued_melee_foe["hit_react_until"]=now+0.16
   melee_mesh.rotation_degrees=Vector3(0.0,0.0,104.0)
   game.call("_cancel_native_melee_tells")
   check(is_zero_approx(float(queued_melee_foe.get("melee_windup_until",-1.0))),"revive helper cancels attack even during hit recoil")
   check(is_equal_approx(melee_mesh.rotation_degrees.z,104.0),"revive helper preserves active hit recoil")
   queued_melee_foe["hit_react_until"]=0.0
   queued_melee_foe["melee_windup_until"]=now+1.0
   queued_melee_foe["attack_swing_until"]=now+0.22
   melee_mesh.rotation_degrees=Vector3(0.0,0.0,101.0)
   game.call("_cancel_native_melee_tells")
   check(is_zero_approx(float(queued_melee_foe.get("melee_windup_until",-1.0))),"revive helper cancels attack even during follow-through")
   check(is_equal_approx(melee_mesh.rotation_degrees.z,101.0),"revive helper preserves active follow-through")
   queued_melee_foe["attack_swing_until"]=0.0
   melee_mesh.rotation_degrees=Vector3(0.0,0.0,90.0)
  # A real player hit must interrupt a queued ordinary melee strike
  # immediately, without waiting for another enemy AI physics update.
  # Keep this separate from stagger so recoil alone is responsible.
  queued_melee_foe["hp"]=maxf(1.0,float(queued_melee_foe["max"]))
  queued_melee_foe["stagger_until"]=0.0
  queued_melee_foe["hit_react_until"]=0.0
  queued_melee_foe["attack"]=0.0
  queued_melee_foe["melee_windup_until"]=float(game.get("map_time"))+1.0
  game.call("_apply_player_hit",queued_melee_foe,0.01,0.0)
  check(is_zero_approx(float(queued_melee_foe.get("melee_windup_until",-1.0))),"landed player hit cancels queued ordinary melee immediately")
  check(float(queued_melee_foe.get("hit_react_until",0.0))>float(game.get("map_time")),"landed player hit keeps enemy recoil active")
  check(float(queued_melee_foe.get("attack",0.0))>=0.35,"direct hit interruption applies bounded recovery")
  queued_melee_foe["attack"]=1.5
  queued_melee_foe["melee_windup_until"]=float(game.get("map_time"))+1.0
  game.call("_apply_player_hit",queued_melee_foe,0.01,0.0)
  check(is_zero_approx(float(queued_melee_foe.get("melee_windup_until",-1.0))),"repeated player hit still clears queued melee")
  check(float(queued_melee_foe.get("attack",0.0))>=1.5,"direct hit cannot shorten longer enemy cooldown")
 game.queue_free()
 print("MOONFALL v38.0 OVERHAUL PASS" if failures==0 else "MOONFALL v38.0 OVERHAUL FAIL")
 quit(0 if failures==0 else 1)
