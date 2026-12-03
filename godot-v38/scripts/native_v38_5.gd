extends "res://scripts/native_v38_4.gd"
## Legacy inheritance layer; companion combat removed.
const COMPANION_RANGE:float=10.0
const COMPANION_STRIKE_RANGE:float=2.8
const COMPANION_ATTACK_INTERVAL:float=1.35
const COMPANION_GUARD_RADIUS:float=5.5
const COMPANION_LEASH_RADIUS:float=12.0
const COMPANION_LOW_HEALTH:float=0.35
var realm_companion_attack_timer:float=0.0
const COMPANION_SCAN_INTERVAL:float=0.20
var companion_scan_timer:float=0.0
var companion_cached_target:Dictionary={}

func _process(delta:float)->void:
 super._process(delta)

func _companion_target_valid(_beast:Dictionary,_check_sight:bool=false)->bool:
 return false

func _companion_find_target()->Dictionary:
 return {}
