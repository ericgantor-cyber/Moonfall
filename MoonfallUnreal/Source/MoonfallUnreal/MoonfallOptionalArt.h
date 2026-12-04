#pragma once
// Each call site's lambda has a distinct type, so packaged builds perform
// one immutable-package check per asset, without a global map or retained
// UObject. Editor builds recheck to allow assets imported during a session.
namespace MoonfallOptionalArt {
template<class Check>
bool PackageAvailable(Check Probe) {
#if WITH_EDITOR
 return Probe();
#else
 static const bool Available=Probe();
 return Available;
#endif
}
}
