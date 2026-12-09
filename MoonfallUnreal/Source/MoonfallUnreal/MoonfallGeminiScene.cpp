#include "MoonfallGeminiScene.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Modules/ModuleManager.h"
#include "HAL/PlatformTime.h"
#include "RHI.h"

TArray<uint8> CaptureMoonfallGeminiScene(AActor* Resident){
 check(IsInGameThread());
 if(!IsValid(Resident)||!Resident->GetWorld()||Resident->GetWorld()->GetNetMode()!=NM_Standalone||GUsingNullRHI)return {};
 // Rate limit explicit readbacks even when a cloud request is refused.
 static double NextSceneAt=0.0;
 const double Now=FPlatformTime::Seconds();
 if(!FMath::IsFinite(Now)||Now<NextSceneAt)return {};
 NextSceneAt=Now+3.0;
 constexpr int32 Width=320,Height=180,MaxJpegBytes=131072;
 auto* Target=NewObject<UTextureRenderTarget2D>(Resident,NAME_None,RF_Transient);
 if(!Target)return {};
 Target->InitCustomFormat(Width,Height,PF_B8G8R8A8,false);
 Target->UpdateResourceImmediate(true);
 auto* Capture=NewObject<USceneCaptureComponent2D>(Resident,NAME_None,RF_Transient);
 if(!Capture)return {};
 Capture->TextureTarget=Target;Capture->CaptureSource=SCS_FinalColorLDR;
 Capture->bCaptureEveryFrame=false;Capture->bCaptureOnMovement=false;
 Capture->FOVAngle=80.0f;
 FVector Eye;FRotator Facing;Resident->GetActorEyesViewPoint(Eye,Facing);
 if(Eye.ContainsNaN()||Facing.ContainsNaN()){Capture->DestroyComponent();return {};}
 Capture->SetWorldLocationAndRotation(Eye,Facing);
 Capture->HideActorComponents(Resident);
 Capture->RegisterComponentWithWorld(Resident->GetWorld());
 Capture->CaptureScene();
 TArray<FColor> Pixels;
 auto* Resource=Target->GameThread_GetRenderTargetResource();
 const bool bRead=Resource&&Resource->ReadPixels(Pixels)&&Pixels.Num()==Width*Height;
 Capture->DestroyComponent();
 if(!bRead)return {};
 auto* ImageModule=FModuleManager::LoadModulePtr<IImageWrapperModule>(TEXT("ImageWrapper"));
 if(!ImageModule)return {};
 auto Wrapper=ImageModule->CreateImageWrapper(EImageFormat::JPEG);
 if(!Wrapper.IsValid()||!Wrapper->SetRaw(Pixels.GetData(),Pixels.Num()*sizeof(FColor),Width,Height,ERGBFormat::BGRA,8))return {};
 const auto& Compressed=Wrapper->GetCompressed(75);
 if(Compressed.Num()<4||Compressed.Num()>MaxJpegBytes)return {};
 TArray<uint8> Jpeg;Jpeg.Append(Compressed.GetData(),int32(Compressed.Num()));return Jpeg;
}
