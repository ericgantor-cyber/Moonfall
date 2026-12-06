#include "MoonfallMasterMenu.h"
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
 return true;
}
#endif
