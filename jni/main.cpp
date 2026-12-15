#include <mod/amlmod.h>
#include <stdint.h>
#include <math.h>

MYMOD(local.cinematicdeathcam, CinematicDeathCam, 1.0, user)

#define HOOK_SYM(sym, fn, orig) \
    if (uintptr_t _a = aml->GetSym(hGTASA, sym)) \
        aml->Hook((void*)_a, (void*)(fn), (void**)&(orig))

// Offsets verificados na libGTASA.so 2.00 (ARMv7)
#define OFF_MATRIX     0x14
#define OFF_POS        0x04
#define OFF_HEALTH     0x544
#define CAM_MODE_FIXED 15
#define SWITCH_SMOOTH  1
#define DURATION_MS    6000

struct CVector {
    float x, y, z;
};

typedef void    (*CameraProcess_t)(void* cam);
typedef void    (*TakeControl_t)(void* cam, void* entity, short mode, short switchType, int who);
typedef void    (*SetFixedPos_t)(void* cam, const CVector* pos, const CVector* upOffset);
typedef void    (*RestoreCam_t)(void* cam);
typedef void*   (*FindPlayerPed_t)(int id);
typedef uint8_t (*IsAlive_t)(void* ped);
typedef bool    (*LosClear_t)(const CVector* a, const CVector* b, bool bld, bool veh, bool ped, bool obj, bool dum, bool st, bool cam);

static CameraProcess_t OrigCameraProcess = nullptr;
static TakeControl_t   TakeControl       = nullptr;
static SetFixedPos_t   SetFixedPos       = nullptr;
static RestoreCam_t    RestoreCam        = nullptr;
static FindPlayerPed_t FindPlayerPed     = nullptr;
static IsAlive_t       IsAlive           = nullptr;
static LosClear_t      IsLosClear        = nullptr;

static void*     g_theCamera = nullptr;
static uint32_t* g_timeMs    = nullptr;

static bool     g_active       = false;
static bool     g_handledDeath = false;
static uint32_t g_startMs      = 0;
static float    g_baseAngle    = 0.0f;

static float SmoothStep(float t) {
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

static void GetEntityPos(void* ent, CVector* out) {
    uint8_t* p = (uint8_t*)ent;
    uint8_t* mat = *(uint8_t**)(p + OFF_MATRIX);
    float* v = mat ? (float*)(mat + 0x30) : (float*)(p + OFF_POS);
    out->x = v[0];
    out->y = v[1];
    out->z = v[2];
}

static CVector ResolveCameraCollision(const CVector& target, const CVector& desired) {
    if (!IsLosClear) return desired;
    if (IsLosClear(&target, &desired, true, false, false, true, false, false, false)) {
        return desired;
    }

    // Recua gradualmente em direcao ao corpo se houver parede/predio no caminho
    CVector best = desired;
    for (int step = 8; step >= 2; --step) {
        float f = (float)step / 10.0f;
        CVector cand = {
            target.x + (desired.x - target.x) * f,
            target.y + (desired.y - target.y) * f,
            target.z + (desired.z - target.z) * f
        };
        if (IsLosClear(&target, &cand, true, false, false, true, false, false, false)) {
            best = cand;
            break;
        }
    }
    return best;
}

static void RestoreOriginalCamera() {
    if (g_active && RestoreCam && g_theCamera) {
        RestoreCam(g_theCamera);
    }
    g_active = false;
}

static void Hook_CameraProcess(void* cam) {
    if (!FindPlayerPed || !g_timeMs || !TakeControl || !SetFixedPos || !RestoreCam) {
        OrigCameraProcess(cam);
        return;
    }

    void* player = FindPlayerPed(0);
    if (!player) {
        RestoreOriginalCamera();
        g_handledDeath = false;
        OrigCameraProcess(cam);
        return;
    }

    float hp = *(float*)((uint8_t*)player + OFF_HEALTH);
    bool dead = (hp <= 0.0f) || (IsAlive && !IsAlive(player));

    if (!dead) {
        if (g_active) RestoreOriginalCamera();
        g_handledDeath = false;
        OrigCameraProcess(cam);
        return;
    }

    uint32_t now = *g_timeMs;

    // Inicio automatico na hora da morte
    if (!g_handledDeath) {
        g_handledDeath = true;
        g_active       = true;
        g_startMs      = now;
        g_baseAngle    = 0.65f;

        CVector target = {};
        GetEntityPos(player, &target);
        target.z += 0.35f;

        CVector initPos = {
            target.x + cosf(g_baseAngle) * 3.0f,
            target.y + sinf(g_baseAngle) * 3.0f,
            target.z + 1.1f
        };
        initPos = ResolveCameraCollision(target, initPos);

        CVector zeroUp = { 0.0f, 0.0f, 0.0f };
        SetFixedPos(cam, &initPos, &zeroUp);
        TakeControl(cam, player, CAM_MODE_FIXED, SWITCH_SMOOTH, 1);
    }

    if (g_active) {
        uint32_t elapsed = now - g_startMs;
        if (elapsed >= DURATION_MS) {
            RestoreOriginalCamera();
        } else {
            float t = (float)elapsed / (float)DURATION_MS;
            float s = SmoothStep(t);

            CVector target = {};
            GetEntityPos(player, &target);
            target.z += 0.35f;

            // Orbita lenta (~125 graus ao todo) + afastamento e subida gradual
            float angle  = g_baseAngle + s * 2.18f;
            float radius = 3.0f + s * 5.8f;  // 3.0m -> 8.8m
            float height = 1.1f + s * 4.2f;  // 1.1m -> 5.3m

            CVector desired = {
                target.x + cosf(angle) * radius,
                target.y + sinf(angle) * radius,
                target.z + height
            };
            desired = ResolveCameraCollision(target, desired);

            CVector zeroUp = { 0.0f, 0.0f, 0.0f };
            SetFixedPos(cam, &desired, &zeroUp);
        }
    }

    OrigCameraProcess(cam);
}

extern "C" void OnModLoad() {
    void* hGTASA = (void*)aml->GetLib("libGTASA.so");
    if (!hGTASA) return;

    g_theCamera   = (void*)aml->GetSym(hGTASA, "TheCamera");
    g_timeMs      = (uint32_t*)aml->GetSym(hGTASA, "_ZN6CTimer22m_snTimeInMillisecondsE");

    TakeControl   = (TakeControl_t)aml->GetSym(hGTASA, "_ZN7CCamera11TakeControlEP7CEntityssi");
    SetFixedPos   = (SetFixedPos_t)aml->GetSym(hGTASA, "_ZN7CCamera26SetCamPositionForFixedModeERK7CVectorS2_");
    RestoreCam    = (RestoreCam_t)aml->GetSym(hGTASA, "_ZN7CCamera7RestoreEv");
    FindPlayerPed = (FindPlayerPed_t)aml->GetSym(hGTASA, "_Z13FindPlayerPedi");
    IsAlive       = (IsAlive_t)aml->GetSym(hGTASA, "_ZNK4CPed7IsAliveEv");
    IsLosClear    = (LosClear_t)aml->GetSym(hGTASA, "_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");

    HOOK_SYM("_ZN7CCamera7ProcessEv", Hook_CameraProcess, OrigCameraProcess);
}
