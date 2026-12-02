extends SceneTree
const CATALOG = preload("res://scripts/systems/equipment_catalog.gd")
var failures:int = 0
func check(ok:bool,label:String)->void:
 if not ok:
  failures+=1
  push_error("FAIL equipment: "+label)
 else:print("PASS equipment: "+label)
func _initialize()->void:
 call_deferred("_run")
func _run()->void:
 var items:Array[Dictionary]=CATALOG.generate_catalog()
 check(items.size()==294,"six tiers of 49 unique items")
 var ids:Dictionary={}
 for item in items:
  check(not ids.has(item["id"]),"unique id "+str(item["id"]))
  ids[item["id"]]=true
  check(int(item["power"])>0,"positive power")
  check(int(item["upgrade_cap"])<=5,"bounded upgrade cap")
 var sword:Dictionary=CATALOG.get_item("moonsteel_sword")
 var greatsword:Dictionary=CATALOG.get_item("moonsteel_greatsword")
 var daggers:Dictionary=CATALOG.get_item("moonsteel_daggers")
 check(int(greatsword["power"])>int(sword["power"]) and int(sword["power"])>int(daggers["power"]),"weapon class tradeoffs")
 check(int(CATALOG.get_item("moonsteel_sentinel_chest")["power"])>int(CATALOG.get_item("moonsteel_sentinel_gloves")["power"]),"chest armor heavier than gloves")
 check(CATALOG.weapon_damage_multiplier(CATALOG.get_item("dawnfire_greatsword"))<=1.5,"gear damage bonus bounded")
 check(CATALOG.WEAPONS.size()==14,"14 weapon families")
 check(CATALOG.ARMOR_SLOTS.size()==5,"five armor slots")
 check(CATALOG.get_item("moonsteel_sword").get("family")=="Sword","lookup works")
 check(CATALOG.loot_for_level(18,-7).get("tier")==3,"loot tier clamps and handles negative seed")
 check(CATALOG.weapon_damage_multiplier(CATALOG.get_item("moonsteel_sword"))>1.0,"weapon scaling")
 check(CATALOG.armor_bonus(CATALOG.get_item("ironbark_sentinel_chest"))>0,"armor stat")
 check(CATALOG.SHIELDS.size()==4,"four shield families including legacy shield")
 for material in CATALOG.MATERIAL_TIERS:
  var prefix:String=material.to_lower()+"_"
  var buckler:Dictionary=CATALOG.get_item(prefix+"buckler")
  var kite:Dictionary=CATALOG.get_item(prefix+"kite_shield")
  var tower:Dictionary=CATALOG.get_item(prefix+"tower_shield")
  check(CATALOG.shield_rating(tower)>CATALOG.shield_rating(kite) and CATALOG.shield_rating(kite)>CATALOG.shield_rating(buckler),"shield family tradeoffs")
  check(CATALOG.shield_rating(CATALOG.get_item(prefix+"shield"))>0,"legacy shield preserved")
 check(CATALOG.shield_rating(CATALOG.get_item("moonsteel_tome"))==0,"nonshield offhand excluded")
 check(CATALOG.shield_rating({"category":"offhand","family":"Tower Shield","id":"missing","power":999})==0,"invalid shield rejected")
 print("EQUIPMENT CATALOG "+("PASS" if failures==0 else "FAIL"))
 quit(0 if failures==0 else 1)
