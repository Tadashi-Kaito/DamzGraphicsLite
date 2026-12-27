#include <mod/amlmod.h>
#include <mod/logger.h>

MYMOD(net.damz.graphicslite, DamzGraphicsLite, 0.1.0, DamzMods)
NEEDGAME(com.rockstargames.gtasa)

ON_MOD_PRELOAD()
{
    if(logger)
    {
        logger->SetTag("DamzGraphicsLite");
        logger->Info("DamzGraphicsLite loading (GTA SA Android arm64)");
    }
}

ON_MOD_LOAD()
{
    if(logger)
    {
        logger->Info("DamzGraphicsLite loaded.");
        logger->Info("Graphics hooks remain disabled until GTA SA 2.10 targets are verified.");
    }
}
