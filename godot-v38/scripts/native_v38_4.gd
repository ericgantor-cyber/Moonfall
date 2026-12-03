extends "res://scripts/native_v38_3.gd"
## Legacy inheritance compatibility: no realm follower is created in solo play.
var realm_follower:Node3D
var realm_follower_visual:MeshInstance3D
var realm_follower_last_ethic:String = ""
const FOLLOW_DISTANCE:float = 2.7
const FOLLOW_SPEED:float = 5.0
const FOLLOW_CATCHUP_SPEED:float = 14.0
const FOLLOW_CATCHUP_START:float = 5.0
const FOLLOW_TELEPORT_DISTANCE:float = 35.0

func _ready()->void:
 super._ready()

func _create_realm_follower()->void:
 pass

func _process(delta:float)->void:
 super._process(delta)
