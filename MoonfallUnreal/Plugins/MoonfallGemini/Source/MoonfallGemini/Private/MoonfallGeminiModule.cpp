#include "Modules/ModuleManager.h"
class FMoonfallGeminiModule final : public IModuleInterface
{
public:
 bool SupportsDynamicReloading() override { return false; }
};
IMPLEMENT_MODULE(FMoonfallGeminiModule,MoonfallGemini)
