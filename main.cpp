// BillboardFinder (step 1): saves the names of the textures the game loads.
// GTA SA Android 2.00 (32-bit) + Android Mod Loader
#include <mod/amlmod.h>
#include <mod/logger.h>

#include <stdio.h>
#include <string.h>
#include <mutex>
#include <set>
#include <string>

MYMOD(net.billboard.finder, BillboardFinder, 1.0, Billboard)

struct RwTexture;

static FILE* g_list = nullptr;
static std::mutex g_lock;
static std::set<std::string> g_seen;

// Writes each texture name once
static void SaveName(const char* name)
{
    if (!name || !name[0] || !g_list) return;

    std::lock_guard<std::mutex> guard(g_lock);
    if (g_seen.insert(name).second)
    {
        fprintf(g_list, "%s\n", name);
        fflush(g_list);
    }
}

DECL_HOOK(RwTexture*, RwTextureRead, const char* name, const char* mask)
{
    SaveName(name);
    return RwTextureRead(name, mask);
}

DECL_HOOK(RwTexture*, GetTexture, const char* name)
{
    SaveName(name);
    return GetTexture(name);
}

// Android/data/<game package>/files/billboard_textures.txt
static std::string ListPath()
{
    char package[256] = "";
    FILE* f = fopen("/proc/self/cmdline", "r");
    if (f)
    {
        if (!fgets(package, sizeof(package), f)) package[0] = '\0';
        fclose(f);
    }
    if (!package[0]) strcpy(package, "com.rockstargames.gtasa");

    return std::string("/storage/emulated/0/Android/data/") + package +
           "/files/billboard_textures.txt";
}

extern "C" void OnModLoad()
{
    logger->SetTag("BillboardFinder");

    void* game = aml->GetLibHandle("libGTASA.so");
    if (!game)
    {
        logger->Error("libGTASA.so not found");
        return;
    }

    g_list = fopen(ListPath().c_str(), "w");
    if (!g_list)
    {
        logger->Error("Cannot create billboard_textures.txt");
        return;
    }

    auto addrRead = aml->GetSym(game, "_Z13RwTextureReadPKcS0_");
    auto addrGet = aml->GetSym(game, "_ZN22TextureDatabaseRuntime10GetTextureEPKc");

    fprintf(g_list, "# loaded. RwTextureRead: %s, GetTexture: %s\n",
            addrRead ? "OK" : "missing", addrGet ? "OK" : "missing");
    fflush(g_list);

    if (addrRead) { HOOK(RwTextureRead, addrRead); }
    if (addrGet) { HOOK(GetTexture, addrGet); }
}
