#pragma once
// Additive dragon encounter rules. Stable IDs do not replace legacy elemental dragons.
// No actor spawning, asset generation, or persistent save mutation occurs here.
#include <cmath>

namespace MoonfallDragons {
enum class EShape { Cone, Ring, Line };
enum class EDragon { Blood, Celestial, Abyssal, Bone, Eclipse, Infernal, Moon, Time, Thornback, Prismatic, Plague, Dreamweaver, Ironhide, Thundercrest, Spectral, Ashen, Tidefang, Amber, Glacier, Runebound, Sandglass, Verdant, Obsidian, Soulfire, Mistwing, Gravefire, Aurora, Deepstone, Comet, Dreadwing, Pearl, Duskwind, Hoarfrost, Rotfang, Jade, Sunspire, Leviathan, Nightglass, Coral, Wildfire, Quartz, Gravemaw, Bramble, Skyforge, Starveil, Malachite, Count };
struct FMove {
 const char* Id;
 EShape Shape;
 float DamageScale, Windup, Reach;
};
struct FProfile {
 const char* Id; const char* Name; const char* Lair; const char* Region;
 const char* Quest; const char* Relic; const char* Material;
 int SuggestedLevel;
 FMove Breath, Flight, Signature;
};
inline constexpr FProfile Profiles[] = {
 {"dragon_blood","Blood Dragon","Crimson Ossuary","north_04","The Red Covenant","Crimson Fang","blood_dragon_scale",36,
 {"blood_breath",EShape::Cone,1.1f,1.4f,600.f},{"blood_dive",EShape::Line,1.3f,1.5f,750.f},{"blood_tide",EShape::Ring,1.55f,2.0f,500.f}},
 {"dragon_celestial","Celestial Dragon","Crown of Clouds","north_06","The Broken Firmament","Starforged Halo","celestial_scale",40,
 {"solar_breath",EShape::Cone,1.1f,1.5f,650.f},{"starfall_dive",EShape::Line,1.35f,1.6f,800.f},{"celestial_storm",EShape::Ring,1.6f,2.1f,550.f}},
 {"dragon_abyssal","Abyssal Dragon","Gravity Chasm","north_07","Beyond the Hollow","Voidheart","abyssal_scale",43,
 {"void_breath",EShape::Cone,1.15f,1.5f,650.f},{"gravity_dive",EShape::Line,1.35f,1.7f,750.f},{"collapse",EShape::Ring,1.65f,2.2f,560.f}},
 {"dragon_bone","Bone Dragon","The Unquiet Grave","north_04","Bones of the Forgotten","Ossuary Crown","bone_dragon_shard",36,
 {"bone_shards",EShape::Cone,1.05f,1.35f,550.f},{"skeletal_dive",EShape::Line,1.25f,1.5f,700.f},{"ossuary_eruption",EShape::Ring,1.5f,1.9f,480.f}},
 {"dragon_eclipse","Eclipse Dragon","The Shadow Meridian","north_09","When the Sun Dies","Eclipse Sigil","eclipse_scale",48,
 {"twilight_breath",EShape::Cone,1.15f,1.5f,650.f},{"shadow_dive",EShape::Line,1.35f,1.6f,780.f},{"eclipse_nova",EShape::Ring,1.65f,2.1f,570.f}},
 {"dragon_infernal","Infernal Dragon","Dom's Hellforge","dom_kingdom","The Hell King's Wyrm","Hellforged Heart","infernal_scale",32,
 {"hellfire_breath",EShape::Cone,1.1f,1.4f,620.f},{"magma_dive",EShape::Line,1.3f,1.55f,750.f},{"volcanic_nova",EShape::Ring,1.6f,2.0f,530.f}},
 {"dragon_moon","Ancient Moon Dragon","The Silver Crater","north_08","Echoes of the First Moon","Lunar Diadem","ancient_moon_scale",42,
 {"lunar_breath",EShape::Cone,1.1f,1.5f,630.f},{"spectral_dive",EShape::Line,1.3f,1.6f,770.f},{"moonfall_pulse",EShape::Ring,1.55f,2.05f,540.f}},
 {"dragon_time","Time Dragon","The Shattered Hour","north_07","The Last Second","Hourglass Core","temporal_scale",43,
 {"temporal_breath",EShape::Cone,1.1f,1.6f,620.f},{"delayed_dive",EShape::Line,1.35f,1.8f,800.f},{"fractured_hour",EShape::Ring,1.6f,2.3f,550.f}},
 {"dragon_thornback","Thornback Dragon","The Briar Cathedral","north_05","Roots of Ruin","Thornheart","thornback_scale",22,
 {"venom_breath",EShape::Cone,1.15f,1.5f,560.f},{"briar_dive",EShape::Line,1.3f,1.6f,720.f},{"rootburst",EShape::Ring,1.55f,2.0f,490.f}},
 {"dragon_prismatic","Prismatic Dragon","The Glass Vault","north_03","Fractured Light","Prism Heart","prismatic_scale",18,
 {"prism_breath",EShape::Cone,1.1f,1.5f,570.f},{"shard_dive",EShape::Line,1.3f,1.6f,730.f},{"refraction",EShape::Ring,1.55f,2.0f,500.f}},
 {"dragon_plague","Plague Dragon","The Withered Fen","north_02","The Last Green Leaf","Blighted Fang","plague_scale",16,
 {"blight_breath",EShape::Cone,1.15f,1.5f,580.f},{"rotwing_dive",EShape::Line,1.3f,1.6f,740.f},{"spore_burst",EShape::Ring,1.55f,2.0f,510.f}},
 {"dragon_dreamweaver","Dreamweaver Dragon","The Sleeping Spire","north_08","A Dream Unbroken","Dreamstone","dreamweaver_scale",38,
 {"dream_breath",EShape::Cone,1.1f,1.5f,590.f},{"dream_dive",EShape::Line,1.3f,1.6f,750.f},{"nightmare_ring",EShape::Ring,1.55f,2.0f,520.f}},
 {"dragon_ironhide","Ironhide Dragon","The Iron Bastion","north_06","The Unbroken Scale","Ironheart","ironhide_scale",30,
 {"iron_breath",EShape::Cone,1.15f,1.5f,600.f},{"iron_dive",EShape::Line,1.3f,1.6f,760.f},{"iron_quake",EShape::Ring,1.55f,2.0f,530.f}},
 {"dragon_thundercrest","Thundercrest Dragon","The Roaring Cape","north_01","The Storm's Oath","Thunder Crest","thundercrest_scale",12,
 {"thunder_breath",EShape::Cone,1.1f,1.5f,610.f},{"thunder_dive",EShape::Line,1.3f,1.6f,770.f},{"storm_ring",EShape::Ring,1.55f,2.0f,540.f}},
 {"dragon_spectral","Spectral Dragon","The Hollow Belfry","north_09","The Bell of Silence","Spectral Eye","spectral_scale",46,
 {"spectral_breath",EShape::Cone,1.15f,1.5f,620.f},{"phantom_dive",EShape::Line,1.3f,1.6f,780.f},{"haunting_ring",EShape::Ring,1.55f,2.0f,550.f}},
 {"dragon_ashen","Ashen Dragon","The Ashen Crucible","dom_kingdom","Ashes of the Crown","Ashen Heart","ashen_scale",34,
 {"ash_breath",EShape::Cone,1.1f,1.5f,630.f},{"cinder_dive",EShape::Line,1.3f,1.6f,790.f},{"ashfall",EShape::Ring,1.55f,2.0f,560.f}},
 {"dragon_tidefang","Tidefang Dragon","The Drowned Lighthouse","north_01","The Lighthouse Keeper","Tidefang Pearl","tidefang_scale",10,
 {"brine_breath",EShape::Cone,1.05f,1.4f,560.f},{"wave_dive",EShape::Line,1.3f,1.6f,700.f},{"tidal_burst",EShape::Ring,1.55f,2.1f,470.f}},
 {"dragon_amber","Amber Dragon","The Amber Grove","north_02","The Golden Prison","Amber Eye","amber_scale",14,
 {"resin_breath",EShape::Cone,1.1f,1.4f,572.f},{"amber_dive",EShape::Line,1.3f,1.6f,715.f},{"amber_shatter",EShape::Ring,1.55f,2.1f,485.f}},
 {"dragon_glacier","Glacier Dragon","The Frozen Arch","north_03","Winter's Memory","Glacier Heart","glacier_scale",20,
 {"glacier_breath",EShape::Cone,1.05f,1.4f,584.f},{"icefall_dive",EShape::Line,1.3f,1.6f,730.f},{"glacier_break",EShape::Ring,1.55f,2.1f,500.f}},
 {"dragon_runebound","Runebound Dragon","The Rune Citadel","north_05","Words of Stone","Rune Core","runebound_scale",24,
 {"rune_breath",EShape::Cone,1.1f,1.6f,596.f},{"sigil_dive",EShape::Line,1.3f,1.6f,745.f},{"rune_surge",EShape::Ring,1.55f,2.1f,515.f}},
 {"dragon_sandglass","Sandglass Dragon","The Buried Observatory","north_03","The Dust of Ages","Sandglass Eye","sandglass_scale",26,
 {"dust_breath",EShape::Cone,1.05f,1.6f,608.f},{"sand_dive",EShape::Line,1.3f,1.6f,760.f},{"dust_ring",EShape::Ring,1.55f,2.1f,530.f}},
 {"dragon_verdant","Verdant Dragon","The Living Shrine","north_05","The Elder Seed","Verdant Seed","verdant_scale",28,
 {"verdant_breath",EShape::Cone,1.1f,1.6f,620.f},{"canopy_dive",EShape::Line,1.3f,1.6f,775.f},{"wild_growth",EShape::Ring,1.55f,2.1f,545.f}},
 {"dragon_obsidian","Obsidian Dragon","The Black Furnace","dom_kingdom","The Unmelting Stone","Obsidian Heart","obsidian_scale",36,
 {"obsidian_breath",EShape::Cone,1.05f,1.6f,632.f},{"glass_dive",EShape::Line,1.3f,1.6f,790.f},{"obsidian_ring",EShape::Ring,1.55f,2.1f,560.f}},
 {"dragon_soulfire","Soulfire Dragon","The Lantern of Souls","dom_kingdom","The Unclaimed Flame","Soulfire Lantern","soulfire_scale",44,
 {"soulfire_breath",EShape::Cone,1.1f,1.6f,644.f},{"lantern_dive",EShape::Line,1.3f,1.6f,805.f},{"soulfire_ring",EShape::Ring,1.55f,2.1f,575.f}},
 {"dragon_mistwing","Mistwing Dragon","The Veiled Glade","north_02","Mist over the Glade","Mistwing Tear","mistwing_scale",8,
 {"mist_breath",EShape::Cone,1.05f,1.4f,550.f},{"fog_dive",EShape::Line,1.3f,1.6f,700.f},{"mistburst",EShape::Ring,1.55f,2.1f,480.f}},
 {"dragon_gravefire","Gravefire Dragon","The Lantern Crypt","north_04","The Last Lantern","Gravefire Ember","gravefire_scale",25,
 {"gravefire_breath",EShape::Cone,1.05f,1.4f,568.f},{"ember_dive",EShape::Line,1.3f,1.6f,720.f},{"crypt_flare",EShape::Ring,1.55f,2.1f,498.f}},
 {"dragon_aurora","Aurora Dragon","The Polar Crown","north_06","Light Beyond Winter","Aurora Shard","aurora_scale",32,
 {"aurora_breath",EShape::Cone,1.15f,1.6f,586.f},{"polar_dive",EShape::Line,1.3f,1.6f,740.f},{"aurora_ring",EShape::Ring,1.55f,2.1f,516.f}},
 {"dragon_deepstone","Deepstone Dragon","The Sunken Monolith","north_07","Weight of the Deep","Deepstone Core","deepstone_scale",35,
 {"stone_breath",EShape::Cone,1.15f,1.6f,604.f},{"boulder_dive",EShape::Line,1.3f,1.6f,760.f},{"monolith_quake",EShape::Ring,1.55f,2.1f,534.f}},
 {"dragon_comet","Comet Dragon","The Comet's Rest","north_08","A Star's Last Journey","Comet Fragment","comet_scale",41,
 {"comet_breath",EShape::Cone,1.15f,1.6f,622.f},{"meteor_dive",EShape::Line,1.3f,1.6f,780.f},{"impact_ring",EShape::Ring,1.55f,2.1f,552.f}},
 {"dragon_dreadwing","Dreadwing Dragon","The Dread Citadel","north_09","The Shadow's Toll","Dreadwing Crest","dreadwing_scale",45,
 {"dread_breath",EShape::Cone,1.15f,1.6f,640.f},{"terror_dive",EShape::Line,1.3f,1.6f,800.f},{"dread_ring",EShape::Ring,1.55f,2.1f,570.f}},
 {"dragon_pearl","Pearl Dragon","The Pearl Sanctuary","north_01","The Ocean's Gift","Pearl Crown","pearl_scale",9,
 {"pearl_breath",EShape::Cone,1.05f,1.4f,550.f},{"foam_dive",EShape::Line,1.3f,1.6f,700.f},{"pearl_wave",EShape::Ring,1.55f,2.1f,480.f}},
 {"dragon_duskwind","Duskwind Dragon","The Duskwood Arch","north_02","The Fading Wind","Duskwing Feather","duskwind_scale",15,
 {"dusk_breath",EShape::Cone,1.05f,1.4f,568.f},{"gale_dive",EShape::Line,1.3f,1.6f,720.f},{"dusk_ring",EShape::Ring,1.55f,2.1f,498.f}},
 {"dragon_hoarfrost","Hoarfrost Dragon","The White Keep","north_03","The White Silence","Hoarfrost Core","hoarfrost_scale",21,
 {"hoarfrost_breath",EShape::Cone,1.15f,1.6f,586.f},{"white_dive",EShape::Line,1.3f,1.6f,740.f},{"frost_ring",EShape::Ring,1.55f,2.1f,516.f}},
 {"dragon_rotfang","Rotfang Dragon","The Carrion Court","north_04","The Carrion Crown","Rotfang Tooth","rotfang_scale",27,
 {"rot_breath",EShape::Cone,1.15f,1.6f,604.f},{"carrion_dive",EShape::Line,1.3f,1.6f,760.f},{"decay_ring",EShape::Ring,1.55f,2.1f,534.f}},
 {"dragon_jade","Jade Dragon","The Jade Canopy","north_05","The Emerald Promise","Jade Heart","jade_scale",29,
 {"jade_breath",EShape::Cone,1.15f,1.6f,622.f},{"jade_dive",EShape::Line,1.3f,1.6f,780.f},{"jade_ring",EShape::Ring,1.55f,2.1f,552.f}},
 {"dragon_sunspire","Sunspire Dragon","The Sunken Sun Temple","north_06","The Sun's Testament","Sunspire Crest","sunspire_scale",33,
 {"sun_breath",EShape::Cone,1.15f,1.6f,640.f},{"sun_dive",EShape::Line,1.3f,1.6f,800.f},{"sun_ring",EShape::Ring,1.55f,2.1f,570.f}},
 {"dragon_leviathan","Leviathan Dragon","The Deep Crown","north_07","Beneath the Crown","Leviathan Eye","leviathan_scale",39,
 {"deep_breath",EShape::Cone,1.15f,1.6f,658.f},{"maelstrom_dive",EShape::Line,1.3f,1.6f,820.f},{"deep_ring",EShape::Ring,1.55f,2.1f,588.f}},
 {"dragon_nightglass","Nightglass Dragon","The Black Mirror","north_09","The Mirror of Midnight","Nightglass Shard","nightglass_scale",47,
 {"mirror_breath",EShape::Cone,1.15f,1.6f,676.f},{"nightglass_dive",EShape::Line,1.3f,1.6f,840.f},{"mirror_ring",EShape::Ring,1.55f,2.1f,606.f}},
 {"dragon_coral","Coral Dragon","The Coral Throne","north_01","The Reef's Memory","Coral Crown","coral_scale",11,
 {"coral_breath",EShape::Cone,1.05f,1.4f,550.f},{"reef_dive",EShape::Line,1.3f,1.6f,700.f},{"coral_ring",EShape::Ring,1.55f,2.1f,480.f}},
 {"dragon_wildfire","Wildfire Dragon","The Emberwood","north_02","The Burning Grove","Wildfire Ember","wildfire_scale",17,
 {"wildfire_breath",EShape::Cone,1.05f,1.4f,568.f},{"emberwood_dive",EShape::Line,1.3f,1.6f,720.f},{"firestorm_ring",EShape::Ring,1.55f,2.1f,498.f}},
 {"dragon_quartz","Quartz Dragon","The Crystal Gallery","north_03","The Crystal Heart","Quartz Eye","quartz_scale",23,
 {"quartz_breath",EShape::Cone,1.15f,1.6f,586.f},{"quartz_dive",EShape::Line,1.3f,1.6f,740.f},{"shard_ring",EShape::Ring,1.55f,2.1f,516.f}},
 {"dragon_gravemaw","Gravemaw Dragon","The Hollow Tomb","north_04","The Forgotten Tomb","Gravemaw Fang","gravemaw_scale",31,
 {"grave_breath",EShape::Cone,1.15f,1.6f,604.f},{"tomb_dive",EShape::Line,1.3f,1.6f,760.f},{"tomb_ring",EShape::Ring,1.55f,2.1f,534.f}},
 {"dragon_bramble","Bramble Dragon","The Briar Maze","north_05","The Thorned Path","Bramble Core","bramble_scale",25,
 {"bramble_breath",EShape::Cone,1.15f,1.6f,622.f},{"thorn_dive",EShape::Line,1.3f,1.6f,780.f},{"bramble_ring",EShape::Ring,1.55f,2.1f,552.f}},
 {"dragon_skyforge","Skyforge Dragon","The Storm Anvil","north_06","The Sky's Anvil","Skyforge Core","skyforge_scale",37,
 {"skyforge_breath",EShape::Cone,1.15f,1.6f,640.f},{"anvil_dive",EShape::Line,1.3f,1.6f,800.f},{"anvil_ring",EShape::Ring,1.55f,2.1f,570.f}},
 {"dragon_starveil","Starveil Dragon","The Astral Garden","north_08","The Garden of Stars","Starveil Jewel","starveil_scale",40,
 {"starveil_breath",EShape::Cone,1.15f,1.6f,658.f},{"astral_dive",EShape::Line,1.3f,1.6f,820.f},{"astral_ring",EShape::Ring,1.55f,2.1f,588.f}},
 {"dragon_malachite","Malachite Dragon","The Venom Palace","dom_kingdom","The Poisoned Throne","Malachite Fang","malachite_scale",42,
 {"malachite_breath",EShape::Cone,1.15f,1.6f,676.f},{"venom_dive",EShape::Line,1.3f,1.6f,840.f},{"venom_ring",EShape::Ring,1.55f,2.1f,606.f}}
};
inline constexpr int Count = static_cast<int>(EDragon::Count);
constexpr const FProfile* Profile(int Id) { return Id>=0 && Id<Count ? &Profiles[Id] : nullptr; }
constexpr bool Equal(const char* A,const char* B) {
 while (*A && *A==*B) { ++A; ++B; } return *A==*B;
}
constexpr int Find(const char* Id) {
 if (!Id) return -1;
 for(int I=0;I<Count;++I) if(Equal(Profiles[I].Id,Id)) return I;
 return -1;
}
struct FAdvanced {
 bool bHasApocalypse;
 FMove Cataclysm; FMove Apocalypse;
};
inline constexpr FAdvanced Advanced[]={
 {false,{"crimson_deluge",EShape::Ring,1.8f,2.3f,630.f},{}},
 {true,{"solar_spear",EShape::Line,1.75f,2.2f,850.f},{"heavenfall",EShape::Ring,1.95f,2.5f,700.f}},
 {true,{"rift_lance",EShape::Line,1.8f,2.3f,850.f},{"event_horizon",EShape::Ring,2.f,2.5f,700.f}},
 {false,{"bone_cataclysm",EShape::Ring,1.8f,2.3f,620.f},{}},
 {true,{"nightfall_ray",EShape::Line,1.8f,2.2f,850.f},{"black_sunfall",EShape::Ring,1.95f,2.5f,710.f}},
 {true,{"hellforge_lance",EShape::Line,1.8f,2.2f,850.f},{"infernal_cataclysm",EShape::Ring,2.f,2.5f,700.f}},
 {false,{"silver_cataclysm",EShape::Ring,1.8f,2.4f,650.f},{}},
 {true,{"epoch_lance",EShape::Line,1.8f,2.3f,850.f},{"timefall",EShape::Ring,1.95f,2.5f,710.f}},
 {false,{"thornstorm",EShape::Ring,1.8f,2.3f,650.f},{}},
 {false,{"crystal_lance",EShape::Line,1.8f,2.3f,665.f},{}},
 {false,{"pestilent_wave",EShape::Ring,1.8f,2.3f,680.f},{}},
 {false,{"dream_shatter",EShape::Line,1.8f,2.3f,695.f},{}},
 {false,{"steel_cataclysm",EShape::Ring,1.8f,2.3f,710.f},{}},
 {false,{"thunder_lance",EShape::Line,1.8f,2.3f,725.f},{}},
 {false,{"phantom_lance",EShape::Ring,1.8f,2.3f,740.f},{}},
 {false,{"cinder_cataclysm",EShape::Line,1.8f,2.3f,755.f},{}},
 {false,{"undertow",EShape::Ring,1.8f,2.3f,630.f},{}},
 {false,{"golden_storm",EShape::Line,1.8f,2.3f,645.f},{}},
 {false,{"frozen_lance",EShape::Ring,1.8f,2.3f,660.f},{}},
 {false,{"rune_cataclysm",EShape::Line,1.8f,2.3f,675.f},{}},
 {false,{"sandstorm",EShape::Ring,1.8f,2.3f,690.f},{}},
 {false,{"verdant_surge",EShape::Line,1.8f,2.3f,705.f},{}},
 {false,{"black_furnace",EShape::Ring,1.8f,2.3f,720.f},{}},
 {false,{"soulflare",EShape::Line,1.8f,2.3f,735.f},{}},
 {false,{"veil_collapse",EShape::Line,1.8f,2.3f,650.f},{}},
 {false,{"gravefire_nova",EShape::Ring,1.8f,2.3f,670.f},{}},
 {false,{"polar_ray",EShape::Line,1.8f,2.3f,690.f},{}},
 {false,{"stone_collapse",EShape::Ring,1.8f,2.3f,710.f},{}},
 {false,{"cometfall",EShape::Line,1.8f,2.3f,730.f},{}},
 {false,{"dreadstorm",EShape::Ring,1.8f,2.3f,750.f},{}},
 {false,{"pearlstorm",EShape::Ring,1.8f,2.3f,630.f},{}},
 {false,{"gale_collapse",EShape::Line,1.8f,2.3f,650.f},{}},
 {false,{"whiteout",EShape::Ring,1.8f,2.3f,670.f},{}},
 {false,{"rotstorm",EShape::Line,1.8f,2.3f,690.f},{}},
 {false,{"jade_lance",EShape::Ring,1.8f,2.3f,710.f},{}},
 {false,{"sunflare",EShape::Line,1.8f,2.3f,730.f},{}},
 {false,{"maelstrom",EShape::Ring,1.8f,2.3f,750.f},{}},
 {false,{"midnight_lance",EShape::Line,1.8f,2.3f,770.f},{}},
 {false,{"reef_shatter",EShape::Ring,1.8f,2.3f,630.f},{}},
 {false,{"wildfire_surge",EShape::Line,1.8f,2.3f,650.f},{}},
 {false,{"quartz_lance",EShape::Ring,1.8f,2.3f,670.f},{}},
 {false,{"gravequake",EShape::Line,1.8f,2.3f,690.f},{}},
 {false,{"briarstorm",EShape::Ring,1.8f,2.3f,710.f},{}},
 {false,{"skyforge_lance",EShape::Line,1.8f,2.3f,730.f},{}},
 {false,{"astral_surge",EShape::Ring,1.8f,2.3f,750.f},{}},
 {false,{"malachite_storm",EShape::Line,1.8f,2.3f,770.f},{}}
};
// Repeating behavior modes, not health-gated transformation phases.
enum class EFlightMode { Circling, Hovering, Landing, Grounded, TakingOff };
constexpr bool Wounded(float Ratio) { return Ratio>=0.f && Ratio<=.25f; }
constexpr EFlightMode NextMode(EFlightMode Mode,bool GroundOnly) {
 if(GroundOnly) return Mode==EFlightMode::Grounded?Mode:EFlightMode::Landing;
 switch(Mode) {
 case EFlightMode::Circling:return EFlightMode::Hovering;
 case EFlightMode::Hovering:return EFlightMode::Landing;
 case EFlightMode::Landing:return EFlightMode::Grounded;
 case EFlightMode::Grounded:return EFlightMode::TakingOff;
 case EFlightMode::TakingOff:return EFlightMode::Circling;
 }
 return EFlightMode::Landing;
}
constexpr const char* ModeName(EFlightMode Mode) {
 switch(Mode) {
 case EFlightMode::Circling:return "CIRCLING";
 case EFlightMode::Hovering:return "AIRBORNE";
 case EFlightMode::Landing:return "LANDING";
 case EFlightMode::Grounded:return "GROUNDED";
 case EFlightMode::TakingOff:return "TAKING OFF";
 }
 return "LANDING";
}
inline constexpr FMove Bite={"dragon_bite",EShape::Cone,1.15f,1.3f,210.f};
inline constexpr FMove Tail={"dragon_tail_sweep",EShape::Ring,1.25f,1.5f,250.f};
inline constexpr FMove Wing={"dragon_wing_buffet",EShape::Cone,1.1f,1.4f,290.f};
constexpr const FMove* BehaviorMove(int Id,EFlightMode Mode,unsigned Sequence) {
 const auto* P=Profile(Id);
 if(!P)return nullptr;
 if(Mode==EFlightMode::Hovering)return Sequence%2?&P->Flight:&P->Breath;
 if(Mode!=EFlightMode::Grounded)return nullptr;
 switch(Sequence%7) {
 case 0:return &Bite;
 case 1:return &P->Breath;
 case 2:return &Tail;
 case 3:return &P->Signature;
 case 4:return &Wing;
 case 5:return &Advanced[Id].Cataclysm;
 default:return Advanced[Id].bHasApocalypse?&Advanced[Id].Apocalypse:&P->Breath;
 }
}
static_assert(NextMode(EFlightMode::Grounded,true)==EFlightMode::Grounded,"Wounded dragon cannot take off");
static_assert(NextMode(EFlightMode::Grounded,false)==EFlightMode::TakingOff,"Healthy dragon can take off again");
static_assert(BehaviorMove(0,EFlightMode::Landing,0)==nullptr,"No attacks during landing");
enum class EQuestStage { Discover, Investigate, EnterLair, Defeat, Return, Complete };
constexpr EQuestStage Advance(EQuestStage Current,EQuestStage Completed) {
 if(Current!=Completed) return Current;
 switch(Current) {
 case EQuestStage::Discover:return EQuestStage::Investigate;
 case EQuestStage::Investigate:return EQuestStage::EnterLair;
 case EQuestStage::EnterLair:return EQuestStage::Defeat;
 case EQuestStage::Defeat:return EQuestStage::Return;
 case EQuestStage::Return:return EQuestStage::Complete;
 default:return Current;
 }
}
// Caller must persist the reward receipt atomically with granting loot.
constexpr bool CanGrantQuestReward(EQuestStage Stage,bool AlreadyGranted) {
 return Stage==EQuestStage::Complete && !AlreadyGranted;
}
constexpr bool ValidMove(const FMove& M) {
 return M.Id && *M.Id && M.DamageScale>0.f && M.DamageScale<=2.f
 && M.Windup>=1.3f && M.Windup<=2.5f && M.Reach>0.f && M.Reach<=900.f;
}
constexpr bool ValidCatalog() {
 for(int I=0;I<Count;++I) {
  const auto& P=Profiles[I];
  if(!ValidMove(P.Breath)||!ValidMove(P.Flight)||!ValidMove(P.Signature)
    ||!ValidMove(Advanced[I].Cataclysm)
    ||(Advanced[I].bHasApocalypse&&!ValidMove(Advanced[I].Apocalypse))||P.SuggestedLevel<=0 || !*P.Quest || !*P.Relic || !*P.Material) return false;
  for(int J=0;J<I;++J) if(Equal(P.Id,Profiles[J].Id)||Equal(P.Relic,Profiles[J].Relic))return false;
 }
 return true;
}
static_assert(sizeof(Profiles)/sizeof(Profiles[0])==Count,"Missing dragon profile");
static_assert(Count==46 && ValidCatalog(),"Forty-six distinct valid expansion profiles");
static_assert(Find("dragon_infernal")==5 && Find("legacy_fire")==-1,"Stable additive identities");
static_assert(Profile(-1)==nullptr && Profile(Count)==nullptr,"Invalid IDs fail closed");





static_assert(Advance(EQuestStage::Discover,EQuestStage::Defeat)==EQuestStage::Discover,"No quest skipping");
static_assert(!CanGrantQuestReward(EQuestStage::Complete,true),"No duplicate quest reward");
}
