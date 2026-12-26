// snd.h -- the sound library. It has no debug information in this game

#ifndef SND_H
#define SND_H

// The second argument of SndDestroySource. Our names
#define SND_DESTROY_NOW 1
#define SND_DESTROY_AT_END 2    // when the sound has come to its end

s32 SndOneShotPlay(s32 bank, s32 sound);
void SndDoWork(void);
void SndInit(void);
void SndTerm(void);
void SndResetVols(void);
void SndUpdateBegin(void);
void SndKickTheIOP(u8 block);
void SndUpdateDone(void);
bool SndAreAllBanksLoaded(void);
s32 SndLoadBank(u8 bankID, u8 block);
s32 SndUnloadBank(u8 bankId);
s32 SndUnloadFlaggedBanks(void);
s32 SndFlagBankForUnload(u8 bankId);
s32 SndRegisterCueBank(s32 bank, s32 cueBank, s16 *pCuelist, s32 numCues);
s32 SndUnregisterCueBank(s32 cueBank);
s32 SndCreateSoundCueSource(s32 cueBank, s32 cue);
s32 SndSetNumListeners(u8 numListeners);
s32 SndSetListenerPos(s32 listenerNum, sVec3 *pPos);
s32 SndSetListenerMat(s32 listenerNum, sMat33 *pMat);
s32 SndSetListenerVel(s32 listenerNum, sVec3 *pVel);
s32 SndCreateSource(u8 bank, s32 sound);
s32 SndCreateSourceWithNumPointer(u8 bank, s32 sound, s32 *pSourceHolder);
s32 SndDestroySource(s32 source, u8 doItNow);
s32 SndQueueNextSource(s32 thisSource, s32 nextSource);
s32 SndSetGroupPitch(s32 group, u8 pitch);
s32 SndSetGroupVol(s32 group, s32 vol);
s32 SndSetMode(u8 mode);
s32 SndSetBankPriority(u8 numBanks, u8 *bankIDs);
s32 SndPlay(s32 source, u8 force);
s32 SndStop(s32 source);
void SndStopAll(void);
s32 SndRewind(s32 source);
s32 SndSet3Dprops(s32 source, Snd_3DProps *pProps);
s32 SndOverride3DdistanceSettings(s32 source, s32 maxDist);
s32 SndSetSourceReverbLevel(s32 source, s32 level);
s32 SndSetListenerReverbLevel(s32 listener, s32 level);
s32 SndOverrideVol(s32 source, u8 vol);
s32 SndOverridePan(s32 source, s32 pan);
s32 SndSetPuttRate(s32 source, u8 rate, u32 silence);
s32 SndOverrideFreq(s32 source, u32 freq);
s32 SndPauseSource(s32 source);
s32 SndUnpauseSource(s32 source);
s32 SndPauseAll(void);
s32 SndUnpauseAll(void);
void SndPushCommand(u32 cmnd);
void SndPushArgu32(u32 arg);
void SndPushArgs32(s32 arg);
void SndPushArgu8(u8 arg);
void SndPushArgf321000(f32 arg);

#endif
