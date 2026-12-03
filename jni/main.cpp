#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include <stdint.h>
#include <math.h>

MYMODCFG(local.dividadesangue, DividaDeSangue, 1.0, user)

struct CVector { float x, y, z; };
typedef uint8_t (*Bool1_t)(void*);
typedef void*   (*GetPad_t)(int);
typedef int     (*GetRef_t)(void*);
typedef void*   (*GetPedH_t)(int);
typedef void    (*ReqMdl_t)(int, int);
typedef void    (*ReqSpec_t)(int, const char*, int);
typedef void    (*LoadMdls_t)(bool);
typedef void*   (*PedNew_t)(uint32_t);
typedef void*   (*CivPedC_t)(void*, int, uint32_t);
typedef void    (*WorldAdd_t)(void*);
typedef void    (*Teleport_t)(void*, CVector, uint8_t);
typedef int     (*SetBlip_t)(int, CVector, uint32_t, int, char*);
typedef void    (*ClrBlip_t)(int);
typedef void    (*AddMsgQ_t)(const char*, uint16_t*, uint32_t, uint16_t, bool);
typedef void    (*Help_t)(const char*, uint16_t*, bool, bool, bool, unsigned);
typedef void    (*CamFix_t)(void*, const CVector*, const CVector*);
typedef void    (*CamNoEnt_t)(void*, const CVector*, int16_t, int);
typedef void    (*CamRest_t)(void*);
typedef void*   (*TaskNew_t)(unsigned);
typedef void*   (*GoToPt_t)(void*, int, const CVector*, float, float, bool, bool);
typedef void*   (*KillPed_t)(void*, void*, int, uint32_t, uint32_t, uint32_t, int);
typedef void*   (*Flee_t)(void*, void*, bool, float, int, int, float);
typedef void    (*SetTask_t)(void*, void*, int, bool);
typedef void    (*CtrlFight_t)(void*, void*, int8_t);

static Bool1_t IsAlive, GetMeleeAtk, HornDown;
static GetPad_t GetPad; static GetRef_t GetPedRef; static GetPedH_t GetPedH;
static ReqMdl_t ReqModel; static ReqSpec_t ReqSpecial; static LoadMdls_t LoadModels;
static PedNew_t PedNew; static CivPedC_t CivPedC; static WorldAdd_t WorldAdd; static Teleport_t Teleport;
static SetBlip_t SetCoordBlip; static ClrBlip_t ClearBlip;
static AddMsgQ_t AddMsgQ; static Help_t SetHelp;
static CamFix_t CamSetFixed; static CamNoEnt_t CamTakeNoEnt; static CamRest_t CamRestore;
static TaskNew_t TaskNew; static GoToPt_t GoToStandC; static KillPed_t KillPedC; static Flee_t FleeC;
static SetTask_t SetTask; static CtrlFight_t ControlFight;
static uint32_t* g_timeMs = nullptr;
static uint8_t *g_cam = nullptr, *g_players = nullptr;
static void** g_modelPtrs = nullptr;

static const CVector POS_GROVE = {2508.0f, -1670.0f, 13.5f};
static const CVector POS_MEET  = {2285.0f, -1645.0f, 14.8f};
static const CVector POS_WASH  = {1912.0f, -1776.0f, 13.5f};
static const CVector POS_IND   = {2235.0f, -2215.0f, 13.5f};

static int g_step = 0, g_line = 0, g_blip = -1;
static int g_sweetRef = 0, g_scoutRef = 0, g_marcusRef = 0, g_dwayneRef = 0;
static bool g_marcusSpared = false, g_playerAtkNow = false, g_wasAtk = false;
static void* g_lastPlayer = nullptr;
static uint32_t g_lastScan = 0, g_lineMs = 0, g_orderMs = 0, g_prevT = 0;
static uint32_t g_dwLastUpd = 0, g_dwDodge = 0, g_dwCounter = 0, g_dwBlock = 0, g_lastAtkMs = 0;
static float g_dwStamina = 100.0f;
static int g_spamCount = 0;

struct Line { const char* txt; uint32_t ms; };
static const Line CENA1[] = {
    {"SWEET: Temos um problema, mano.", 3000},
    {"CJ: Quando e que nao temos?", 2600},
    {"SWEET: Os Ballas estao sempre um passo a nossa frente.", 3600},
    {"CJ: Entao alguem esta falando demais.", 3000},
    {"SWEET: Exatamente. Quero saber quem esta abrindo a boca.", 3500},
    {"CJ: Vou descobrir.", 2400}
};
static const Line CENA2[] = {
    {"MARCUS: Merda... O que voce esta fazendo aqui?", 3000},
    {"CJ: Engracado. Eu ia perguntar a mesma coisa.", 3000},
    {"MARCUS: Nao e o que voce esta pensando.", 2800},
    {"CJ: Entao explica por que esta conversando com eles.", 3200},
    {"MARCUS: Cara, escuta...", 2200},
    {"CJ: Ei! Volta aqui!", 2400}
};
static const Line CENA3[] = {
    {"DWAYNE: Voce devia ter ficado em Grove Street.", 3000},
    {"CJ: E voce devia ter escolhido melhor seus amigos.", 3000},
    {"DWAYNE: Fala menos. Quero ver se luta tanto quanto fala.", 3400},
    {"CJ: Beleza. Vamos resolver isso.", 2600}
};
static const Line CENA4[] = {
    {"CJ: Agora voce vai falar.", 2600},
    {"MARCUS: Eu nao queria que ninguem se machucasse...", 3200},
    {"CJ: Entao por que entregou nossos movimentos?", 3000},
    {"MARCUS: Eu estava devendo dinheiro. Os Ballas ofereceram ajuda.", 3500},
    {"CJ: Voce colocou todo mundo em perigo por uma divida?", 3200},
    {"MARCUS: Eu sei... Fiz besteira.", 2600},
    {"CJ: Sweet vai querer ouvir isso pessoalmente.", 3200}
};
static const Line CENA5_A[] = {
    {"SWEET: Entao? Descobriu alguma coisa?", 2800},
    {"CJ: Encontramos nosso informante. Foi o Marcus.", 3200},
    {"SWEET: Aquele desgracado... Ele vai explicar tudo.", 3200},
    {"CJ: Da proxima vez que tentarem, vamos estar esperando.", 3400}
};
static const Line CENA5_B[] = {
    {"SWEET: Entao? Descobriu quem era?", 2800},
    {"CJ: Era o Marcus. Deixei ele ir embora, nao volta mais.", 3500},
    {"SWEET: Voce foi mole, CJ... Mas bom trabalho descobrindo.", 3400},
    {"CJ: Agora os Ballas nao tem mais vantagem.", 3000}
};

static void ToW(const char* s, uint16_t* w, int mx) {
    int i = 0; for(; s[i] && i < mx - 1; ++i) w[i] = (uint16_t)(uint8_t)s[i]; w[i] = 0;
}
static void Sub(const char* txt, uint32_t ms) { uint16_t w[128]; ToW(txt, w, 128); AddMsgQ("MSUB", w, ms, 0, false); }
static void Say(const char* txt) { uint16_t w[96]; ToW(txt, w, 96); SetHelp("DIVSG", w, true, false, false, 3500); }
static void GetPos(void* e, CVector* o) {
    uint8_t* m = *(uint8_t**)((uint8_t*)e + 0x14);
    const float* p = m ? (const float*)(m + 0x30) : (const float*)((uint8_t*)e + 4);
    o->x = p[0]; o->y = p[1]; o->z = p[2];
}
static inline float Dist2(const CVector& a, const CVector& b) {
    float dx = a.x-b.x, dy = a.y-b.y, dz = a.z-b.z; return dx*dx + dy*dy + dz*dz;
}
static void SetBlip(const CVector& p) {
    if(g_blip != -1) ClearBlip(g_blip);
    g_blip = SetCoordBlip(4, p, 0, 2, nullptr);
}
static void GivePrimary(void* p, void* t) {
    uint8_t* in = *(uint8_t**)((uint8_t*)p + 0x440);
    if(in && t) SetTask(in + 4, t, 3, false);
}
static void* SpawnNpc(int pedType, uint32_t model, const CVector& pos) {
    if(model == 270) {
        ReqSpecial(270, "sweet", 2);
        LoadModels(false);
        if(!g_modelPtrs[270]) { model = 107; ReqModel(107, 2); LoadModels(false); }
    } else {
        ReqModel((int)model, 2);
        LoadModels(false);
    }
    if(!g_modelPtrs[model]) return nullptr;
    void* p = PedNew(0x7CC); if(!p) return nullptr;
    CivPedC(p, pedType, model);
    *(CVector*)((uint8_t*)p + 4) = pos;
    WorldAdd(p);
    Teleport(p, pos, false);
    return p;
}
static void CutCam(const CVector& camPos, const CVector& lookPos) {
    CamSetFixed(g_cam, &camPos, &lookPos);
    CamTakeNoEnt(g_cam, &camPos, 2, 1);
}
static bool RunScene(const Line* arr, int count, uint32_t now, const CVector& cam, const CVector& look) {
    if(g_line == 0 && !g_lineMs) { CutCam(cam, look); Sub(arr[0].txt, arr[0].ms); g_lineMs = now; return false; }
    if(now - g_lineMs >= arr[g_line].ms) {
        ++g_line;
        if(g_line >= count) { CamRestore(g_cam); g_line = 0; g_lineMs = 0; return true; }
        Sub(arr[g_line].txt, arr[g_line].ms);
        g_lineMs = now;
    }
    return false;
}

DECL_HOOKv(BeHitWhileBlocking, void* self, void* victim, void* attacker, int8_t hitLvl, int8_t a4)
{
    BeHitWhileBlocking(self, victim, attacker, hitLvl, a4);
    if(!g_lastPlayer || !victim || attacker != g_lastPlayer) return;
    if(g_step == 8 && GetPedRef(victim) == g_dwayneRef && IsAlive(victim)) {
        g_dwStamina -= 10.0f; if(g_dwStamina < 0.0f) g_dwStamina = 0.0f;
        g_dwCounter = *g_timeMs + 950;
    }
}
DECL_HOOKv(ChooseAttackAI, void* self, void* ped)
{
    if(!g_lastPlayer || g_step != 8 || !ped || GetPedRef(ped) != g_dwayneRef || !IsAlive(ped)) {
        ChooseAttackAI(self, ped); return;
    }
    uint32_t now = *g_timeMs;
    float dt = (now > g_dwLastUpd) ? (float)(now - g_dwLastUpd) * 0.001f : 0.0f;
    if(dt > 1.0f) dt = 1.0f; g_dwLastUpd = now;
    g_dwStamina += ((now < g_dwBlock) ? -6.0f : (g_dwStamina < 25.0f ? 8.0f : 14.0f)) * dt;
    if(g_dwStamina > 100.0f) g_dwStamina = 100.0f; if(g_dwStamina < 0.0f) g_dwStamina = 0.0f;

    CVector dp, cp; GetPos(ped, &dp); GetPos(g_lastPlayer, &cp);
    float d2 = Dist2(dp, cp);
    uint32_t roll = (now ^ 0x5A17) % 100;

    if(now < g_dwCounter && g_dwStamina >= 14.0f && d2 <= 5.5f) {
        g_dwCounter = 0; g_dwStamina -= 14.0f;
        ControlFight(self, g_lastPlayer, (int8_t)(1 + (roll % 3))); return;
    }
    if(g_playerAtkNow && d2 <= 6.2f && g_dwStamina >= 12.0f) {
        int ch = (g_spamCount >= 3) ? 68 : 48;
        if((int)roll < ch) {
            if((roll & 1) && g_dwStamina >= 18.0f && now - g_dwDodge >= 1300) {
                float len = sqrtf(d2); if(len > 0.01f) {
                    float* vel = (float*)((uint8_t*)ped + 0x44);
                    float dx = (dp.x - cp.x)/len, dy = (dp.y - cp.y)/len;
                    vel[0] += (-dy * 0.12f) + dx * 0.06f; vel[1] += (dx * 0.12f) + dy * 0.06f;
                    g_dwStamina -= 18.0f; g_dwDodge = now;
                }
            } else { g_dwBlock = now + 750; ControlFight(self, g_lastPlayer, 4); }
            return;
        }
    }
    if(g_dwStamina < 22.0f) { g_dwBlock = now + 450; ControlFight(self, g_lastPlayer, 4); return; }
    g_dwStamina -= 12.0f;
    ControlFight(self, g_lastPlayer, (int8_t)(1 + (roll % 3)));
}

DECL_HOOKv(PlayerPed_ProcessControl, void* self)
{
    PlayerPed_ProcessControl(self);
    uint32_t now = *g_timeMs;
    if(self != g_lastPlayer || now < g_prevT) {
        g_lastPlayer = self; g_prevT = now; g_lastScan = now; g_step = 0; g_line = 0; g_lineMs = 0;
        g_blip = -1; g_sweetRef = g_scoutRef = g_marcusRef = g_dwayneRef = 0; g_marcusSpared = false;
        return;
    }
    g_prevT = now;
    void* pad = GetPad(0);
    g_playerAtkNow = pad && GetMeleeAtk(pad);
    if(g_playerAtkNow && !g_wasAtk) { g_spamCount = (now - g_lastAtkMs <= 950) ? g_spamCount + 1 : 1; g_lastAtkMs = now; }
    else if(now - g_lastAtkMs > 2200) g_spamCount = 0;
    g_wasAtk = g_playerAtkNow;

    if(g_step == 10 && pad && HornDown(pad) && !g_marcusSpared) {
        g_marcusSpared = true;
        void* m = GetPedH(g_marcusRef);
        if(m && IsAlive(m)) { void* t = TaskNew(0x80); if(t) { FleeC(t, self, true, 80.0f, 15000, 0, 0.0f); GivePrimary(m, t); } }
        Say("Voce deixou Marcus fugir. Volte para Grove Street.");
    }

    if(now - g_lastScan < 200) return;
    g_lastScan = now;
    CVector pPos; GetPos(self, &pPos);

    if(g_step == 0) {
        if(g_blip == -1) { SetBlip(POS_GROVE); Say("Divida de Sangue: Va ate Sweet em Grove Street."); }
        if(!g_sweetRef && Dist2(pPos, POS_GROVE) <= 2500.0f) {
            void* s = SpawnNpc(7, 270, POS_GROVE); if(s) g_sweetRef = GetPedRef(s);
        }
        if(Dist2(pPos, POS_GROVE) <= 36.0f) { g_step = 1; g_line = 0; g_lineMs = 0; ClearBlip(g_blip); g_blip = -1; }
    } else if(g_step == 1) {
        if(RunScene(CENA1, 6, now, {2504.0f, -1664.0f, 15.0f}, POS_GROVE)) {
            g_step = 2; SetBlip(POS_MEET); Say("Va ao ponto de encontro da Grove em Ganton.");
        }
    } else if(g_step == 2) {
        if(!g_scoutRef && Dist2(pPos, POS_MEET) <= 2500.0f) {
            void* s = SpawnNpc(7, 105, POS_MEET); if(s) g_scoutRef = GetPedRef(s);
        }
        if(Dist2(pPos, POS_MEET) <= 36.0f) { g_step = 3; g_line = 0; g_lineMs = 0; ClearBlip(g_blip); g_blip = -1; }
    } else if(g_step == 3) {
        static const Line INFO[] = {
            {"MEMBRO GROVE: Marcus foi visto com uns Ballas ontem.", 3200},
            {"CJ: Onde eles estavam?", 2200},
            {"MEMBRO GROVE: No lava-rapido abandonado em Idlewood.", 3200}
        };
        if(RunScene(INFO, 3, now, {2280.0f, -1640.0f, 16.5f}, POS_MEET)) {
            g_step = 4; SetBlip(POS_WASH); Say("Va ate o lava-rapido abandonado em Idlewood.");
        }
    } else if(g_step == 4) {
        if(!g_marcusRef && Dist2(pPos, POS_WASH) <= 3000.0f) {
            void* m = SpawnNpc(7, 106, POS_WASH); if(m) g_marcusRef = GetPedRef(m);
            void* b1 = SpawnNpc(8, 102, {POS_WASH.x + 2.0f, POS_WASH.y + 1.0f, POS_WASH.z});
            void* b2 = SpawnNpc(8, 103, {POS_WASH.x - 2.0f, POS_WASH.y + 1.5f, POS_WASH.z});
            if(b1) { void* t = TaskNew(0x90); if(t) { KillPedC(t, self, -1, 0, 0, 0, 1); GivePrimary(b1, t); } }
            if(b2) { void* t = TaskNew(0x90); if(t) { KillPedC(t, self, -1, 0, 0, 0, 1); GivePrimary(b2, t); } }
        }
        if(Dist2(pPos, POS_WASH) <= 100.0f) { g_step = 5; g_line = 0; g_lineMs = 0; ClearBlip(g_blip); g_blip = -1; }
    } else if(g_step == 5) {
        if(RunScene(CENA2, 6, now, {1906.0f, -1770.0f, 15.2f}, POS_WASH)) {
            void* m = GetPedH(g_marcusRef);
            if(m && IsAlive(m)) { void* t = TaskNew(0x80); if(t) { GoToStandC(t, 6, &POS_IND, 2.0f, 2.0f, false, false); GivePrimary(m, t); } }
            g_step = 6; SetBlip(POS_IND); Say("Persiga Marcus ate a area industrial!");
        }
    } else if(g_step == 6) {
        if(!g_dwayneRef && Dist2(pPos, POS_IND) <= 3000.0f) {
            void* m = GetPedH(g_marcusRef); if(m) Teleport(m, {POS_IND.x + 4.0f, POS_IND.y + 3.0f, POS_IND.z}, false);
            void* d = SpawnNpc(8, 104, POS_IND);
            if(d) { g_dwayneRef = GetPedRef(d); *(uint8_t*)((uint8_t*)d + 0x71C) = 6; }
        }
        if(Dist2(pPos, POS_IND) <= 64.0f) { g_step = 7; g_line = 0; g_lineMs = 0; ClearBlip(g_blip); g_blip = -1; }
    } else if(g_step == 7) {
        if(RunScene(CENA3, 4, now, {2229.0f, -2209.0f, 15.2f}, POS_IND)) {
            void* d = GetPedH(g_dwayneRef); g_dwStamina = 100.0f; g_dwLastUpd = now;
            if(d && IsAlive(d)) { void* t = TaskNew(0x90); if(t) { KillPedC(t, self, -1, 0, 0, 0, 1); GivePrimary(d, t); } }
            g_step = 8; Say("Derrote Dwayne no combate corpo a corpo!");
        }
    } else if(g_step == 8) {
        void* d = GetPedH(g_dwayneRef);
        if(!d || !IsAlive(d)) { g_step = 9; g_line = 0; g_lineMs = 0; }
    } else if(g_step == 9) {
        if(RunScene(CENA4, 7, now, {2231.0f, -2211.0f, 15.0f}, POS_IND)) {
            g_step = 10; SetBlip(POS_GROVE);
            Say("Volte a Grove Street com Marcus, ou buzine para deixa-lo ir.");
        }
    } else if(g_step == 10) {
        if(!g_marcusSpared && now - g_orderMs >= 1500) {
            g_orderMs = now;
            void* m = GetPedH(g_marcusRef);
            if(m && IsAlive(m)) { void* t = TaskNew(0x80); if(t) { GoToStandC(t, 6, &pPos, 3.0f, 2.0f, false, false); GivePrimary(m, t); } }
        }
        if(Dist2(pPos, POS_GROVE) <= 64.0f) { g_step = 11; g_line = 0; g_lineMs = 0; ClearBlip(g_blip); g_blip = -1; }
    } else if(g_step == 11) {
        const Line* fin = g_marcusSpared ? CENA5_B : CENA5_A;
        if(RunScene(fin, 4, now, {2504.0f, -1664.0f, 15.0f}, POS_GROVE)) {
            if(g_players) *(int32_t*)(g_players + 0xB8) += 2500;
            g_step = 12;
            Say("Missao concluida! +$2.500 e Respeito da Grove Street.");
        }
    }
}

#define SYM(v, t, n) if(!(v = (t)aml->GetSym(h, n))) return
extern "C" void OnModLoad()
{
    void* h = aml->GetLibHandle("libGTASA.so"); if(!h) return;
    SYM(IsAlive, Bool1_t, "_ZNK4CPed7IsAliveEv");
    SYM(GetPad, GetPad_t, "_ZN4CPad6GetPadEi");
    SYM(GetMeleeAtk, Bool1_t, "_ZN4CPad14GetMeleeAttackEv");
    SYM(HornDown, Bool1_t, "_ZN4CPad12HornJustDownEv");
    SYM(GetPedRef, GetRef_t, "_ZN6CPools9GetPedRefEP4CPed");
    SYM(GetPedH, GetPedH_t, "_ZN6CPools6GetPedEi");
    SYM(ReqModel, ReqMdl_t, "_ZN10CStreaming12RequestModelEii");
    SYM(ReqSpecial, ReqSpec_t, "_ZN10CStreaming19RequestSpecialModelEiPKci");
    SYM(LoadModels, LoadMdls_t, "_ZN10CStreaming22LoadAllRequestedModelsEb");
    SYM(PedNew, PedNew_t, "_ZN4CPednwEj");
    SYM(CivPedC, CivPedC_t, "_ZN12CCivilianPedC1E8ePedTypej");
    SYM(WorldAdd, WorldAdd_t, "_ZN6CWorld3AddEP7CEntity");
    SYM(Teleport, Teleport_t, "_ZN7CEntity8TeleportE7CVectorh");
    SYM(SetCoordBlip, SetBlip_t, "_ZN6CRadar12SetCoordBlipE9eBlipType7CVectorj12eBlipDisplayPc");
    SYM(ClearBlip, ClrBlip_t, "_ZN6CRadar9ClearBlipEi");
    SYM(AddMsgQ, AddMsgQ_t, "_ZN9CMessages15AddMessageJumpQEPKcPtjtb");
    SYM(SetHelp, Help_t, "_ZN4CHud14SetHelpMessageEPKcPtbbbj");
    SYM(CamSetFixed, CamFix_t, "_ZN7CCamera26SetCamPositionForFixedModeERK7CVectorS2_");
    SYM(CamTakeNoEnt, CamNoEnt_t, "_ZN7CCamera19TakeControlNoEntityERK7CVectorsi");
    SYM(CamRestore, CamRest_t, "_ZN7CCamera18RestoreWithJumpCutEv");
    SYM(TaskNew, TaskNew_t, "_ZN5CTasknwEj");
    SYM(GoToStandC, GoToPt_t, "_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb");
    SYM(KillPedC, KillPed_t, "_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");
    SYM(FleeC, Flee_t, "_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif");
    SYM(SetTask, SetTask_t, "_ZN12CTaskManager7SetTaskEP5CTaskib");
    SYM(ControlFight, CtrlFight_t, "_ZN16CTaskSimpleFight12ControlFightEP7CEntitya");
    SYM(g_timeMs, uint32_t*, "_ZN6CTimer22m_snTimeInMillisecondsE");
    SYM(g_cam, uint8_t*, "TheCamera");
    SYM(g_players, uint8_t*, "_ZN6CWorld7PlayersE");
    SYM(g_modelPtrs, void**, "_ZN10CModelInfo16ms_modelInfoPtrsE");
    HOOKSYM(BeHitWhileBlocking, h, "_ZN16CTaskSimpleFight18BeHitWhileBlockingEP4CPedS1_aa");
    HOOKSYM(ChooseAttackAI, h, "_ZN16CTaskSimpleFight14ChooseAttackAIEP4CPed");
    HOOKSYM(PlayerPed_ProcessControl, h, "_ZN10CPlayerPed14ProcessControlEv");
}
