#pragma once
#include "CoreMinimal.h"
#include "HAL/PlatformMisc.h"

// A per-run loopback capability, never a Google credential. Default cloud
// mode becomes operational once the separately trusted bridge is configured.
inline FString MoonfallGoogleBridgeToken(){
 FString Token=FPlatformMisc::GetEnvironmentVariable(TEXT("MOONFALL_GEMINI_BRIDGE_TOKEN"));
 if(Token.Len()<32||Token.Len()>128)return {};
 for(TCHAR C:Token)if(!((C>='a'&&C<='z')||(C>='A'&&C<='Z')||(C>='0'&&C<='9')||C=='-'||C=='_'))return {};
 return Token;
}
