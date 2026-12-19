#ifndef DADEMO_C_H
#define DADEMO_C_H

#ifdef __cplusplus

#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/particle/particle_effects.h"

struct dExtAnmTexPat_c;

struct daDemo_c : dActor_c {
    struct param_c {
        Vector3 mScale[1];

        param_c();
    };

    struct anmModel_c : param_c, dExtAnmModel_c {
        struct AnimEntry {
            u8 anim;
            s8 texSeq;

            u8 loop;
            s8 next;
        };

        SharedFilePtr *mModelFile;
        SharedFilePtr **mAnimFiles;
        SharedFilePtr **mTexSeqFiles;
        dExtAnmTexPat_c *mTexSeq;
        u8 mNumAnimFiles;
        u8 mNumTexSeqFiles;

        u8 mAnimEntry;

        u8 mSnapToFloor;

        void UpdateAnim(const AnimEntry *table);
        void SetAnimEntry(const AnimEntry *table, unsigned char entry);
        void UpdateTexSeq();
        void AdvanceTexSeq();
        int LoadFiles(SharedFilePtr *mdl, int nAnims, SharedFilePtr **anims, int snapToFloor,
                      unsigned char texByte, SharedFilePtr **texs, int tsData);
        virtual ~anmModel_c();
    };

    struct simpleModel_c : param_c, dExtSimpleModel_c {
        SharedFilePtr *mFile;

        int LoadModel(SharedFilePtr *fp, int n);
        virtual ~simpleModel_c();
    };

    struct ScrollState {
        s16 bg0X;
        s16 bg1X;
        s16 bg0Y;
        s16 bg1Y;
        u16 centerSpriteY[2];
        s16 spriteX[4];
        s16 spriteY[4];
        s16 spriteVelX[4];
        u16 spriteDelay[4];
        u16 fadeTimer;
        u16 fadeLevel;
        u8 spriteActive[4];
        u8 state;
    };

    struct StaffRoll {
        struct Star {
            s32 x;
            s32 y;

            s32 speed;
            s32 speedY;
            s32 radius;
            u8 pad_14[8];
            s32 targetX;
            s32 targetY;
            s32 orbitTravel;

            s32 kiraDefParam;
            s16 kiraSysParam;
            u16 heading;
            u16 delay;
            u16 frameTimer;
            u16 kiraTimer;
            u16 flyTimer;
            u16 pad_38;
            u16 frame;

            u16 loops;
            u16 kiraPeriods;
            u8 pad_40[2];
            u16 angSpeed;
            u8 active;
            u8 visible;
            u8 state;
            u8 step;
            u8 phase;
            u8 sparkling;
            u8 holdFrame;
            u8 pad_4b;
        };

        struct Window {
            s32 bgX;
            s32 bgY;
            u8 pad_08[8];
            s32 left;
            s32 top;
            s32 right;
            s32 bottom;
            s32 stepX;
            s32 stepY;
            u16 delay;
            u8 pad_2a[2];
            u8 active;
            u8 kind;

            u8 step;
            u8 pad_2f;
        };

        struct Doll {
            s32 x;
            s32 y;
            u8 pad_08[8];
            u8 active;
            u8 visible;
            u8 frame;
            u8 priority;
        };

        struct Credit {
            u16 timer;
            u16 blendTimer;
            u8 active;
            u8 step;
            u8 blend;
            u8 message;
        };

        Star stars[4];
        Window window[1];
        Doll dolls[5];
        Credit credit[1];

        s32 endX;
        s32 endY;
        u8 pad_1d4[4];

        u8 endActive;
        u8 endVisible;
        u8 pad_1da[10];

        s32 burstDefParam;
        s16 burstSysParam;
        u16 burstPeriods;
        u8 burstTimer;
        u8 burstActive;
        u8 pad_1ee[2];
        s32 unusedWordA;
        s32 unusedWordB;
        s32 kiraStar;
        u32 kiraParticle;
        dPa_c::level_c::edStarKiraCallback_c kira;
        u8 *starChars;

        u8 holdOrbit;
        u8 pad_515[3];

        void DrawSparkles();
        void SpawnSparkle(int p1, int p2, int p3, s16 p4);
        int UpdateBurst();
        void StartBurst();
        int StopBurst();
        void DrawTheEnd();
        void ShowTheEnd();
        void HideTheEnd();
        void FinishCredit(int);
        void WaitCreditBeforeFinish(int);
        void FadeInCredit(int);
        void FadeOutCredit(int);
        void WaitCreditBeforeFadeOut(int);
        void WaitCreditStart(int);
        void UpdateCredit();
        void StopCredit();
        void DrawDolls();
        void MoveDolls(int a, int b);
        void AdvanceDollFrames();
        void PlaceDolls(int count);
        void ClearDolls();
        void WidenWindow(int);
        void SetupWidenWindow(int);
        void UpdateWidenWindow(int);
        void ShrinkWindowTopUnused(int);
        void ShrinkWindowTop(int);
        void GrowWindow(int);
        void BeginOpenWindow(int);
        void UpdateOpenWindow(int);
        void ResetWindowStep(int);
        void UpdateWindow();
        void StartWidenWindow();
        void SetupWindow();
        void StartOpenWindow();
        void StopWindow();
        void DrawStars();
        void UpdateStarFrame(int idx);
        void OrbitStarAtSwoopEnd(int);
        void FlyStarToTarget(int);
        void StartStarSwoop(int);
        void UpdateStarSwoop(int);
        void StarStep8FlyInAndOrbit(int);
        void StarStep7OrbitAndLeave(int);
        void StarStep6FlyInAndOrbit(int);
        void StarStep5OrbitAndLeave(int);
        void StarStep4FlyInAndOrbit(int);
        void StarStep3OrbitAndLeave(int);
        void StarStep2FlyInAndOrbit(int);
        void StarStep1OrbitAndLeave(int);
        void RearmStarOrbit(int);
        void UpdateStarOrbit(int);
        void DimStarSparkle(int);
        void MoveStarToTarget(int);
        void StartStarFlyIn(int);
        void UpdateStarFlyIn(int);
        void EaseStarSparkle(int);
        void UpdateStars();
        void DeactivateStars();
        int CountUnlockedCharacters();
        void Reset();
        void EndStaffRoll();
        void EmptyStarCue11();
        void EmptyStarCue10();
        void EmptyStarCue9();
        void EmptyStarCue8();
        void SetHoldOrbit();
        void OrbitActiveStars();
        void HoldStarFrames();
        void CenterStar3();
        void CenterStar2();
        void CenterStar1();
        void CenterStar0();
        void ActivateStars();
        void SetCue(int);
        void WidenWindowPlaceDolls4();
        void SetupWindowPlaceDolls4();
        void SetupWindowPlaceDolls3();
        void SetupWindowPlaceDolls2();
        void SetupWindowPlaceDolls1();
        void SetupWindowPlaceDolls0();
        void SetupWindowCue3();
        void SetupWindowCue2();
        void OpenWindowCue();
        void LoadFontCue();
        void ApplyCue(int);
        void FreeStarChars();
        void Draw();
        int Update();
        void Init();
        void StartCredit(int);
    };

    ScrollState *mScroll;
    StaffRoll *mStaffRoll;
    dExtSimpleModel_c *mModel;
    dExtAnmModel_c *mAnmModel;
    u32 mSoundHandle;
    u32 mParticleID[3];

    s32 mMagnitude;

    s32 mRate;

    s16 mPhase;
    s16 mPhaseStep;

    u8 mCue;
    u8 pad_101;
    u8 mOpacity;

    u8 mGroundFlags;

    virtual ~daDemo_c();
    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();
    virtual void OnPendingDestroy();

    void RunCommand(unsigned char *command, int first, int last);
    void StepFade();
    void StepSprites();
    void RespawnSprites();
    void DrawCenterSprites();
    void ScrollBackgrounds();
    int FreeScroll();
    int UpdateScroll();
    int CreateScroll();
    int SetCue(unsigned char *src);
    int StartScroll();
    int FreeStaffRoll();
    int UpdateStaffRoll();
    int SetStaffRollCue(unsigned char *src);
    int ApplyStaffRollCue();
    int CreateStaffRoll(unsigned char *src);
    int Despawn();
    int PlayBank1Sound(unsigned char *p);
    int PlayLongSound(unsigned char *p);
    int PlayBank3Sound(unsigned char *p);
    int FaceTargetAndMove(unsigned char *p);
    s32 SetPoseFromRecord(unsigned char *data);
    int SetOpacity(unsigned char *src);
    int PlayAnimationEntry(unsigned char *src);
    int FlyFromCamera(void *src, int first, int last);
    int PlaceFromRecord(unsigned char *p);
    void SteerTowardPoint(Vector3 *v, int amt);
    int DisableRenderClip();
    int UpdateDescent(int a, int arg);
    int UpdateFadeIn(int a, int arg);
    int UpdateSpin();
    int UpdateRiseOrSink(unsigned char *flag, int val);
    int UpdateViewSpaceMessage(unsigned char *in, int sel);
    int UpdateViewSpaceSlide(unsigned char *src, int first);
    int FlyOutBehindPlayer(void *unused, int mode);
    int UpdateOrbit(void *unused, int mode);
    int MoveAlongSplines(unsigned char *p, u16 id);
};

typedef char daDemo_c_size_must_be_0x104[
    sizeof(daDemo_c) == 0x104 ? 1 : -1];
typedef char daDemo_c_anmModel_c_size_must_be_0x84[sizeof(daDemo_c::anmModel_c) == 0x84 ? 1 : -1];
typedef char daDemo_c_anmModel_c_AnimEntry_size_must_be_0x4
    [sizeof(daDemo_c::anmModel_c::AnimEntry) == 0x4 ? 1 : -1];
typedef char
    daDemo_c_simpleModel_c_size_must_be_0x60[sizeof(daDemo_c::simpleModel_c) == 0x60 ? 1 : -1];
typedef char daDemo_c_ScrollState_size_must_be_0x36[
    sizeof(daDemo_c::ScrollState) == 0x36 ? 1 : -1];
typedef char daDemo_c_StaffRoll_size_must_be_0x518[sizeof(daDemo_c::StaffRoll) == 0x518 ? 1 : -1];
typedef char
    daDemo_c_StaffRoll_Star_size_must_be_0x4c[sizeof(daDemo_c::StaffRoll::Star) == 0x4c ? 1 : -1];
typedef char daDemo_c_StaffRoll_Window_size_must_be_0x30[sizeof(daDemo_c::StaffRoll::Window) == 0x30
                                                             ? 1
                                                             : -1];
typedef char
    daDemo_c_StaffRoll_Doll_size_must_be_0x14[sizeof(daDemo_c::StaffRoll::Doll) == 0x14 ? 1 : -1];

#endif

#endif
