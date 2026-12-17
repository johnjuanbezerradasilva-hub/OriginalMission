#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <mod/amlmod.h>

MYMOD(net.user.characterminicutscenes, CharacterMiniCutscenes, 1.0, "CharacterMiniCutscenes")

struct Vec3 { float x, y, z; };
struct CMatrix { Vec3 right; uint32_t f; Vec3 up; uint32_t p1; Vec3 at; uint32_t p2; Vec3 pos; uint32_t p3; };
struct AnimRef { const char* blk; const char* name; };
struct CamShot { float a0, a1, d0, d1, h0, h1, fz; };
struct SceneDef {
    const char* label;
    AnimRef pAnim;
    int npcCnt, npcMdl[2], npcType[2];
    float ox[2], oy[2], yaw[2];
    AnimRef nAnim[2];
    uint32_t durMs;
    CamShot shot[2];
};

static constexpr int STREAM_ANIM = 25575, CHAR_N = 8, SCENES_N = 3;
static const SceneDef kScenes[CHAR_N][SCENES_N] = {
    // 0: CJ
    {
        {"CJ - Ajustando o bone", {"PED","IDLE_stance"}, 0,{0,0},{0,0},{0,0},{0,0},{0,0},{{"",""},{"",""}}, 5200, {{-25,25,2.3f,2.8f,1.3f,1.5f,.55f},{35,60,2.8f,3.8f,1.6f,2.1f,.45f}}},
        {"CJ - Observando os arredores", {"PED","IDLE_HBHB"}, 0,{0,0},{0,0},{0,0},{0,0},{0,0},{{"",""},{"",""}}, 5500, {{60,-20,3.2f,2.6f,1.8f,1.3f,.5f},{-35,-75,2.7f,4.2f,1.4f,2.2f,.45f}}},
        {"CJ - Conversando com parceiro", {"PED","IDLE_chat"}, 1,{105,0},{7,0},{0,0},{1.35f,0},{180,0},{{"GANGS","prtial_gngtlkA"},{"",""}}, 5800, {{70,45,3.1f,2.8f,1.2f,1.35f,.45f},{-60,-85,3.0f,3.9f,1.4f,1.9f,.45f}}}
    },
    // 1: Ryder
    {
        {"Ryder - Fumando", {"SMOKING","M_smklean_loop"}, 0,{0,0},{0,0},{0,0},{0,0},{0,0},{{"",""},{"",""}}, 5500, {{-20,15,2.4f,2.9f,1.2f,1.5f,.5f},{30,65,2.9f,3.9f,1.5f,2.0f,.45f}}},
        {"Ryder - Conversando com Grove", {"GANGS","prtial_gngtlkB"}, 1,{106,0},{7,0},{0,0},{1.4f,0},{180,0},{{"PED","IDLE_chat"},{"",""}}, 5600, {{80,55,3.2f,2.9f,1.3f,1.45f,.45f},{-75,-45,3.0f,4.0f,1.5f,2.1f,.45f}}},
        {"Ryder - Pose de rua", {"GANGS","leanIDLE"}, 0,{0,0},{0,0},{0,0},{0,0},{0,0},{{"",""},{"",""}}, 5200, {{15,-25,2.7f,2.3f,1.1f,1.4f,.45f},{-40,-80,2.5f,3.8f,1.4f,2.0f,.45f}}}
    },
    // 2: Big Smoke
    {
        {"Big Smoke - Comendo", {"FOOD","EAT_Burger"}, 0,{0,0},{0,0},{0,0},{0,0},{0,0},{{"",""},{"",""}}, 5600, {{-15,25,2.2f,2.8f,1.25f,1.45f,.5f},{40,75,2.8f,3.7f,1.5f,1.95f,.45f}}},
        {"Big Smoke - Conversando", {"PED","SEAT_idle"}, 1,{107,0},{7,0},{.9f,0},{1.2f,0},{210,0},{{"PED","IDLE_chat"},{"",""}}, 5600, {{65,35,3.1f,2.7f,1.1f,1.3f,.35f},{-45,-85,3.0f,4.1f,1.3f,1.9f,.4f}}},
        {"Big Smoke - Lanche na rua", {"FOOD","EAT_Pizza"}, 0,{0,0},{0,0},{0,0},{0,0},{0,0},{{"",""},{"",""}}, 5400, {{20,-20,2.5f,3.1f,1.3f,1.6f,.5f},{-30,-65,2.9f,3.8f,1.5f,2.1f,.45f}}}
    },
    // 3: Sweet
    {
        {"Sweet - Abracando membro da Grove", {"GANGS","hndshkfa_swt"}, 1,{105,0},{7,0},{0,0},{1.25f,0},{180,0},{{"GANGS","hndshkfa_swt"},{"",""}}, 5600, {{85,50,3.0f,2.6f,1.25f,1.4f,.45f},{-70,-95,2.8f,3.9f,1.5f,2.0f,.45f}}},
        {"Sweet - Conversando em grupo", {"GANGS","prtial_gngtlkA"}, 2,{105,106},{7,7},{-.95f,.95f},{1.25f,1.25f},{145,215},{{"PED","IDLE_chat"},{"GANGS","prtial_gngtlkC"}}, 5900, {{55,15,3.5f,3.1f,1.4f,1.55f,.45f},{-60,-20,3.2f,4.4f,1.7f,2.2f,.45f}}},
        {"Sweet - Cumprimentando CJ", {"GANGS","hndshkfa"}, 1,{0,0},{7,0},{0,0},{1.25f,0},{180,0},{{"GANGS","hndshkfa"},{"",""}}, 5500, {{-85,-45,3.0f,2.5f,1.25f,1.35f,.45f},{55,85,2.7f,3.8f,1.45f,1.95f,.45f}}}
    },
    // 4: Cesar Vialpando
    {
        {"Cesar - Pose lowrider", {"GANGS","leanIDLE"}, 0,{0,0},{0,0},{0,0},{0,0},{0,0},{{"",""},{"",""}}, 5200, {{-30,15,2.5f,3.0f,1.15f,1.45f,.45f},{25,60,2.9f,4.0f,1.5f,2.1f,.45f}}},
        {"Cesar - Conversando com CJ", {"GANGS","prtial_gngtlkC"}, 1,{0,0},{7,0},{0,0},{1.35f,0},{180,0},{{"PED","IDLE_chat"},{"",""}}, 5600, {{75,40,3.1f,2.7f,1.25f,1.4f,.45f},{-65,-95,2.9f,4.0f,1.45f,2.0f,.45f}}},
        {"Cesar - Observando", {"PED","IDLE_stance"}, 0,{0,0},{0,0},{0,0},{0,0},{0,0},{{"",""},{"",""}}, 5200, {{45,-15,3.2f,2.5f,1.6f,1.25f,.45f},{-25,-70,2.6f,3.9f,1.35f,2.0f,.45f}}}
    },
    // 5: OG Loc
    {
        {"OG Loc - Gestos de rapper", {"RAPPING","RAP_A_Loop"}, 0,{0,0},{0,0},{0,0},{0,0},{0,0},{{"",""},{"",""}}, 5600, {{-25,30,2.4f,2.9f,1.15f,1.45f,.45f},{40,85,2.8f,3.9f,1.45f,2.0f,.45f}}},
        {"OG Loc - Apresentacao", {"RAPPING","RAP_B_Loop"}, 1,{105,0},{7,0},{.8f,0},{1.8f,0},{200,0},{{"DANCING","bd_clap"},{"",""}}, 5800, {{60,10,3.2f,2.6f,1.2f,1.35f,.45f},{-55,-90,2.9f,4.1f,1.5f,2.15f,.45f}}},
        {"OG Loc - Dancando", {"DANCING","dnce_M_a"}, 0,{0,0},{0,0},{0,0},{0,0},{0,0},{{"",""},{"",""}}, 5600, {{30,-35,2.8f,2.3f,1.2f,1.45f,.45f},{-45,-95,2.7f,3.9f,1.45f,2.1f,.45f}}}
    },
    // 6: Grove Street Families
    {
        {"Grove - Cumprimentando membro", {"GANGS","hndshkfa"}, 1,{106,0},{7,0},{0,0},{1.25f,0},{180,0},{{"GANGS","hndshkfa"},{"",""}}, 5500, {{80,45,3.0f,2.6f,1.25f,1.4f,.45f},{-70,-95,2.9f,3.9f,1.5f,2.0f,.45f}}},
        {"Grove - Conversa em grupo", {"GANGS","prtial_gngtlkA"}, 2,{105,107},{7,7},{-.9f,.9f},{1.25f,1.25f},{145,215},{{"PED","IDLE_chat"},{"GANGS","prtial_gngtlkB"}}, 5800, {{60,20,3.5f,3.0f,1.4f,1.55f,.45f},{-55,-15,3.2f,4.3f,1.65f,2.2f,.45f}}},
        {"Grove - Sentado na calcada", {"PED","SEAT_idle"}, 0,{0,0},{0,0},{0,0},{0,0},{0,0},{{"",""},{"",""}}, 5300, {{-25,20,2.6f,3.1f,.95f,1.25f,.3f},{35,75,3.0f,4.0f,1.25f,1.85f,.35f}}}
    },
    // 7: Ballas
    {
        {"Ballas - Conversando", {"GANGS","prtial_gngtlkC"}, 1,{103,0},{8,0},{0,0},{1.35f,0},{180,0},{{"PED","IDLE_chat"},{"",""}}, 5600, {{75,45,3.1f,2.8f,1.25f,1.4f,.45f},{-70,-95,2.9f,4.0f,1.5f,2.0f,.45f}}},
        {"Ballas - Reunidos na esquina", {"GANGS","prtial_gngtlkB"}, 2,{102,104},{8,8},{-.95f,.95f},{1.25f,1.25f},{145,215},{{"PED","IDLE_chat"},{"GANGS","leanIDLE"}}, 5900, {{55,15,3.5f,3.1f,1.4f,1.55f,.45f},{-60,-20,3.2f,4.4f,1.7f,2.2f,.45f}}},
        {"Ballas - Encostado e fumando", {"SMOKING","M_smklean_loop"}, 0,{0,0},{0,0},{0,0},{0,0},{0,0},{{"",""},{"",""}}, 5500, {{-20,20,2.5f,3.0f,1.2f,1.5f,.48f},{35,75,2.9f,4.0f,1.5f,2.05f,.45f}}}
    }
};

// Ponteiros de funções e globais (libGTASA.so v2.00 armeabi-v7a)
static void* (*fnFindPlayer)(int) = nullptr;
static bool  (*fnIsAlive)(void*) = nullptr;
static bool  (*fnOnMission)() = nullptr;
static void* (*fnGetPad)(int) = nullptr;
static void  (*fnPadClear)(void*, bool, bool) = nullptr;
static void  (*fnWideOn)() = nullptr, (*fnWideOff)() = nullptr;
static void  (*fnWorldAdd)(void*) = nullptr, (*fnWorldDel)(void*) = nullptr;
static float (*fnGroundZ)(float, float, float, bool*, void**) = nullptr;
static bool  (*fnLOSClear)(const Vec3&, const Vec3&, bool, bool, bool, bool, bool, bool, bool) = nullptr;
static void  (*fnReqModel)(int, int) = nullptr;
static void  (*fnLoadAll)(bool) = nullptr;
static void  (*fnSetDeletable)(int) = nullptr;
static int   (*fnAnimBlkIdx)(const char*) = nullptr;
static void* (*fnAnimBlk)(const char*) = nullptr;
static void  (*fnAddRef)(int) = nullptr, (*fnRemRef)(int) = nullptr;
static void* (*fnGetAnim)(const char*, const void*) = nullptr;
static void* (*fnBlendAnim)(void*, void*, int, float) = nullptr;
static void* (*fnPedNew)(unsigned int) = nullptr;
static void  (*fnPedDel)(void*) = nullptr;
static void  (*fnCivCtor)(void*, int, unsigned int) = nullptr;
static void  (*fnHelp)(const char*, uint16_t*, bool, bool, bool, uint32_t) = nullptr;

static uint32_t* pTimeMs = nullptr;
static uint8_t*  pStreamInfo = nullptr;
static bool*     pGangWarMission = nullptr;
static void (*orig_PlayerProc)(void*) = nullptr;
static void (*orig_CamProc)(void*) = nullptr;

// Estado
static int      g_lastMdl = -1, g_char = -1, g_scene = 0, g_npcMdl[2] = {-1,-1}, g_blk[8], g_blkCnt = 0;
static int      g_lastScene[CHAR_N] = {-1,-1,-1,-1,-1,-1,-1,-1};
static bool     g_init = false, g_playing = false;
static uint32_t g_startMs = 0, g_lastMs = 0;
static Vec3     g_pos = {0,0,0};
static float    g_yaw = 0, g_camDist = 3.0f;
static void*    g_npc[2] = {nullptr, nullptr};

static inline float Clamp(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float Lerp(float a, float b, float t) { return a + (b - a) * t; }
static inline float Smooth(float e0, float e1, float x) { float t = Clamp((x - e0) / (e1 - e0), 0, 1); return t * t * (3 - 2 * t); }
static inline Vec3  Add(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline Vec3  Sub(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline Vec3  Mul(Vec3 v, float s) { return {v.x * s, v.y * s, v.z * s}; }
static inline float Len(Vec3 v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }
static inline Vec3  Norm(Vec3 v) { float l = Len(v); return l < 1e-4f ? Vec3{0,1,0} : Mul(v, 1.f / l); }
static inline Vec3  Cross(Vec3 a, Vec3 b) { return {a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x}; }

static int CharFromModel(int m) {
    if (m == 0) return 0; if (m == 271) return 1; if (m == 269) return 2;
    if (m == 270) return 3; if (m == 292) return 4; if (m == 293) return 5;
    if (m >= 105 && m <= 107) return 6; if (m >= 102 && m <= 104) return 7;
    return -1;
}

static bool IsLoaded(int id) { return pStreamInfo && id >= 0 && pStreamInfo[id * 20 + 0x10] == 1; }
static bool LoadModel(int id) {
    if (!fnReqModel || !fnLoadAll || id < 0) return false;
    if (!IsLoaded(id)) { fnReqModel(id, 0); fnLoadAll(false); }
    return IsLoaded(id);
}

static Vec3 GetPos(void* e) { CMatrix* m = *(CMatrix**)((uintptr_t)e + 0x14); return m ? m->pos : *(Vec3*)((uintptr_t)e + 0x04); }
static float GetYaw(void* e) { CMatrix* m = *(CMatrix**)((uintptr_t)e + 0x14); return m ? atan2f(-m->up.x, m->up.y) : 0.f; }
static void SetPosYaw(void* e, Vec3 p, float y) {
    CMatrix* m = *(CMatrix**)((uintptr_t)e + 0x14);
    if (!m) { *(Vec3*)((uintptr_t)e + 0x04) = p; return; }
    float c = cosf(y), s = sinf(y);
    m->right = {c, s, 0}; m->up = {-s, c, 0}; m->at = {0, 0, 1}; m->pos = p;
}

static void PlayAnim(void* ped, AnimRef a) {
    if (!ped || !a.blk[0] || !a.name[0] || !fnAnimBlkIdx || !fnAnimBlk || !fnGetAnim || !fnBlendAnim) return;
    void* clump = *(void**)((uintptr_t)ped + 0x18);
    if (!clump) return;
    int idx = fnAnimBlkIdx(a.blk);
    if (idx < 0) return;
    if (strcmp(a.blk, "PED") != 0 && strcmp(a.blk, "ped") != 0) {
        int sid = STREAM_ANIM + idx;
        if (!IsLoaded(sid) && fnReqModel && fnLoadAll) { fnReqModel(sid, 4); fnLoadAll(false); }
        if (fnAddRef) {
            fnAddRef(idx);
            bool seen = false;
            for (int i = 0; i < g_blkCnt; i++) if (g_blk[i] == idx) seen = true;
            if (!seen && g_blkCnt < 8) g_blk[g_blkCnt++] = idx;
        }
    }
    void* blk = fnAnimBlk(a.blk);
    void* h = blk ? fnGetAnim(a.name, blk) : nullptr;
    if (h) fnBlendAnim(clump, h, 0x02, 4.0f);
}

static bool OnMission() { return (fnOnMission && fnOnMission()) || (pGangWarMission && *pGangWarMission); }

static void StopScene() {
    if (!g_playing) return;
    for (int i = 0; i < 2; i++) {
        if (g_npc[i]) { if (fnWorldDel) fnWorldDel(g_npc[i]); if (fnPedDel) fnPedDel(g_npc[i]); g_npc[i] = nullptr; }
        if (g_npcMdl[i] >= 0 && fnSetDeletable) { fnSetDeletable(g_npcMdl[i]); g_npcMdl[i] = -1; }
    }
    if (fnRemRef) for (int i = 0; i < g_blkCnt; i++) fnRemRef(g_blk[i]);
    g_blkCnt = 0;
    if (fnWideOff) fnWideOff();
    g_playing = false; g_char = -1;
}

static void StartScene(void* pl, int cg) {
    uint32_t now = *pTimeMs;
    if (g_playing || (g_lastMs && now - g_lastMs < 1000)) return;
    int pick = rand() % SCENES_N;
    if (pick == g_lastScene[cg]) pick = (pick + 1 + rand() % (SCENES_N - 1)) % SCENES_N;
    g_lastScene[cg] = pick;
    const SceneDef& sc = kScenes[cg][pick];

    g_pos = GetPos(pl); g_yaw = GetYaw(pl);
    g_char = cg; g_scene = pick; g_startMs = g_lastMs = now;
    g_camDist = sc.shot[0].d0; g_playing = true;

    if (fnWideOn) fnWideOn();
    if (fnHelp) fnHelp(sc.label, nullptr, true, false, false, 0);
    PlayAnim(pl, sc.pAnim);

    if (fnPedNew && fnCivCtor && fnWorldAdd) {
        float c = cosf(g_yaw), s = sinf(g_yaw);
        for (int i = 0; i < sc.npcCnt && i < 2; i++) {
            if (!LoadModel(sc.npcMdl[i])) continue;
            void* n = fnPedNew(0x7CC);
            if (!n) continue;
            fnCivCtor(n, sc.npcType[i], (unsigned int)sc.npcMdl[i]);
            Vec3 np = {g_pos.x + sc.ox[i]*c - sc.oy[i]*s, g_pos.y + sc.ox[i]*s + sc.oy[i]*c, g_pos.z};
            if (fnGroundZ) { bool ok = false; float gz = fnGroundZ(np.x, np.y, np.z + 2.f, &ok, nullptr); if (ok) np.z = gz + 1.f; }
            SetPosYaw(n, np, g_yaw + sc.yaw[i] * 0.01745329f);
            fnWorldAdd(n);
            PlayAnim(n, sc.nAnim[i]);
            g_npc[i] = n; g_npcMdl[i] = sc.npcMdl[i];
        }
    }
}

static void Hook_PlayerProc(void* self) {
    orig_PlayerProc(self);
    if (!self || !pTimeMs) return;
    int mdl = *(uint16_t*)((uintptr_t)self + 0x26);
    bool alive = fnIsAlive ? fnIsAlive(self) : (*(float*)((uintptr_t)self + 0x544) > 0.f);
    void* veh = *(void**)((uintptr_t)self + 0x590);

    if (!g_init) { g_init = true; g_lastMdl = mdl; srand(*pTimeMs); return; }

    if (g_playing) {
        const SceneDef& sc = kScenes[g_char][g_scene];
        if (!alive || veh || OnMission() || (*pTimeMs - g_startMs) >= sc.durMs || mdl != g_lastMdl) {
            StopScene(); g_lastMdl = mdl; return;
        }
        if (fnGetPad && fnPadClear) if (void* pad = fnGetPad(0)) fnPadClear(pad, false, false);
        return;
    }

    if (mdl != g_lastMdl) {
        g_lastMdl = mdl;
        int cg = CharFromModel(mdl);
        if (cg >= 0 && alive && !veh && !OnMission()) StartScene(self, cg);
    }
}

static void Hook_CamProc(void* cam) {
    orig_CamProc(cam);
    if (!g_playing || !cam || !pTimeMs || !fnFindPlayer || !fnFindPlayer(-1)) return;
    const SceneDef& sc = kScenes[g_char][g_scene];
    uint32_t el = *pTimeMs - g_startMs;
    if (el >= sc.durMs) return;

    float t = Clamp((float)el / (float)sc.durMs, 0.f, 1.f);
    int si = t < 0.52f ? 0 : 1;
    float st = si == 0 ? Smooth(0.f, 0.52f, t) : Smooth(0.52f, 1.f, t);
    const CamShot& sh = sc.shot[si];

    float ang = g_yaw + Lerp(sh.a0, sh.a1, st) * 0.01745329f;
    float dst = Lerp(sh.d0, sh.d1, st);
    Vec3 foc = {g_pos.x, g_pos.y, g_pos.z + sh.fz};
    Vec3 pos = {foc.x + sinf(ang) * dst, foc.y + cosf(ang) * dst, foc.z + Lerp(sh.h0, sh.h1, st)};

    if (fnLOSClear) {
        Vec3 ray = Sub(pos, foc); float full = Len(ray);
        if (full > 0.6f && !fnLOSClear(foc, pos, true, false, false, true, false, false, true)) {
            Vec3 dir = Mul(ray, 1.f / full); float lo = 0.5f, hi = full;
            for (int i = 0; i < 6; i++) {
                float mid = 0.5f * (lo + hi);
                if (fnLOSClear(foc, Add(foc, Mul(dir, mid)), true, false, false, true, false, false, true)) lo = mid; else hi = mid;
            }
            g_camDist = Lerp(g_camDist, Clamp(lo - 0.3f, 0.9f, full), 0.25f);
            pos = Add(foc, Mul(dir, g_camDist));
        } else g_camDist = Lerp(g_camDist, full, 0.15f);
    }

    Vec3 front = Norm(Sub(foc, pos));
    Vec3 right = Norm(Cross(front, {0, 0, 1}));
    *(Vec3*)((uintptr_t)cam + 0x168) = front;
    *(Vec3*)((uintptr_t)cam + 0x174) = pos;
    *(Vec3*)((uintptr_t)cam + 0x18C) = Norm(Cross(right, front));
}

#define SYM(var, name) *(void**)&(var) = (void*)aml->GetSym(h, name)

extern "C" void OnModLoad() {
    void* h = (void*)aml->GetLib("libGTASA.so");
    if (!h) return;
    SYM(fnFindPlayer, "_Z13FindPlayerPedi");
    SYM(fnIsAlive, "_ZNK4CPed7IsAliveEv");
    SYM(fnOnMission, "_ZN11CTheScripts18IsPlayerOnAMissionEv");
    SYM(fnGetPad, "_ZN4CPad6GetPadEi");
    SYM(fnPadClear, "_ZN4CPad5ClearEbb");
    SYM(fnWideOn, "_ZN7CCamera15SetWideScreenOnEv");
    SYM(fnWideOff, "_ZN7CCamera16SetWideScreenOffEv");
    SYM(fnWorldAdd, "_ZN6CWorld3AddEP7CEntity");
    SYM(fnWorldDel, "_ZN6CWorld6RemoveEP7CEntity");
    SYM(fnGroundZ, "_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
    SYM(fnLOSClear, "_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
    SYM(fnReqModel, "_ZN10CStreaming12RequestModelEii");
    SYM(fnLoadAll, "_ZN10CStreaming22LoadAllRequestedModelsEb");
    SYM(fnSetDeletable, "_ZN10CStreaming19SetModelIsDeletableEi");
    SYM(fnAnimBlkIdx, "_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
    SYM(fnAnimBlk, "_ZN12CAnimManager17GetAnimationBlockEPKc");
    SYM(fnAddRef, "_ZN12CAnimManager15AddAnimBlockRefEi");
    SYM(fnRemRef, "_ZN12CAnimManager18RemoveAnimBlockRefEi");
    SYM(fnGetAnim, "_ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock");
    SYM(fnBlendAnim, "_ZN12CAnimManager14BlendAnimationEP7RpClumpP19CAnimBlendHierarchyif");
    SYM(fnPedNew, "_ZN4CPednwEj");
    SYM(fnPedDel, "_ZN4CPeddlEPv");
    SYM(fnCivCtor, "_ZN12CCivilianPedC1E8ePedTypej");
    SYM(fnHelp, "_ZN4CHud14SetHelpMessageEPKcPtbbbj");
    SYM(pTimeMs, "_ZN6CTimer22m_snTimeInMillisecondsE");
    SYM(pStreamInfo, "_ZN10CStreaming16ms_aInfoForModelE");
    SYM(pGangWarMission, "_ZN9CGangWars19bIsPlayerOnAMissionE");

    if (void* p = (void*)aml->GetSym(h, "_ZN10CPlayerPed14ProcessControlEv"))
        aml->Hook(p, (void*)Hook_PlayerProc, (void**)&orig_PlayerProc);
    if (void* c = (void*)aml->GetSym(h, "_ZN4CCam7ProcessEv"))
        aml->Hook(c, (void*)Hook_CamProc, (void**)&orig_CamProc);
}
