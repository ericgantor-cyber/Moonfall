// Portable C++17 tests for pure living-world RPG policy.
// No Unreal headers, actors, save files, UI, or player state are involved.
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallLivingWorldRules.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallAINutrition.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallLivingWorldPolicy.h"
#include <limits>
#include <cassert>
#include <iostream>

namespace W = MoonfallLivingWorld;
static_assert(W::ClampRelationship(-101) == -100);
static_assert(W::ClampRelationship(101) == 100);
static_assert(W::RelationshipRank(75) == W::BondRank::Devoted);
static_assert(W::Weave(0, 1) == W::Weave(1, 0));
static_assert(W::Weave(1, 2) == W::SpellPair::Stormfrost);
int main() {
    // Relationships are bounded, witness-dependent and respect quest history.
    assert(W::RelationshipRank(-50) == W::BondRank::Hostile);
    assert(W::RelationshipRank(-49) == W::BondRank::Wary);
    assert(W::RelationshipRank(-10) == W::BondRank::Neutral);
    assert(W::RelationshipRank(29) == W::BondRank::Neutral);
    assert(W::RelationshipRank(30) == W::BondRank::Trusted);
    assert(W::RelationshipRank(74) == W::BondRank::Trusted);
    assert(W::RelationshipRank(75) == W::BondRank::Devoted);
    assert(W::RelationshipAfterChoice(95, 100, true) == 100);
    assert(W::RelationshipAfterChoice(-95, -100, true) == -100);
    assert(W::RelationshipAfterChoice(50, 10, false) == 50);
    assert(W::RelationshipAfterChoice(0, 50, true) == 25);
    assert(W::WillOfferPersonalQuest(30, false, false));
    assert(!W::WillOfferPersonalQuest(29, false, false));
    assert(!W::WillOfferPersonalQuest(100, true, false));
    assert(!W::WillOfferPersonalQuest(100, false, true));

    // Invalid progress never grants weapon or boss-resonance tiers.
    assert(W::WeaponEvolution(-1, 99, 5) == W::WeaponStage::Dormant);
    assert(W::WeaponEvolution(100, 99, 6) == W::WeaponStage::Dormant);
    assert(W::WeaponEvolution(9, 1, 5) == W::WeaponStage::Dormant);
    assert(W::WeaponEvolution(10, 1, 1) == W::WeaponStage::Awakened);
    assert(W::WeaponEvolution(35, 4, 4) == W::WeaponStage::Ascendant);
    assert(W::WeaponEvolution(100, 8, 5) == W::WeaponStage::Mythic);
    assert(W::BossResonance(31, 25, 5) == W::WeaponStage::Dormant);
    assert(W::BossResonance(1, 2, 0) == W::WeaponStage::Awakened);
    assert(W::BossResonance(5, 5, 4) == W::WeaponStage::Ascendant);
    assert(W::BossResonance(15, 9, 5) == W::WeaponStage::Mythic);

    // Villages recover through quests and can be damaged by raids.
    assert(W::SettlementStatus({0, 0, 0, false}) == W::SettlementTier::Endangered);
    assert(W::SettlementStatus({3, 3, 0, true}) == W::SettlementTier::Recovering);
    assert(W::SettlementStatus({6, 12, 0, true}) == W::SettlementTier::Flourishing);
    assert(W::SettlementStatus({6, 12, 12, true}) == W::SettlementTier::Endangered);

    // The sanctuary opens progressively, never before shrine discovery.
    using Room = W::SanctuaryRoom;
    for (auto room: {Room::Atlas, Room::Armory, Room::Wardrobe,
                     Room::TrophyHall, Room::Council, Room::Portal}) {
        assert(!W::SanctuaryRoomUnlocked(room, false, 100, 100));
    }
    assert(W::SanctuaryRoomUnlocked(Room::Atlas, true, 0, 0));
    assert(W::SanctuaryRoomUnlocked(Room::Armory, true, 0, 0));
    assert(W::SanctuaryRoomUnlocked(Room::Wardrobe, true, 0, 0));
    assert(!W::SanctuaryRoomUnlocked(Room::TrophyHall, true, 0, 0));
    assert(W::SanctuaryRoomUnlocked(Room::TrophyHall, true, 1, 0));
    assert(!W::SanctuaryRoomUnlocked(Room::Council, true, 2, 2));
    assert(W::SanctuaryRoomUnlocked(Room::Council, true, 2, 3));
    assert(!W::SanctuaryRoomUnlocked(Room::Portal, true, 4, 3));
    assert(W::SanctuaryRoomUnlocked(Room::Portal, true, 5, 3));

    // Three schools give symmetric ordered pairing, guard mana and menus.
    for (int left = 0; left < 3; ++left)
        for (int right = 0; right < 3; ++right) {
            assert(W::Weave(left,right) == W::Weave(right,left));
            assert(W::CanWeave(left,right,20,false));
            assert(!W::CanWeave(left,right,19,false));
            assert(!W::CanWeave(left,right,100,true));
        }
    assert(W::Weave(-1,0) == W::SpellPair::Invalid);
    assert(W::Weave(1,3) == W::SpellPair::Invalid);
    assert(!W::CanWeave(1,3,100,false));
    assert(W::Weave(0,1) == W::SpellPair::Stormfire);
    assert(W::Weave(0,2) == W::SpellPair::Frostfire);
    assert(W::Weave(1,2) == W::SpellPair::Stormfrost);

    // Council choices are immutable values, and delta application clamps.
    using Decision = W::CouncilDecision;
    assert(W::Decide(Decision::ProtectResidents).factionDelta == 10);
    assert(W::Decide(Decision::FundReconstruction).prosperityDelta == 4);
    assert(W::Decide(Decision::FortifyBorders).threatDelta == -4);
    assert(W::ApplyCouncilDelta(99,10) == 100);
    assert(W::ApplyCouncilDelta(-99,-10) == -100);

    // Inn service satisfies the same schedule as personal food or water.
    namespace N = MoonfallAINutrition;
    const auto meal=N::Plan(0,7,false,false,false,true);
    const auto drink=N::Hydration(7,false,false,true,false);
    N::FState hunger{},thirst{};
    N::FState pending{};
    pending.Due=100.f;
    assert(!N::DeferPersonalServing(pending,99.f,true));
    assert(N::DeferPersonalServing(pending,100.f,true));
    assert(N::DeferPersonalServing(pending,123.99f,true));
    assert(!N::DeferPersonalServing(pending,124.f,true));
    assert(!N::DeferPersonalServing(pending,100.f,false));
    assert(!N::DeferPersonalServing(pending,std::numeric_limits<float>::quiet_NaN(),true));
    pending.Eating=true;
    assert(!N::DeferPersonalServing(pending,101.f,true));
    pending.Eating=false;
    pending.Due=-1.f;
    assert(!N::DeferPersonalServing(pending,101.f,true));
    assert(N::RecordExternalServing(hunger,meal,100.f));
    assert(hunger.Meals==1u&&hunger.Due==100.f+meal.Interval);
    assert(thirst.Meals==0u&&thirst.Due<0.f);
    assert(N::RecordExternalServing(thirst,drink,100.f));
    assert(thirst.Meals==1u&&thirst.Due==100.f+drink.Interval);
    const float due=hunger.Due;
    assert(!N::RecordExternalServing(hunger,meal,100.f));
    assert(!N::RecordExternalServing(hunger,meal,99.f));
    assert(!N::RecordExternalServing(hunger,meal,std::numeric_limits<float>::quiet_NaN()));
    assert(!N::RecordExternalServing(hunger,meal,std::numeric_limits<float>::infinity()));
    assert(hunger.Meals==1u&&hunger.Due==due);
    for(float now=104.f;now<due;now+=4.f){
        assert(!N::Advance(hunger,meal,now,true));
        assert(!hunger.Eating&&hunger.Meals==1u);
    }
    assert(!N::Advance(hunger,meal,due,true)&&hunger.Eating);
    assert(!N::RecordExternalServing(hunger,meal,due+1.f));
    assert(hunger.Meals==1u&&hunger.Eating);
    assert(!N::Advance(hunger,meal,due+1.f,false)&&!hunger.Eating);
    assert(N::RecordExternalServing(hunger,meal,due+2.f));
    assert(hunger.Meals==2u&&hunger.Due==due+2.f+meal.Interval);
    hunger.Meals=1000000u;
    assert(N::RecordExternalServing(hunger,meal,due+3.f));
    assert(hunger.Meals==1000000u);
    N::FPlan invalid=meal;invalid.Interval=0.f;
    assert(!N::RecordExternalServing(hunger,invalid,due+4.f));
    assert(hunger.LastExternalServing==due+3.f);

    for(const char* reaction:{"","Pleased","Comfortable","Reassured","Hopeful","Concerned","Jealous","Annoyed","Tense","Disappointed"})
        for(const char* mood:{"Calm","Warm","Loyal","Uneasy","Afraid","Vigilant","Wary","Resentful","Hateful"})
            for(bool alert:{false,true}){
                const auto signal=MoonfallWorldPolicy::ResidentExpression(reaction,mood,alert);
                assert(signal.Weight>=0.f&&signal.Weight<=1.f);
                if(alert)assert(std::string_view(signal.Body)=="Alert");
                if(signal.Weight==0.f)assert(!*signal.Face&&!*signal.Body);
                else assert(*signal.Face&&*signal.Body);
            }
    for(int ms=-1000;ms<=4000;ms+=10){
        const float fade=MoonfallWorldPolicy::ExpressionFade(ms/1000.0);
        assert(fade>=0.f&&fade<=1.f);
        if(ms<=0)assert(fade==0.f);
        if(ms>=2000)assert(fade==1.f);
    }
    assert(MoonfallWorldPolicy::ExpressionFade(std::numeric_limits<double>::quiet_NaN())==0.f);
    assert(MoonfallWorldPolicy::ExpressionFade(std::numeric_limits<double>::infinity())==0.f);
    for(int a=-20;a<=80;a+=10)for(int b=-20;b<=80;b+=10)for(unsigned roll=0;roll<100;++roll){
        using namespace MoonfallWorldPolicy;
        const auto profile=PersonalityFor(1);
        const bool allowed=MayJoinPublicConversation(true,true,true,a,a,b,b,profile,roll);
        if(a<0||b<0||(a<15&&b<15))assert(!allowed);
        assert(!MayJoinPublicConversation(false,true,true,a,a,b,b,profile,roll));
        assert(!MayJoinPublicConversation(true,false,true,a,a,b,b,profile,roll));
        assert(!MayJoinPublicConversation(true,true,false,a,a,b,b,profile,roll));
    }
    assert(MoonfallWorldPolicy::MayJoinPublicConversation(true,true,true,60,60,60,60,MoonfallWorldPolicy::PersonalityFor(1),0));
    assert(!MoonfallWorldPolicy::MayJoinPublicConversation(true,true,true,60,-1,60,60,MoonfallWorldPolicy::PersonalityFor(1),0));
    for(const char* tone:{"Friend","LoyalFriend","Familiar","Reserved","Polite","Romantic","Hateful","Rival"})
        for(const char* context:{"SmallTalk","SharedMeal","Workplace","CommunityGathering","InnGathering","SharedInterest","News","Warning","Love","Flirt","Truce","Avoidance","Disagreement","Rivalry","FriendlyConflict","FriendlySupport"})
            for(unsigned variant=0;variant<8;++variant){
                const auto reply=MoonfallWorldPolicy::PeerConversationReply(tone,context,variant);
                const std::string_view ctx(context),kind(tone);
                const bool eligible=(ctx=="SmallTalk"||ctx=="SharedMeal"||ctx=="Workplace"||ctx=="CommunityGathering"||ctx=="InnGathering"||ctx=="SharedInterest")
                    &&kind!="Romantic"&&kind!="Hateful"&&kind!="Rival";
                assert(bool(*reply.Listener)==eligible&&bool(*reply.Closing)==eligible);
                const auto repeat=MoonfallWorldPolicy::PeerConversationReply(tone,context,variant+2);
                assert(std::string_view(reply.Listener)==repeat.Listener&&std::string_view(reply.Closing)==repeat.Closing);
            }
    for(const char* previous:{"","SharedMeal","Workplace","InnGathering","CommunityGathering","SharedInterest","News","Romantic","Disagreement"})
        for(int mutual=-100;mutual<=100;++mutual)for(unsigned roll=0;roll<8;++roll){
            using namespace MoonfallWorldPolicy;
            const std::string_view recalled=RecallSharedContext(previous,mutual,true,true,roll);
            assert(recalled.empty()==(!IsRememberableSharedContext(previous)||mutual<25||roll%4u!=0u));
            assert(!*RecallSharedContext(previous,mutual,false,true,roll));
            assert(!*RecallSharedContext(previous,mutual,true,false,roll));
            if(!recalled.empty())assert(*PeerConversationReply("Friend",recalled,roll).Listener);
        }
    for(int count=-1;count<=256;++count)for(int mask=-1;mask<=32;++mask)for(int last:{0,1,2,4,8,16}){
        using namespace MoonfallWorldPolicy;
        const bool valid=ValidSharedHistory(count,mask,last);
        if(count<0||count>255||mask<0||mask>31)assert(!valid);
        if(valid&&count>0)assert(last>0&&(mask&last)&&SharedContextCount(mask)<=count);
        if(valid&&count==0)assert(mask==0&&last==0);
    }
    for(int count=0;count<=255;++count)for(int mask=0;mask<=31;++mask){
        using namespace MoonfallWorldPolicy;
        assert(AdvanceSharedHistory(count)==(count==255?255:count+1));
        assert(!*RecallSharedHistory(count,mask,59,true,true,0));
        assert(!*RecallSharedHistory(count,mask,100,false,true,0));
        assert(!*RecallSharedHistory(count,mask,100,true,false,0));
        const std::string_view line=RecallSharedHistory(count,mask,100,true,true,0);
        if(!line.empty()){
            assert(count>=5&&mask>0&&SharedContextCount(mask)<=count);
            assert(*PeerConversationReply("Friend",line,0).Listener);
        }
    }
    assert(std::string_view(MoonfallWorldPolicy::RecallSharedHistory(8,7,60,true,true,0))=="Memory.LongHistory");
    assert(std::string_view(MoonfallWorldPolicy::RecallSharedHistory(5,1,60,true,true,0))=="Memory.MealTradition");
    for(int stage=0;stage<=3;++stage)for(int dates=0;dates<8;++dates)for(int choice=0;choice<8;++choice)for(unsigned roll=0;roll<16;++roll){
        using namespace MoonfallWorldPolicy;
        const bool expected=stage==3&&ValidCourtship(true,stage,dates)&&choice==7&&roll%4u==0u;
        assert(bool(*PartnerMilestoneReply(stage,dates,choice,roll))==expected);
    }
    for(int count=0;count<=255;++count)for(int mask=0;mask<=31;++mask){
        using namespace MoonfallWorldPolicy;
        assert(std::string_view(PartnerHistoryContext(false,100,true,count,mask))=="Love");
        assert(std::string_view(PartnerHistoryContext(true,59,true,count,mask))=="Love");
        assert(std::string_view(PartnerHistoryContext(true,100,false,count,mask))=="Love");
        const std::string_view context=PartnerHistoryContext(true,100,true,count,mask);
        if(context!="Love"){
            assert(count>=5&&SharedContextCount(mask)<=count);
            assert(std::string_view(PeerDialogueLine("Romantic",context,0))!=PeerDialogueLine("Polite",context,0));
        }
    }
    for(int stage=0;stage<=3;++stage)for(int day=-1;day<=720;++day)for(int choice=0;choice<8;++choice){
        using namespace MoonfallWorldPolicy;
        const double age=day<0?-1.0:day*PartnershipDaySeconds;
        assert(bool(*PartnerAnniversaryReply(stage,age,choice))==(stage==3&&choice==7&&day>0&&day%30==0));
    }
    using namespace MoonfallWorldPolicy;
    assert(AdvancePartnershipAge(3,-1.0,.25)==-1.0);
    assert(AdvancePartnershipAge(3,0.0,10.0)==.25);
    assert(AdvancePartnershipAge(3,PartnershipAgeCap,.25)==PartnershipAgeCap);
    assert(AdvancePartnershipAge(3,10.0,std::numeric_limits<double>::infinity())==10.0);
    assert(AdvancePartnershipAge(3,10.0,-1.0)==10.0);
    assert(!ValidPartnershipAge(3,std::numeric_limits<double>::quiet_NaN()));
    assert(!ValidPartnershipAge(2,0.0));
    assert(PartnershipDays(3,-1.0)==-1);
    for(int stage=0;stage<=3;++stage)for(int day=-1;day<=360;++day)for(int dates=0;dates<8;++dates)for(int choice=0;choice<8;++choice){
        using namespace MoonfallWorldPolicy;
        const double age=day<0?-1.0:day*PartnershipDaySeconds;
        const bool expected=stage==3&&day>0&&day%30==0&&ValidCourtship(true,stage,dates)&&DateBit(choice)!=0&&(dates&DateBit(choice))!=0;
        assert(CanCelebratePartnership(stage,age,0,dates,choice)==expected);
        if(expected){
            assert(!CanCelebratePartnership(stage,age,day,dates,choice));
            assert(*AnniversaryCelebrationLine(choice,day%360==0,Temperament::Warm));
        }
    }
    assert(!MoonfallWorldPolicy::ValidCelebratedDay(3,0.0,30));
    assert(!MoonfallWorldPolicy::ValidCelebratedDay(3,-1.0,30));
    assert(!MoonfallWorldPolicy::ValidCelebratedDay(3,30*MoonfallWorldPolicy::PartnershipDaySeconds,29));
    std::cout << "MOONFALL PORTABLE LIVING WORLD RULES PASS" << std::endl;
    return 0;
}
