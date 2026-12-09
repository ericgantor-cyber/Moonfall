#pragma once
#include "CoreMinimal.h"
class AActor;
// One explicitly requested world-only view from the resident's position.
// No desktop, viewport HUD, files, webcam, or continuous capture.
TArray<uint8> CaptureMoonfallGeminiScene(AActor* Resident);
