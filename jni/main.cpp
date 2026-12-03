#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include <stdint.h>

MYMODCFG(local.bloodline, Bloodline, 1.0, user)

struct CVector { float x, y, z; };
typedef uint8_t (*Bool1_t)(void*);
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
typedef void*   (*TaskNew_t)(unsigned);
typedef void*   (*GoToPt_t)(void*, int, const CVector*, float, float, bool, bool);
typedef void*   (*KillPed_t)(void*, void*, int, uint32_t, uint32_t, uint32_t, int);
typedef void    (*SetTask_t)(void*, void*, int, bool);

static Bool1_t IsAlive = nullptr;
static GetRef_t GetPedRef = nullptr; static GetPedH_t GetPedH = nullptr;
static ReqMdl_t ReqModel = nullptr; static ReqSpec_t ReqSpecial = nullptr; static LoadMdls_t LoadModels = nullptr;
static PedNew_t PedNew = nullptr; static CivPedC_t CivPedC = nullptr;
static WorldAdd_t WorldAdd = nullptr; static Teleport_t Teleport = nullptr;
static SetBlip_t SetCoordBlip = nullptr; static ClrBlip_t ClearBlip = nullptr;
static AddMsgQ_t AddMsgQ = nullptr; static Help_t SetHelp = nullptr;
static TaskNew_t TaskNew = nullptr; static GoToPt_t GoToStandC = nullptr;
static KillPed_t KillPedC = nullptr; static SetTask_t SetTask = nullptr;
static uint32_t* g_timeMs = nullptr;
static uint8_t* g_players = nullptr;
static void** g_modelPtrs = nullptr;

static const CVector POS_GROVE   = {2508.0f, -1670.0f, 13.5f};
static const CVector POS_COMPLEX = {2235.0f, -2215.0f, 13.5f};
static const CVector POS_MARCUS  = {2248.0f, -2228.0f, 13.5f};
static const CVector POS_EXIT    = {2155.0f, -2175.0f, 13.5f};

// Etapas: 0=ir Grove, 1=dialogo Sweet, 2=ir Complexo/matar guardas,
// 3=resgatar Marcus, 4=Ultima Resistencia + fuga ate saida, 5=fim
static int g_step = 0, g_dlgIdx = 0, g_blip = -1;
static int g_sweetRef = 0, g_marcusRef = 0, g_guards[4] = {0}, g_wave[6] = {0};
static void* g_lastPlayer = nullptr;
static uint32_t g_lastScan = 0, g_dlgMs = 0, g_orderMs = 0, g_failMs = 0, g_prevT = 0;

static void ToW(const char* s, uint16_t* w, int mx) {
    int i = 0; for(; s[i] && i < mx - 1; ++i) w[i] = (uint16_t)(uint8_t)s[i]; w[i] = 0;
}
static void Sub(const char* txt, uint32_t ms = 3400) { uint16_t w[140]; ToW(txt, w, 140); AddMsgQ(nullptr, w, ms, 0, false); }
static void Say(const char* txt) { uint16_t w[120]; ToW(txt, w, 120); SetHelp("BLDLN", w, true, false, false, 3500); }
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
        ReqSpecial(270, "sweet", 2); LoadModels(false);
        if(!g_modelPtrs[270]) { model = 107; ReqModel(107, 2); LoadModels(false); }
    } else { ReqModel((int)model, 2); LoadModels(false); }
    if(!g_modelPtrs[model]) return nullptr;
    void* p = PedNew(0x7CC); if(!p) return nullptr;
    CivPedC(p, pedType, model);
    *(CVector*)((uint8_t*)p + 4) = pos;
    WorldAdd(p);
    Teleport(p, pos, false);
    return p;
}
static int CountAlive(int* refs, int n) {
    int c = 0;
    for(int i = 0; i < n; ++i) if(refs[i]) {
        void* p = GetPedH(refs[i]);
        if(p && IsAlive(p)) ++c; else refs[i] = 0;
    }
    return c;
}

static void ResetMission() {
    if(g_blip != -1) { ClearBlip(g_blip); g_blip = -1; }
    g_step = 0; g_dlgIdx = 0; g_dlgMs = 0; g_failMs = 0;
    g_sweetRef = 0; g_marcusRef = 0;
    for(int i = 0; i < 4; ++i) g_guards[i] = 0;
    for(int i = 0; i < 6; ++i) g_wave[i] = 0;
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

    if(g_failMs) {
        if(now >= g_failMs) ResetMission();
        return;
    }

    CVector pPos; GetPos(self, &pPos);

    if(g_step == 0) {
        if(g_blip == -1) { SetBlip(POS_GROVE); Say("Bloodline: Va falar com Sweet em Grove Street."); }
        if(!g_sweetRef && Dist2(pPos, POS_GROVE) <= 2500.0f) {
            void* s = SpawnNpc(8, 270, POS_GROVE); if(s) g_sweetRef = GetPedRef(s);
        }
        if(Dist2(pPos, POS_GROVE) <= 36.0f) {
            ClearBlip(g_blip); g_blip = -1; g_step = 1; g_dlgIdx = 0; g_dlgMs = now;
            Sub("SWEET: Esses desgracados acham que podem pegar um dos nossos e sair andando por ai?", 3800);
        }
    } else if(g_step == 1) {
        if(g_dlgIdx == 0 && now - g_dlgMs >= 3800) {
            g_dlgIdx = 1; g_dlgMs = now;
            Sub("CJ: Entao vamos buscar nosso homem.", 2800);
        } else if(g_dlgIdx == 1 && now - g_dlgMs >= 2800) {
            g_step = 2; SetBlip(POS_COMPLEX);
            Say("Va ao complexo industrial abandonado para resgatar Marcus.");
        }
    } else if(g_step == 2) {
        if(!g_marcusRef && Dist2(pPos, POS_COMPLEX) <= 2500.0f) {
            void* m = SpawnNpc(8, 106, POS_MARCUS);
            if(m) { *(float*)((uint8_t*)m + 0x544) = 45.0f; g_marcusRef = GetPedRef(m); }
            for(int i = 0; i < 4; ++i) {
                CVector gp = {POS_COMPLEX.x + (i - 1.5f) * 3.0f, POS_COMPLEX.y + (i & 1 ? 3.0f : -2.0f), POS_COMPLEX.z};
                void* b = SpawnNpc(7, (uint32_t)(102 + (i % 3)), gp);
                if(b) {
                    g_guards[i] = GetPedRef(b);
                    void* t = TaskNew(0x90); if(t) { KillPedC(t, self, -1, 0, 0, 0, 1); GivePrimary(b, t); }
                }
            }
            Say("Elimine os Ballas que estao vigiando Marcus!");
        }
        if(g_marcusRef) {
            void* m = GetPedH(g_marcusRef);
            if(!m || !IsAlive(m)) { Say("Missao falhou: Marcus morreu!"); g_failMs = now + 4000; return; }
            if(CountAlive(g_guards, 4) == 0) {
                g_step = 3; SetBlip(POS_MARCUS);
                Say("Area limpa! Aproxime-se de Marcus.");
            }
        }
    } else if(g_step == 3) {
        void* m = GetPedH(g_marcusRef);
        if(!m || !IsAlive(m)) { Say("Missao falhou: Marcus morreu!"); g_failMs = now + 4000; return; }
        CVector mPos; GetPos(m, &mPos);
        if(Dist2(pPos, mPos) <= 25.0f) {
            Sub("CJ: Voce acha mesmo que eu ia deixar um Family apodrecer nesse lugar?", 3600);
            for(int i = 0; i < 6; ++i) {
                CVector wp = {POS_EXIT.x + (i - 2.5f) * 3.0f, POS_EXIT.y + (i & 1 ? 4.0f : -2.0f), POS_EXIT.z};
                void* b = SpawnNpc(7, (uint32_t)(102 + (i % 3)), wp);
                if(b) {
                    g_wave[i] = GetPedRef(b);
                    void* t = TaskNew(0x90); if(t) { KillPedC(t, self, -1, 0, 0, 0, 1); GivePrimary(b, t); }
                }
            }
            g_step = 4; SetBlip(POS_EXIT);
            Say("A ultima resistencia! Derrote os Ballas e leve Marcus ate a saida!");
        }
    } else if(g_step == 4) {
        void* m = GetPedH(g_marcusRef);
        if(!m || !IsAlive(m)) { Say("Missao falhou: Marcus morreu!"); g_failMs = now + 4000; return; }
        if(now - g_orderMs >= 1600) {
            g_orderMs = now;
            void* t = TaskNew(0x80);
            // moveState 4 = caminhando devagar (ferido)
            if(t) { GoToStandC(t, 4, &pPos, 2.5f, 2.0f, false, false); GivePrimary(m, t); }
        }
        int aliveWave = CountAlive(g_wave, 6);
        CVector mPos; GetPos(m, &mPos);
        if(aliveWave == 0 && Dist2(pPos, POS_EXIT) <= 100.0f && Dist2(mPos, POS_EXIT) <= 196.0f) {
            ClearBlip(g_blip); g_blip = -1;
            if(g_players) *(int32_t*)(g_players + 0xB8) += 3500;
            g_step = 5;
            Sub("MARCUS: Voce salvou a minha vida, CJ. As Families continuam unidas!", 3800);
            Say("Bloodline concluida! +$3.500 e Respeito da Grove Street.");
        }
    }
}

#define SYM(v, t, n) if(!(v = (t)aml->GetSym(h, n))) return
extern "C" void OnModLoad()
{
    void* h = aml->GetLibHandle("libGTASA.so"); if(!h) return;
    SYM(IsAlive, Bool1_t, "_ZNK4CPed7IsAliveEv");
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
    SYM(TaskNew, TaskNew_t, "_ZN5CTasknwEj");
    SYM(GoToStandC, GoToPt_t, "_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb");
    SYM(KillPedC, KillPed_t, "_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");
    SYM(SetTask, SetTask_t, "_ZN12CTaskManager7SetTaskEP5CTaskib");
    SYM(g_timeMs, uint32_t*, "_ZN6CTimer22m_snTimeInMillisecondsE");
    SYM(g_players, uint8_t*, "_ZN6CWorld7PlayersE");
    SYM(g_modelPtrs, void**, "_ZN10CModelInfo16ms_modelInfoPtrsE");

    HOOKSYM(PlayerPed_ProcessControl, h, "_ZN10CPlayerPed14ProcessControlEv");
}
