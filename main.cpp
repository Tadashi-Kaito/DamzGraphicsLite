#include <mod/amlmod.h>
#include <mod/logger.h>

MYMOD(net.damz.graphicslite, DamzGraphicsLite, 0.1.0, DamzMods)
NEEDGAME(com.rockstargames.gtasa)

ON_MOD_PRELOAD()
{
    logger->SetTag("DamzGraphicsLite");
    logger->Info("DamzGraphicsLite loading (GTA SA Android arm64)");
}

ON_MOD_LOAD()
{
    const char* version = aml->GetAppVersionName();
    logger->Info("Loaded. Game version: %s", version ? version : "unknown");
    logger->Info("Graphics hooks are not enabled until verified for GTA SA 2.10.");
}
