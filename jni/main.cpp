#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include <stdint.h>

MYMODCFG(local.sanguedefamilia, SangueDeFamilia, 1.0, user)

struct CVector { float x, y, z; };
typedef uint8_t (*Bool1_t)(void*);
typedef void*   (*GetPad_t)(int);
typedef int     (*GetRef_t)(void*);
typedef void*   (*GetPedH_t)(int);
typedef void    (*ReqMdl_t)(int, int);
typedef void    (*LoadMdls_t)(bool);
typedef void*   (*AddPed_t)(int, uint32_t, const CVector*, bool);
typedef void    (*SetClk_t)(uint8_t, uint8_t, uint8_t);
typedef int     (*SetBlip_t)(int, CVector, uint32_t, int, char*);
typedef void    (*ClrBlip_t)(int);
typedef void    (*AddMsgQ_t)(const char*, uint16_t*, uint32_t, uint16_t, bool);
typedef void    (*Help_t)(const char*, uint16_t*, bool, bool, bool, unsigned);
typedef void*   (*TaskNew_t)(unsigned);
typedef void*   (*GoToPt_t)(void*, int, const CVector*, float, float, bool, bool);
typedef void*   (*KillPed_t)(void*, void*, int, uint32_t, uint32_t, uint32_t, int);
typedef void*   (*EnterPas_t)(void*, void*, int, bool);
typedef void*   (*DriveBy_t)(void*, void*, const float*, float, int8_t, int8_t, bool);
typedef void    (*SetTask_t)(void*, void*, int, bool);

static Bool1_t IsAlive, HornDown; static GetPad_t GetPad;
static GetRef_t GetPedRef; static GetPedH_t GetPedH;
static ReqMdl_t ReqModel; static LoadMdls_t LoadModels; static AddPed_t PopAddPed;
static SetClk_t SetGameClock;
static SetBlip_t SetCoordBlip; static ClrBlip_t ClearBlip;
static AddMsgQ_t AddMsgQ; static Help_t SetHelp;
static TaskNew_t TaskNew; static GoToPt_t GoToStandC; static KillPed_t KillPedC;
static EnterPas_t EnterPasC; static DriveBy_t DriveByC; static SetTask_t SetTask;
static uint32_t* g_timeMs = nullptr; static uint8_t* g_players = nullptr; static void** g_modelPtrs = nullptr;

static const CVector POS_PIER   = {-2240.0f,  2375.0f,  5.0f};
static const CVector POS_HIDE   = {-2445.0f,  2245.0f,  4.9f};
static const CVector POS_MARCUS = {-2455.0f,  2255.0f,  4.9f};
static const CVector POS_BRIDGE = {-2560.0f,  2120.0f, 24.0f};
static const CVector POS_HOSP   = { 2025.0f, -1415.0f, 17.0f};

// 0=ir Pier, 1=seguir Batedor, 2=limpar Esconderijo, 3=resgatar Marcus,
// 4=Ponte/Kane, 5=ir Hospital Jefferson, 6=concluida (pos-missao Bayside)
static int g_step = 0, g_blip = -1, g_scoutRef = 0, g_marcusRef = 0, g_kaneRef = 0;
static int g_guards[7] = {0}, g_guardCount = 4;
static bool g_stealth = true, g_kaneDead = false;
static void* g_lastPlayer = nullptr;
static uint32_t g_lastScan = 0, g_orderMs = 0, g_dbyMs = 0, g_failMs = 0, g_prevT = 0;

static void ToW(const char* s, uint16_t* w, int mx) {
    int i = 0; for(; s[i] && i < mx - 1; ++i) w[i] = (uint16_t)(uint8_t)s[i]; w[i] = 0;
}
static void Sub(const char* txt, uint32_t ms = 3600) { uint16_t w[140]; ToW(txt, w, 140); AddMsgQ(nullptr, w, ms, 0, false); }
static void Say(const char* txt) { uint16_t w[128]; ToW(txt, w, 128); SetHelp("SGFAM", w, true, false, false, 3600); }
static void GetPos(void* e, CVector* o) {
    uint8_t* m = *(uint8_t**)((uint8_t*)e + 0x14);
    const float* p = m ? (const float*)(m + 0x30) : (const float*)((uint8_t*)e + 4);
    o->x = p[0]; o->y = p[1]; o->z = p[2];
}
static inline float Dist2(const CVector& a, const CVector& b) {
    float dx = a.x-b.x, dy = a.y-b.y, dz = a.z-b.z; return dx*dx + dy*dy + dz*dz;
}
static inline uint8_t* Veh(void* p) { return *(uint8_t**)((uint8_t*)p + 0x590); }
static inline void* Pas(uint8_t* v, int i) { return *(void**)(v + 0x468 + 4*i); }
static void SetBlip(const CVector& p) { if(g_blip != -1) ClearBlip(g_blip); g_blip = SetCoordBlip(4, p, 0, 2, nullptr); }
static void GivePrimary(void* p, void* t) { uint8_t* in = *(uint8_t**)((uint8_t*)p + 0x440); if(in && t) SetTask(in + 4, t, 3, false); }

static void* SpawnSafe(int pedType, uint32_t model, const CVector& pos) {
    if(!g_modelPtrs[model]) { ReqModel((int)model, 2); LoadModels(false); }
    if(!g_modelPtrs[model]) return nullptr;
    return PopAddPed(pedType, model, &pos, false);
}
static int CountAlive(int* refs, int n) {
    int c = 0;
    for(int i = 0; i < n; ++i) if(refs[i]) { void* p = GetPedH(refs[i]); if(p && IsAlive(p)) ++c; else refs[i] = 0; }
    return c;
}
static void ResetMission() {
    if(g_blip != -1) { ClearBlip(g_blip); g_blip = -1; }
    g_step = 0; g_scoutRef = 0; g_marcusRef = 0; g_kaneRef = 0;
    g_stealth = true; g_guardCount = 4; g_failMs = 0;
    for(int i = 0; i < 7; ++i) g_guards[i] = 0;
}

DECL_HOOKv(PlayerPed_ProcessControl, void* self)
{
    PlayerPed_ProcessControl(self);
    uint32_t now = *g_timeMs;
    if(self != g_lastPlayer || now < g_prevT) {
        g_lastPlayer = self; g_prevT = now; g_lastScan = now; ResetMission(); return;
    }
    g_prevT = now;
    if(now - g_lastScan < 250) return;
    g_lastScan = now;
    if(g_failMs) { if(now >= g_failMs) ResetMission(); return; }

    CVector pPos; GetPos(self, &pPos);

    if(g_step == 0) {
        if(g_blip == -1) { SetBlip(POS_PIER); Say("Sangue de Familia: Va ate o cais de Bayside."); }
        if(Dist2(pPos, POS_PIER) <= 64.0f) {
            SetGameClock(23, 0, 0);
            Sub("PESCADOR: Uma van preta dos Ballas levou o Marcus pro galpao. Segue aquele batedor!");
            void* sc = SpawnSafe(7, 102, {POS_PIER.x - 18.0f, POS_PIER.y - 12.0f, POS_PIER.z});
            if(sc) {
                g_scoutRef = GetPedRef(sc);
                void* t = TaskNew(0x80); if(t) { GoToStandC(t, 4, &POS_HIDE, 2.5f, 2.0f, false, false); GivePrimary(sc, t); }
            }
            g_step = 1; g_stealth = true; SetBlip(POS_HIDE);
            Say("Ato 1: Siga o batedor Ballas sem chegar perto demais!");
        }
    } else if(g_step == 1) {
        void* sc = GetPedH(g_scoutRef);
        if(sc && IsAlive(sc)) {
            CVector sPos; GetPos(sc, &sPos);
            if(g_stealth && Dist2(pPos, sPos) <= 100.0f) {
                g_stealth = false;
                Sub("BATEDOR: E o CJ! Avisem o Kane no esconderijo!");
                void* t = TaskNew(0x80); if(t) { GoToStandC(t, 6, &POS_HIDE, 2.5f, 2.0f, false, false); GivePrimary(sc, t); }
            }
        }
        if(Dist2(pPos, POS_HIDE) <= 1600.0f) {
            g_guardCount = g_stealth ? 4 : 7;
            void* m = SpawnSafe(8, 106, POS_MARCUS);
            if(m) { *(float*)((uint8_t*)m + 0x544) = g_stealth ? 100.0f : 55.0f; g_marcusRef = GetPedRef(m); }
            for(int i = 0; i < g_guardCount; ++i) {
                CVector gp = {POS_HIDE.x + (i - 2.0f) * 2.5f, POS_HIDE.y + (i & 1 ? 3.0f : -2.5f), POS_HIDE.z};
                void* b = SpawnSafe(7, (uint32_t)(102 + (i % 3)), gp);
                if(b) { g_guards[i] = GetPedRef(b); void* t = TaskNew(0x90); if(t) { KillPedC(t, self, -1, 0, 0, 0, 1); GivePrimary(b, t); } }
            }
            g_step = 2; Say(g_stealth ? "Ato 2 (Stealth): Elimine os guardas!" : "Ato 2 (Assalto): Todos em alerta!");
        }
    } else if(g_step == 2) {
        void* m = GetPedH(g_marcusRef);
        if(!m || !IsAlive(m)) { Say("Missao falhou: Marcus morreu!"); g_failMs = now + 4000; return; }
        if(CountAlive(g_guards, g_guardCount) == 0) {
            g_step = 3; SetBlip(POS_MARCUS); Say("Esconderijo limpo! Resgate Marcus.");
        }
    } else if(g_step == 3) {
        void* m = GetPedH(g_marcusRef);
        if(!m || !IsAlive(m)) { Say("Missao falhou: Marcus morreu!"); g_failMs = now + 4000; return; }
        CVector mPos; GetPos(m, &mPos);
        if(Dist2(pPos, mPos) <= 25.0f) {
            Sub("MARCUS: Meu caderno ta no bolso... Mas arrancaram a pagina do informante dos Families!", 4000);
            void* k = SpawnSafe(7, 104, POS_BRIDGE);
            if(k) { g_kaneRef = GetPedRef(k); *(float*)((uint8_t*)k + 0x544) = 150.0f; }
            for(int i = 0; i < 4; ++i) {
                CVector kp = {POS_BRIDGE.x + (i - 1.5f) * 3.0f, POS_BRIDGE.y + 3.0f, POS_BRIDGE.z};
                void* b = SpawnSafe(7, (uint32_t)(102 + (i % 3)), kp);
                if(b) { void* t = TaskNew(0x90); if(t) { KillPedC(t, self, -1, 0, 0, 0, 1); GivePrimary(b, t); } }
            }
            g_step = 4; SetBlip(POS_BRIDGE);
            Say("Ato 3: Pegue um carro com Marcus e atravesse a ponte de Bayside!");
        }
    } else if(g_step == 4 || g_step == 5) {
        void* m = GetPedH(g_marcusRef);
        if(!m || !IsAlive(m)) { Say("Missao falhou: Marcus morreu!"); g_failMs = now + 4000; return; }
        uint8_t* pv = Veh(self);
        if(now - g_orderMs >= 1600) {
            g_orderMs = now;
            if(pv && Veh(m) != pv) {
                int s = !Pas(pv, 0) ? 0 : (!Pas(pv, 1) ? 1 : 2);
                void* t = TaskNew(0x80); if(t) { EnterPasC(t, pv, s, false); GivePrimary(m, t); }
            } else if(!pv) {
                void* t = TaskNew(0x80); if(t) { GoToStandC(t, 4, &pPos, 2.5f, 2.0f, false, false); GivePrimary(m, t); }
            }
        }
        if(g_step == 4) {
            void* k = GetPedH(g_kaneRef);
            if(k && IsAlive(k)) {
                if(Dist2(pPos, POS_BRIDGE) <= 900.0f) {
                    Sub("KANE: Achou que iamos ficar so naquela esquina? A costa e nossa agora, Johnson!", 3800);
                    void* t = TaskNew(0x90); if(t) { KillPedC(t, self, -1, 0, 0, 0, 1); GivePrimary(k, t); }
                    if(pv && Veh(m) == pv && now - g_dbyMs >= 3000) {
                        g_dbyMs = now;
                        void* dt = TaskNew(0x80); if(dt) { DriveByC(dt, k, nullptr, 80.0f, 90, 4, true); GivePrimary(m, dt); }
                    }
                    void* pad = GetPad(0);
                    if(pad && HornDown(pad)) { g_kaneDead = false; g_step = 5; SetBlip(POS_HOSP); Say("Voce deixou Kane viver! Siga para o Hospital de Jefferson."); }
                } else if(pPos.y < 1900.0f) {
                    g_kaneDead = false; g_step = 5; SetBlip(POS_HOSP); Say("Voce passou pelo bloqueio! Leve Marcus ao Hospital de Jefferson.");
                }
            } else {
                g_kaneDead = true; g_step = 5; SetBlip(POS_HOSP);
                Say("Kane eliminado! Leve Marcus ao Hospital de Jefferson em Los Santos.");
            }
        } else if(Dist2(pPos, POS_HOSP) <= 100.0f) {
            ClearBlip(g_blip); g_blip = -1;
            if(g_players) *(int32_t*)(g_players + 0xB8) += 20000;
            g_step = 6;
            Sub("SWEET: Bom trabalho trazendo o Marcus de volta, mano. Os Families agradecem!", 4000);
            Say(g_kaneDead ? "Missao Concluida! +$20.000 | Bayside Neutro." : "Missao Concluida! +$20.000 | Bayside Hostil.");
        }
    } else if(g_step == 6 && !g_kaneDead && pPos.x < -2100.0f && pPos.y > 2100.0f && now - g_orderMs >= 8000) {
        g_orderMs = now;
        void* b = SpawnSafe(7, 102, {pPos.x + 22.0f, pPos.y + 15.0f, pPos.z});
        if(b) { void* t = TaskNew(0x90); if(t) { KillPedC(t, self, -1, 0, 0, 0, 1); GivePrimary(b, t); } }
    }
}

#define SYM(v, t, n) if(!(v = (t)aml->GetSym(h, n))) return
extern "C" void OnModLoad()
{
    void* h = aml->GetLibHandle("libGTASA.so"); if(!h) return;
    SYM(IsAlive, Bool1_t, "_ZNK4CPed7IsAliveEv");
    SYM(GetPad, GetPad_t, "_ZN4CPad6GetPadEi");
    SYM(HornDown, Bool1_t, "_ZN4CPad12HornJustDownEv");
    SYM(GetPedRef, GetRef_t, "_ZN6CPools9GetPedRefEP4CPed");
    SYM(GetPedH, GetPedH_t, "_ZN6CPools6GetPedEi");
    SYM(ReqModel, ReqMdl_t, "_ZN10CStreaming12RequestModelEii");
    SYM(LoadModels, LoadMdls_t, "_ZN10CStreaming22LoadAllRequestedModelsEb");
    SYM(PopAddPed, AddPed_t, "_ZN11CPopulation6AddPedE8ePedTypejRK7CVectorb");
    SYM(SetGameClock, SetClk_t, "_ZN6CClock12SetGameClockEhhh");
    SYM(SetCoordBlip, SetBlip_t, "_ZN6CRadar12SetCoordBlipE9eBlipType7CVectorj12eBlipDisplayPc");
    SYM(ClearBlip, ClrBlip_t, "_ZN6CRadar9ClearBlipEi");
    SYM(AddMsgQ, AddMsgQ_t, "_ZN9CMessages15AddMessageJumpQEPKcPtjtb");
    SYM(SetHelp, Help_t, "_ZN4CHud14SetHelpMessageEPKcPtbbbj");
    SYM(TaskNew, TaskNew_t, "_ZN5CTasknwEj");
    SYM(GoToStandC, GoToPt_t, "_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb");
    SYM(KillPedC, KillPed_t, "_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");
    SYM(EnterPasC, EnterPas_t, "_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib");
    SYM(DriveByC, DriveBy_t, "_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab");
    SYM(SetTask, SetTask_t, "_ZN12CTaskManager7SetTaskEP5CTaskib");
    SYM(g_timeMs, uint32_t*, "_ZN6CTimer22m_snTimeInMillisecondsE");
    SYM(g_players, uint8_t*, "_ZN6CWorld7PlayersE");
    SYM(g_modelPtrs, void**, "_ZN10CModelInfo16ms_modelInfoPtrsE");

    HOOKSYM(PlayerPed_ProcessControl, h, "_ZN10CPlayerPed14ProcessControlEv");
}
