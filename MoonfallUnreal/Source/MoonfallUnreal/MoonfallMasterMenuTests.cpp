#include "MoonfallMasterMenu.h"
#include "MoonfallQuestJournal.h"
#include "MoonfallTalentWeb.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallMasterMenuTest,"Moonfall.UI.MasterMenuNavigation",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallMasterMenuTest::RunTest(const FString& Parameters){
 using namespace MoonfallMasterMenu;
 TestEqual(TEXT("No gameplay tab"),Active(false,false,false,false,false,false),-1);
 TestEqual(TEXT("Quest page"),Active(false,true,true,false,false,false),int(Quests));
 TestEqual(TEXT("Spell page"),Active(false,false,false,true,true,false),int(Abilities));
 TestEqual(TEXT("Wrap forward"),Step(Quests,1),int(Abilities));
 TestEqual(TEXT("Wrap backward"),Step(Abilities,-1),int(Quests));
 TestFalse(TEXT("Compact character preserves portrait"),Resolve(1280,720,Character).Valid);
 TestTrue(TEXT("Compact map rail"),Resolve(1280,720,World).Vertical);
 for(float W:{1280.f,1920.f,2560.f,3840.f})for(float H:{720.f,1080.f,1440.f,2160.f})for(int P=0;P<Count;++P){
  const auto L=Resolve(W,H,P);
  if(!L.Valid)continue;
  for(int I=0;I<Count;++I){const auto B=L.Button(I);
   TestTrue(TEXT("Button inside viewport"),B.X>=0&&B.Y>=0&&B.X+B.W<=W&&B.Y+B.H<=H);
   TestEqual(TEXT("Shared pointer geometry"),L.Hit(B.X+B.W*.5f,B.Y+B.H*.5f),I);
  }
 }
 for(float W:{300.f,640.f,1280.f,1920.f,3840.f})for(float H:{240.f,480.f,720.f,1080.f,2160.f}){
  const auto L=FocusLayout(W,H);
  TestTrue(TEXT("Focus overlay fits compact or wide viewport"),L.Valid);
  TestTrue(TEXT("Two responsive column layouts"),L.Columns==3||L.Columns==6);
  const auto Detail=FocusDetails(L);
  if(Detail.W>0){
   TestTrue(TEXT("Detail card lies above navigation"),Detail.Y>=0&&Detail.Y+Detail.H<L.Y);
   TestTrue(TEXT("Detail card fits viewport"),Detail.X>=0&&Detail.X+Detail.W<=W);
   TestEqual(TEXT("Detail card is not a navigation button"),L.Hit(Detail.X+Detail.W*.5f,Detail.Y+Detail.H*.5f),-1);
  }else TestTrue(TEXT("Compact menu reserves no unnecessary card"),L.Y<124.f*L.Scale);
  for(int I=0;I<Count;++I){
   const auto B=L.Button(I);
   TestTrue(TEXT("Focus button within screen"),B.X>=0&&B.Y>=0&&B.X+B.W<=W&&B.Y+B.H<=H);
   TestEqual(TEXT("Focus hit matches painted target"),L.Hit(B.X+B.W*.5f,B.Y+B.H*.5f),I);
  }
 }
 for(int P=0;P<Count;++P)for(int D:{-1,1}){
  const int Target=VerticalStep(P,D,3);
  TestTrue(TEXT("Compact vertical navigation changes row"),Target/3!=P/3);
  TestEqual(TEXT("Compact vertical navigation preserves column"),Target%3,P%3);
  TestEqual(TEXT("Vertical navigation is reversible"),VerticalStep(Target,-D,3),P);
  TestEqual(TEXT("Single row preserves linear fallback"),VerticalStep(P,D,6),Step(P,D));
  TestEqual(TEXT("Missing layout preserves linear fallback"),VerticalStep(P,D,0),Step(P,D));
 }
 TestEqual(TEXT("Invalid page rejected"),VerticalStep(-1,1,3),-1);
 TestEqual(TEXT("Invalid direction rejected"),VerticalStep(0,0,3),-1);
 {
  namespace J=MoonfallQuestJournal;
  J::FMask Mask;Mask.Add(2);Mask.Add(7);Mask.Add(11);
  TestEqual(TEXT("Bookmark follows stable quest ID"),J::RowForEntry(Mask,7),1);
  Mask.Remove(2);
  TestEqual(TEXT("Bookmark survives reordered rows"),J::RowForEntry(Mask,7),0);
  Mask.Remove(7);
  TestEqual(TEXT("Completed quest bookmark is invalid"),J::RowForEntry(Mask,7),-1);
  TestEqual(TEXT("Negative quest bookmark is invalid"),J::RowForEntry(Mask,-1),-1);
 }
 for(int Branch=0;Branch<3;++Branch){
  for(int Node=-1;Node<=MoonfallTalents::NodeCount;++Node){
   const int Restored=MoonfallTalentWeb::RestoreSelection(Branch,Node);
   TestEqual(TEXT("Talent bookmark stays in current branch"),MoonfallTalentWeb::BranchOf(Restored),Branch);
   TestEqual(TEXT("Talent bookmark validation"),Restored,MoonfallTalentWeb::BranchOf(Node)==Branch?Node:MoonfallTalentWeb::Root(Branch));
  }
 }
 for(int Page=-2;Page<=5;++Page){
  TestEqual(TEXT("Standard character bookmark"),CharacterBookmark(Page,false),Page>=0&&Page<=2?Page:0);
  TestEqual(TEXT("Preview character bookmark"),CharacterBookmark(Page,true),Page>=0&&Page<=3?Page:0);
 }
 TestEqual(TEXT("Chronicle restores same region"),ChronicleBookmark(2,2,6,7),6);
 TestEqual(TEXT("Chronicle rejects changed region"),ChronicleBookmark(2,3,6,7),-1);
 TestEqual(TEXT("Chronicle rejects unavailable politics page"),ChronicleBookmark(2,2,7,7),-1);
 TestEqual(TEXT("Chronicle allows unlocked politics page"),ChronicleBookmark(2,2,7,8),7);
 TestEqual(TEXT("Chronicle rejects invalid region"),ChronicleBookmark(-1,-1,0,7),-1);
 using Space=MoonfallMoney::BagSpace;
 TestTrue(TEXT("Unspent talent notice"),PageNotice(Skills,2,Space::Normal)==Notice::TalentPoints);
 TestTrue(TEXT("Zero talent points are quiet"),PageNotice(Skills,0,Space::Normal)==Notice::None);
 TestTrue(TEXT("Negative points are quiet"),PageNotice(Skills,-1,Space::Normal)==Notice::None);
 TestTrue(TEXT("Normal bag is quiet"),PageNotice(Inventory,0,Space::Normal)==Notice::None);
 TestTrue(TEXT("Near-full bag notice"),PageNotice(Inventory,0,Space::NearFull)==Notice::BagNearFull);
 TestTrue(TEXT("Full bag notice"),PageNotice(Inventory,0,Space::Full)==Notice::BagFull);
 TestTrue(TEXT("Overfull bag notice"),PageNotice(Inventory,0,Space::OverCapacity)==Notice::BagOverCapacity);
 TestTrue(TEXT("Invalid bag notice"),PageNotice(Inventory,0,Space::Invalid)==Notice::BagInvalid);
 TestTrue(TEXT("Other pages do not show unrelated notices"),PageNotice(World,2,Space::Full)==Notice::None);
 TestTrue(TEXT("Wide detail card"),FocusDetails(FocusLayout(1920,1080)).W>0.f);
 TestEqual(TEXT("Minimum viewport prioritizes buttons"),FocusDetails(FocusLayout(300,240)).W,0.f);
 TestEqual(TEXT("Invalid layout has no detail card"),FocusDetails(Layout{}).W,0.f);
 TestFalse(TEXT("Tiny invalid surface"),FocusLayout(200,200).Valid);
 TestFalse(TEXT("Width below focus threshold"),FocusLayout(299,1080).Valid);
 TestFalse(TEXT("Height below focus threshold"),FocusLayout(1920,239).Valid);
 TestFalse(TEXT("No viewport yet"),FocusLayout(0,0).Valid);
 TestTrue(TEXT("Minimum focus surface"),FocusLayout(300,240).Valid);
 return true;
}
#endif
