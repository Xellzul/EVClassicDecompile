/* a library: mixes the sounds into one double-buffered channel; the file's name is a guess */
// COMPILER: CW11
// COMPILE: -opt l4,schedule604
// COMPILE-WHY: a library, built apart from the game's own files
#include <Types.h>
#include <Memory.h>
#include <Resources.h>
#include <OSUtils.h>
#include <Traps.h>
#include <Gestalt.h>
#include <Sound.h>
#include <ToolUtils.h>
#include <MixedMode.h>

#include "evver.h"
#include "soundmixer.h"

#define kMixFrames      1024
#define kSampleBias     128
#define kSampleMax      127
#define kMaxSysVolume   7
#define kSoundMemErr    (-1)
#define kSoundBusyErr   (-2)
#define kSoundNoMgrErr  (-6)

#pragma options align=mac68k

typedef struct MixSound {
    long blocks;
    unsigned long samples[1];
} MixSound;

typedef struct MixChannel {
    unsigned long *cur;
    long blocks;
    SoundCallback callback;
    Ptr snd;
    short volLeft;
    short volRight;
    short priority;
} MixChannel;

#pragma options align=reset

#if EV_VER <= 102
static Boolean gSoundActive = false;
#else
static Boolean gSoundActive;
#endif
static short gMasterVolume;
static short gChannels;
static MixChannel gVoices[kMaxChannels];
static long gSavedVolume;
static SndDoubleBufferHeader gDoubleHeader;
static SndChannelPtr gChannel;
static Ptr gSilence;
static unsigned short gSampleRateHi;
static Ptr gMixBuffer;
static Boolean gHasSoundMgr3;

static pascal void TickSoundCallback(SndChannelPtr chan, SndDoubleBufferPtr buf);
static void MixSoftwareSounds(short *out);
#if GENERATING68K
static void MixSoftwareSoundsMono(short *out);
#endif
static void InitSoundMixerState(void);
static SndDoubleBufferPtr AllocSoundBuffer(void);
static SndChannelPtr AllocSoundChannelControlBlock(void);
static Boolean IsSoundManagerV3Plus(void);
static long FindSoundCommandData(Handle h);

// FUNCTION: EV 0x1006D4DC
OSErr BootSoundSubsystem(unsigned long sampleRate, Boolean stereo)
{
    OSErr err = 0;
    long response;
    short vol;
    short init;

    if (gSoundActive)
        return kSoundBusyErr;
    if (Gestalt(gestaltSoundAttr, &response)) {
        err = kSoundNoMgrErr;
    } else {
        if (!(response & 1))
            stereo = false;
        if (Gestalt(gestaltProcessorType, &response) == noErr) {
            if (response < gestalt68040)
                stereo = false;
        } else {
            stereo = false;
        }
#if GENERATINGPOWERPC
        stereo = true;
#endif
        if (stereo) {
            init = initStereo;
            gChannels = 2;
        } else {
            init = initMono;
            gChannels = 1;
        }

        InitSoundMixerState();
        gDoubleHeader.dbhNumChannels = gChannels;
        gDoubleHeader.dbhSampleSize = 8;
        gDoubleHeader.dbhCompressionID = 0;
        gDoubleHeader.dbhPacketSize = 0;
        gDoubleHeader.dbhSampleRate = sampleRate;
        gDoubleHeader.dbhBufferPtr[0] = AllocSoundBuffer();
        if (gDoubleHeader.dbhBufferPtr[0] == 0) {
            err = kSoundMemErr;
        } else {
            gDoubleHeader.dbhBufferPtr[1] = AllocSoundBuffer();
            /* BUG: tests the first buffer again, the second is never checked */
            if (gDoubleHeader.dbhBufferPtr[0] == 0) {
                DisposePtr((Ptr)gDoubleHeader.dbhBufferPtr[0]);
                err = kSoundMemErr;
            } else {
                gDoubleHeader.dbhDoubleBack = NewSndDoubleBackProc(TickSoundCallback);
                gChannel = AllocSoundChannelControlBlock();
                if (SndNewChannel(&gChannel, sampledSynth, init, 0) != noErr) {
                    DisposePtr((Ptr)gDoubleHeader.dbhBufferPtr[0]);
                    DisposePtr((Ptr)gDoubleHeader.dbhBufferPtr[1]);
                    err = kSoundMemErr;
                } else if (SndPlayDoubleBuffer(gChannel, &gDoubleHeader) != noErr) {
                    DisposePtr((Ptr)gDoubleHeader.dbhBufferPtr[0]);
                    DisposePtr((Ptr)gDoubleHeader.dbhBufferPtr[1]);
                    err = SndDisposeChannel(gChannel, true);
                    err = kSoundMemErr;
                } else {
                    gSoundActive = true;
                    gSampleRateHi = sampleRate >> 16;
                    FlushMixQueueEntries(0);
                    if (gHasSoundMgr3)
                        GetDefaultOutputVolume(&gSavedVolume);
#if !GENERATINGPOWERPC
                    else {
                        GetSoundVol(&vol);
                        gSavedVolume = vol;
                    }
#endif
                    SetMasterVolume(kMaxSysVolume);
                }
            }
        }
    }

    return err;
}

// FUNCTION: EV 0x1006D6E4
void TeardownSoundSubsystem(void)
{
    OSErr err;

    if (gSoundActive) {
        FlushMixQueueEntries(0);
        if (gHasSoundMgr3)
            SetDefaultOutputVolume(gSavedVolume);
#if !GENERATINGPOWERPC
        else
            SetSoundVol(gSavedVolume);
#endif
        err = SndDisposeChannel(gChannel, true);
        DisposePtr((Ptr)gDoubleHeader.dbhBufferPtr[0]);
        DisposePtr((Ptr)gDoubleHeader.dbhBufferPtr[1]);
        gSoundActive = false;
    }
}

// FUNCTION: EV 0x1006D76C
void SetMasterVolume(short volume)
{
    unsigned long level;
    unsigned long both;

    if (gSoundActive) {
        if (volume > kMaxSysVolume)
            volume = kMaxSysVolume;
        if (volume < 0)
            volume = 0;
        gMasterVolume = volume;
        level = (unsigned long)((long)volume << 8) / kMaxSysVolume;
        both = level + (level << 16);
        if (gHasSoundMgr3)
            SetDefaultOutputVolume(both);
#if !GENERATINGPOWERPC
        else
            SetSoundVol(volume);
#endif
    }
}

// FUNCTION: EV 0x1006D7E0
short GetMasterVolume(void)
{
    short v = -1;
    long t;

    if (gSoundActive) {
        if (gHasSoundMgr3) {
            t = ((gSavedVolume >> 16) + (gSavedVolume & 0xFFFF)) / 2;
            t = (unsigned long)(t * kMaxSysVolume) >> 8;
            v = t;
        } else {
            v = gSavedVolume;
        }
        if (v > kMaxSysVolume)
            v = kMaxSysVolume;
        if (v < 0)
            v = 0;
    }
    return v;
}

// FUNCTION: EV 0x1006D848
Boolean PlayMixerSound(Ptr snd, short priority, short left, short right, SoundCallback callback)
{
    Boolean result = false;
    short best;
    short lowest;
    short i;

    if (snd != 0 && gSoundActive) {
        if (priority < 1)
            priority = 1;
        best = 0;
        lowest = gVoices[best].priority;
        for (i = 0; i < kMaxChannels; i++) {
            if (gVoices[i].priority < lowest) {
                best = i;
                lowest = gVoices[i].priority;
            }
        }

        if (gVoices[best].priority <= priority) {
            gVoices[best].snd = snd;
            gVoices[best].cur = ((MixSound *)snd)->samples;
            gVoices[best].blocks = ((MixSound *)snd)->blocks;
            gVoices[best].callback = callback;
            gVoices[best].priority = priority;
            if (left > 3)
                left = 3;
            if (left < 0)
                left = 0;
            gVoices[best].volLeft = left;
            if (right > 3)
                right = 3;
            if (right < 0)
                right = 0;
            gVoices[best].volRight = right;
#if EV_VER <= 100
            /* BUG: takes the quieter side */
            if (gChannels == 1 && right > left)
#else
            if (gChannels == 1 && right < left)
#endif
                gVoices[best].volLeft = right;
            result = true;
        }
    }

    return result;
}

// FUNCTION: EV 0x1006D9A8
void FlushMixQueueEntries(Ptr snd)
{
    short i;

    if (gSoundActive) {
        for (i = 0; i < kMaxChannels; i++) {
            if (snd == 0 || gVoices[i].snd == snd) {
                gVoices[i].snd = 0;
                gVoices[i].cur = 0;
                gVoices[i].blocks = 0;
                gVoices[i].callback = 0;
                gVoices[i].priority = 0;
                gVoices[i].volLeft = 0;
                gVoices[i].volRight = 0;
            }
        }
    }
}

// FUNCTION: EV 0x1006DA34
unsigned char CountMatchingSoundVoices(Ptr snd)
{
    Boolean playing = false;
    short i;

    if (gSoundActive) {
        if (snd == 0) {
            for (i = 0; i < kMaxChannels; i++) {
                if (gVoices[i].snd != 0)
                    return true;
            }
        } else {
            for (i = 0; i < kMaxChannels; i++) {
                if (gVoices[i].snd == snd)
                    return true;
            }
        }
    }
    return playing;
}

// FUNCTION: EV 0x1006DACC
static long FindSoundCommandData(Handle h)
{
    char *p;
    short numCmds;
    long offset;
    short bufCmd;
    Boolean done;
    short sndCmd;
    short numSynths;

    offset = 0;
    done = false;
    numSynths = 0;
    bufCmd = bufferCmd | dataOffsetFlag;
    sndCmd = soundCmd | dataOffsetFlag;

    p = *h;
    switch (*(short *)p) {
    case firstSoundFormat:
        numSynths = ((short *)p)[1];
        p += 4;
        p += numSynths * sizeof(ModRef);
        break;
    case secondSoundFormat:
        p += 4;
        break;
    default:
        done = true;
    }

    numCmds = *(short *)p;
    p += 2;
    while (numCmds > 0 && !done) {
        if (*(short *)p == bufCmd || *(short *)p == sndCmd) {
            offset = ((SndCommand *)p)->param2;
            done = true;
        } else {
            p += sizeof(SndCommand);
            numCmds--;
        }
    }

    return offset;
}

// FUNCTION: EV 0x1006DB6C
Ptr LoadSndResource(short id)
{
    Ptr result = 0;
    Handle h;
    long offset;
    char *src;
    char *dst;
    SoundHeaderPtr hdr;
    long size;
    long blocks;
    unsigned short rate;
    unsigned char c;
    short s;

    h = GetResource('snd ', id);
    if (h != 0) {
        HNoPurge(h);
        MoveHHi(h);
        offset = FindSoundCommandData(h);
        if (offset > 0) {
            hdr = (SoundHeaderPtr)(*h + offset);
            rate = hdr->sampleRate >> 16;
            if (rate != gSampleRateHi) {
                HUnlock(h);
                HPurge(h);
                return 0;
            }
            offset += 23;
            size = GetHandleSize(h);
            size -= offset;
            blocks = (size + kMixFrames - 1) / kMixFrames * kMixFrames + 4;
            result = NewPtrClear(blocks);
            if (result != 0) {
                ((MixSound *)result)->blocks = (size + kMixFrames - 1) / kMixFrames;
                src = *h + offset;
                dst = (Ptr)((MixSound *)result)->samples;
                while (size-- != 0) {
                    c = *src++;
                    s = c - kSampleBias;
                    c = s;
                    *dst++ = c;
                }
            }
        }

        HUnlock(h);
        HPurge(h);
    }

    return result;
}

// FUNCTION: EV 0x1006DCAC
void ClearMixerChannel(short channel)
{
    if (gSoundActive) {
        if (channel < kMaxChannels) {
            gVoices[channel].snd = 0;
            gVoices[channel].cur = 0;
            gVoices[channel].blocks = 0;
            gVoices[channel].callback = 0;
            gVoices[channel].priority = 0;
            gVoices[channel].volLeft = 0;
            gVoices[channel].volRight = 0;
        }
    }
}

// FUNCTION: EV 0x1006DD08
Boolean PlayMixerSoundPan(short channel, Ptr snd, short priority, short left, short right,
                          SoundCallback callback)
{
    Boolean result = false;

    if (snd != 0 && gSoundActive && channel < kMaxChannels) {
        if (gVoices[channel].priority <= priority) {
            gVoices[channel].snd = snd;
            gVoices[channel].cur = ((MixSound *)snd)->samples;
            gVoices[channel].blocks = ((MixSound *)snd)->blocks;
            gVoices[channel].callback = callback;
            gVoices[channel].priority = priority;
            if (left > 3)
                left = 3;
            if (left < 0)
                left = 0;
            gVoices[channel].volLeft = left;
            if (right > 3)
                right = 3;
            if (right < 0)
                right = 0;
            gVoices[channel].volRight = right;
#if EV_VER <= 100
            /* BUG: takes the quieter side */
            if (gChannels == 1 && right > left)
#else
            if (gChannels == 1 && right < left)
#endif
                gVoices[channel].volLeft = right;
            result = true;
        }
    }

    return result;
}

// FUNCTION: EV 0x1006DE0C
static pascal void TickSoundCallback(SndChannelPtr chan, SndDoubleBufferPtr buf)
{
    short i;
    SoundCallback cb;
    Ptr snd;
#if GENERATING68K
    long oldA5 = SetA5(buf->dbUserInfo[0]);

    if (gChannels == 1)
        MixSoftwareSoundsMono((short *)buf->dbSoundData);
    else
#endif
    MixSoftwareSounds((short *)buf->dbSoundData);
    for (i = 0; i < kMaxChannels; i++) {
        if (--gVoices[i].blocks == 0) {
            cb = gVoices[i].callback;
            snd = gVoices[i].snd;
            gVoices[i].snd = 0;
            gVoices[i].cur = 0;
            gVoices[i].blocks = 0;
            gVoices[i].callback = 0;
            gVoices[i].priority = 0;
            gVoices[i].volLeft = 0;
            gVoices[i].volRight = 0;
            if (cb != 0)
                cb(snd, i);
        }
    }

    buf->dbFlags = dbBufferReady;
#if GENERATING68K
    SetA5(oldA5);
#endif
}

#if GENERATING68K

/* The 68k mixers are assembly: four voices into gMixBuffer, then the other four, clipped, into the buffer. */
#define VOICE_CUR       0
#define VOICE_VOLLEFT   16
#define VOICE_VOLRIGHT  18
#define VOICE_PRIORITY  20

// FUNCTION: EV CODE 12 +0x839C
static asm void MixSoftwareSounds(short *out)
{
    movea.l 4(a7), a0
    movem.l d0-d7/a0-a6, -(a7)
    move.l  a0, -(a7)
    movea.l gSilence, a0
    lea     gVoices, a6
    movea.l a0, a1
    tst.w   VOICE_PRIORITY(a6)
    beq.s   @1
    movea.l VOICE_CUR(a6), a1
@1:
    move.w  VOICE_VOLLEFT(a6), d0
    move.b  d0, d5
    rol.l   #8, d5
    move.w  VOICE_VOLRIGHT(a6), d0
    move.b  d0, d6
    rol.l   #8, d6
    adda.l  #sizeof(MixChannel), a6
    movea.l a0, a2
    tst.w   VOICE_PRIORITY(a6)
    beq.s   @2
    movea.l VOICE_CUR(a6), a2
@2:
    move.w  VOICE_VOLLEFT(a6), d0
    move.b  d0, d5
    rol.l   #8, d5
    move.w  VOICE_VOLRIGHT(a6), d0
    move.b  d0, d6
    rol.l   #8, d6
    adda.l  #sizeof(MixChannel), a6
    movea.l a0, a3
    tst.w   VOICE_PRIORITY(a6)
    beq.s   @3
    movea.l VOICE_CUR(a6), a3
@3:
    move.w  VOICE_VOLLEFT(a6), d0
    move.b  d0, d5
    rol.l   #8, d5
    move.w  VOICE_VOLRIGHT(a6), d0
    move.b  d0, d6
    rol.l   #8, d6
    adda.l  #sizeof(MixChannel), a6
    movea.l a0, a4
    tst.w   VOICE_PRIORITY(a6)
    beq.s   @4
    movea.l VOICE_CUR(a6), a4
@4:
    move.w  VOICE_VOLLEFT(a6), d0
    move.b  d0, d5
    rol.l   #8, d5
    move.w  VOICE_VOLRIGHT(a6), d0
    move.b  d0, d6
    rol.l   #8, d6
    move.l  #255, d0
    movea.l gMixBuffer, a0
@5:
    swap    d0
    move.l  (a1)+, d1
    rol.l   #8, d1
    move.b  d1, d0
    asr.b   d5, d0
    ext.w   d0
    move.w  d0, d7
    rol.l   #8, d5
    move.l  (a2)+, d2
    rol.l   #8, d2
    move.b  d2, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    move.l  (a3)+, d3
    rol.l   #8, d3
    move.b  d3, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    move.l  (a4)+, d4
    rol.l   #8, d4
    move.b  d4, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    swap    d7
    move.b  d1, d0
    asr.b   d6, d0
    ext.w   d0
    move.w  d0, d7
    rol.l   #8, d6
    move.b  d2, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d3, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d4, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.l  d7, (a0)+
    rol.l   #8, d1
    move.b  d1, d0
    asr.b   d5, d0
    ext.w   d0
    move.w  d0, d7
    rol.l   #8, d5
    rol.l   #8, d2
    move.b  d2, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d3
    move.b  d3, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d4
    move.b  d4, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    swap    d7
    move.b  d1, d0
    asr.b   d6, d0
    ext.w   d0
    move.w  d0, d7
    rol.l   #8, d6
    move.b  d2, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d3, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d4, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.l  d7, (a0)+
    rol.l   #8, d1
    move.b  d1, d0
    asr.b   d5, d0
    ext.w   d0
    move.w  d0, d7
    rol.l   #8, d5
    rol.l   #8, d2
    move.b  d2, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d3
    move.b  d3, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d4
    move.b  d4, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    swap    d7
    move.b  d1, d0
    asr.b   d6, d0
    ext.w   d0
    move.w  d0, d7
    rol.l   #8, d6
    move.b  d2, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d3, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d4, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.l  d7, (a0)+
    rol.l   #8, d1
    move.b  d1, d0
    asr.b   d5, d0
    ext.w   d0
    move.w  d0, d7
    rol.l   #8, d5
    rol.l   #8, d2
    move.b  d2, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d3
    move.b  d3, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d4
    move.b  d4, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    swap    d7
    move.b  d1, d0
    asr.b   d6, d0
    ext.w   d0
    move.w  d0, d7
    rol.l   #8, d6
    move.b  d2, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d3, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d4, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.l  d7, (a0)+
    swap    d0
    dbra    d0, @5
    lea     gVoices, a6
    move.l  a1, VOICE_CUR(a6)
    adda.l  #sizeof(MixChannel), a6
    move.l  a2, VOICE_CUR(a6)
    adda.l  #sizeof(MixChannel), a6
    move.l  a3, VOICE_CUR(a6)
    adda.l  #sizeof(MixChannel), a6
    move.l  a4, VOICE_CUR(a6)
    adda.l  #sizeof(MixChannel), a6
    movea.l gSilence, a0
    movea.l a0, a1
    tst.w   VOICE_PRIORITY(a6)
    beq.s   @6
    movea.l VOICE_CUR(a6), a1
@6:
    move.w  VOICE_VOLLEFT(a6), d0
    move.b  d0, d5
    rol.l   #8, d5
    move.w  VOICE_VOLRIGHT(a6), d0
    move.b  d0, d6
    rol.l   #8, d6
    adda.l  #sizeof(MixChannel), a6
    movea.l a0, a2
    tst.w   VOICE_PRIORITY(a6)
    beq.s   @7
    movea.l VOICE_CUR(a6), a2
@7:
    move.w  VOICE_VOLLEFT(a6), d0
    move.b  d0, d5
    rol.l   #8, d5
    move.w  VOICE_VOLRIGHT(a6), d0
    move.b  d0, d6
    rol.l   #8, d6
    adda.l  #sizeof(MixChannel), a6
    movea.l a0, a3
    tst.w   VOICE_PRIORITY(a6)
    beq.s   @8
    movea.l VOICE_CUR(a6), a3
@8:
    move.w  VOICE_VOLLEFT(a6), d0
    move.b  d0, d5
    rol.l   #8, d5
    move.w  VOICE_VOLRIGHT(a6), d0
    move.b  d0, d6
    rol.l   #8, d6
    adda.l  #sizeof(MixChannel), a6
    movea.l a0, a4
    tst.w   VOICE_PRIORITY(a6)
    beq.s   @9
    movea.l VOICE_CUR(a6), a4
@9:
    move.w  VOICE_VOLLEFT(a6), d0
    move.b  d0, d5
    rol.l   #8, d5
    move.w  VOICE_VOLRIGHT(a6), d0
    move.b  d0, d6
    rol.l   #8, d6
    movea.l (a7), a0
    move.l  a6, -(a7)
    move.l  #255, d0
    movea.l gMixBuffer, a6
@10:
    swap    d0
    move.l  (a1)+, d1
    rol.l   #8, d1
    move.b  d1, d0
    move.l  (a6)+, d7
    asr.b   d5, d0
    swap    d7
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    move.l  (a2)+, d2
    rol.l   #8, d2
    move.b  d2, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    move.l  (a3)+, d3
    rol.l   #8, d3
    move.b  d3, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    move.l  (a4)+, d4
    rol.l   #8, d4
    move.b  d4, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    swap    d7
    move.b  d1, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d2, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d3, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d4, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    swap    d7
    cmp.w   #127, d7
    ble.s   @11
    move.w  #127, d7
@11:
    cmp.w   #-127, d7
    bge.s   @12
    move.w  #-127, d7
@12:
    add.b   #128, d7
    move.b  d7, d0
    rol.w   #8, d0
    swap    d7
    cmp.w   #127, d7
    ble.s   @13
    move.w  #127, d7
@13:
    cmp.w   #-127, d7
    bge.s   @14
    move.w  #-127, d7
@14:
    add.b   #128, d7
    move.b  d7, d0
    move.w  d0, (a0)+
    clr.w   d0
    rol.l   #8, d1
    move.b  d1, d0
    move.l  (a6)+, d7
    asr.b   d5, d0
    swap    d7
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d2
    move.b  d2, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d3
    move.b  d3, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d4
    move.b  d4, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    swap    d7
    move.b  d1, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d2, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d3, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d4, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    swap    d7
    cmp.w   #127, d7
    ble.s   @15
    move.w  #127, d7
@15:
    cmp.w   #-127, d7
    bge.s   @16
    move.w  #-127, d7
@16:
    add.b   #128, d7
    move.b  d7, d0
    rol.w   #8, d0
    swap    d7
    cmp.w   #127, d7
    ble.s   @17
    move.w  #127, d7
@17:
    cmp.w   #-127, d7
    bge.s   @18
    move.w  #-127, d7
@18:
    add.b   #128, d7
    move.b  d7, d0
    move.w  d0, (a0)+
    clr.w   d0
    rol.l   #8, d1
    move.b  d1, d0
    move.l  (a6)+, d7
    asr.b   d5, d0
    swap    d7
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d2
    move.b  d2, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d3
    move.b  d3, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d4
    move.b  d4, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    swap    d7
    move.b  d1, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d2, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d3, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d4, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    swap    d7
    cmp.w   #127, d7
    ble.s   @19
    move.w  #127, d7
@19:
    cmp.w   #-127, d7
    bge.s   @20
    move.w  #-127, d7
@20:
    add.b   #128, d7
    move.b  d7, d0
    rol.w   #8, d0
    swap    d7
    cmp.w   #127, d7
    ble.s   @21
    move.w  #127, d7
@21:
    cmp.w   #-127, d7
    bge.s   @22
    move.w  #-127, d7
@22:
    add.b   #128, d7
    move.b  d7, d0
    move.w  d0, (a0)+
    clr.w   d0
    rol.l   #8, d1
    move.b  d1, d0
    move.l  (a6)+, d7
    asr.b   d5, d0
    swap    d7
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d2
    move.b  d2, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d3
    move.b  d3, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d4
    move.b  d4, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    swap    d7
    move.b  d1, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d2, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d3, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    move.b  d4, d0
    asr.b   d6, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d6
    swap    d7
    cmp.w   #127, d7
    ble.s   @23
    move.w  #127, d7
@23:
    cmp.w   #-127, d7
    bge.s   @24
    move.w  #-127, d7
@24:
    add.b   #128, d7
    move.b  d7, d0
    rol.w   #8, d0
    swap    d7
    cmp.w   #127, d7
    ble.s   @25
    move.w  #127, d7
@25:
    cmp.w   #-127, d7
    bge.s   @26
    move.w  #-127, d7
@26:
    add.b   #128, d7
    move.b  d7, d0
    move.w  d0, (a0)+
    clr.w   d0
    swap    d0
    dbra    d0, @10
    movea.l (a7)+, a6
    move.l  a4, VOICE_CUR(a6)
    suba.l  #sizeof(MixChannel), a6
    move.l  a3, VOICE_CUR(a6)
    suba.l  #sizeof(MixChannel), a6
    move.l  a2, VOICE_CUR(a6)
    suba.l  #sizeof(MixChannel), a6
    move.l  a1, VOICE_CUR(a6)
    addq.w  #4, a7
    movem.l (a7)+, d0-d7/a0-a6
    rts
}

// FUNCTION: EV CODE 12 +0x8926
static asm void MixSoftwareSoundsMono(short *out)
{
    movea.l 4(a7), a0
    movem.l d0-d7/a0-a6, -(a7)
    move.l  a0, -(a7)
    movea.l gSilence, a0
    lea     gVoices, a6
    movea.l a0, a1
    tst.w   VOICE_PRIORITY(a6)
    beq.s   @1
    movea.l VOICE_CUR(a6), a1
@1:
    move.w  VOICE_VOLLEFT(a6), d0
    move.b  d0, d5
    rol.l   #8, d5
    adda.l  #sizeof(MixChannel), a6
    movea.l a0, a2
    tst.w   VOICE_PRIORITY(a6)
    beq.s   @2
    movea.l VOICE_CUR(a6), a2
@2:
    move.w  VOICE_VOLLEFT(a6), d0
    move.b  d0, d5
    rol.l   #8, d5
    adda.l  #sizeof(MixChannel), a6
    movea.l a0, a3
    tst.w   VOICE_PRIORITY(a6)
    beq.s   @3
    movea.l VOICE_CUR(a6), a3
@3:
    move.w  VOICE_VOLLEFT(a6), d0
    move.b  d0, d5
    rol.l   #8, d5
    adda.l  #sizeof(MixChannel), a6
    movea.l a0, a4
    tst.w   VOICE_PRIORITY(a6)
    beq.s   @4
    movea.l VOICE_CUR(a6), a4
@4:
    move.w  VOICE_VOLLEFT(a6), d0
    move.b  d0, d5
    rol.l   #8, d5
    move.l  #255, d0
    movea.l gMixBuffer, a0
@5:
    swap    d0
    move.l  (a1)+, d1
    rol.l   #8, d1
    move.b  d1, d0
    asr.b   d5, d0
    ext.w   d0
    move.w  d0, d7
    rol.l   #8, d5
    move.l  (a2)+, d2
    rol.l   #8, d2
    move.b  d2, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    move.l  (a3)+, d3
    rol.l   #8, d3
    move.b  d3, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    move.l  (a4)+, d4
    rol.l   #8, d4
    move.b  d4, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    swap    d7
    rol.l   #8, d1
    move.b  d1, d0
    asr.b   d5, d0
    ext.w   d0
    move.w  d0, d7
    rol.l   #8, d5
    rol.l   #8, d2
    move.b  d2, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d3
    move.b  d3, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d4
    move.b  d4, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    move.l  d7, (a0)+
    rol.l   #8, d1
    move.b  d1, d0
    asr.b   d5, d0
    ext.w   d0
    move.w  d0, d7
    rol.l   #8, d5
    rol.l   #8, d2
    move.b  d2, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d3
    move.b  d3, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d4
    move.b  d4, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    swap    d7
    rol.l   #8, d1
    move.b  d1, d0
    asr.b   d5, d0
    ext.w   d0
    move.w  d0, d7
    rol.l   #8, d5
    rol.l   #8, d2
    move.b  d2, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d3
    move.b  d3, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d4
    move.b  d4, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    move.l  d7, (a0)+
    swap    d0
    dbra    d0, @5
    lea     gVoices, a6
    move.l  a1, VOICE_CUR(a6)
    adda.l  #sizeof(MixChannel), a6
    move.l  a2, VOICE_CUR(a6)
    adda.l  #sizeof(MixChannel), a6
    move.l  a3, VOICE_CUR(a6)
    adda.l  #sizeof(MixChannel), a6
    move.l  a4, VOICE_CUR(a6)
    adda.l  #sizeof(MixChannel), a6
    movea.l gSilence, a0
    movea.l a0, a1
    tst.w   VOICE_PRIORITY(a6)
    beq.s   @6
    movea.l VOICE_CUR(a6), a1
@6:
    move.w  VOICE_VOLLEFT(a6), d0
    move.b  d0, d5
    rol.l   #8, d5
    adda.l  #sizeof(MixChannel), a6
    movea.l a0, a2
    tst.w   VOICE_PRIORITY(a6)
    beq.s   @7
    movea.l VOICE_CUR(a6), a2
@7:
    move.w  VOICE_VOLLEFT(a6), d0
    move.b  d0, d5
    rol.l   #8, d5
    adda.l  #sizeof(MixChannel), a6
    movea.l a0, a3
    tst.w   VOICE_PRIORITY(a6)
    beq.s   @8
    movea.l VOICE_CUR(a6), a3
@8:
    move.w  VOICE_VOLLEFT(a6), d0
    move.b  d0, d5
    rol.l   #8, d5
    adda.l  #sizeof(MixChannel), a6
    movea.l a0, a4
    tst.w   VOICE_PRIORITY(a6)
    beq.s   @9
    movea.l VOICE_CUR(a6), a4
@9:
    move.w  VOICE_VOLLEFT(a6), d0
    move.b  d0, d5
    rol.l   #8, d5
    movea.l (a7), a0
    move.l  a6, -(a7)
    move.l  #255, d0
    movea.l gMixBuffer, a6
@10:
    swap    d0
    move.l  (a1)+, d1
    rol.l   #8, d1
    move.b  d1, d0
    move.l  (a6)+, d7
    asr.b   d5, d0
    swap    d7
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    move.l  (a2)+, d2
    rol.l   #8, d2
    move.b  d2, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    move.l  (a3)+, d3
    rol.l   #8, d3
    move.b  d3, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    move.l  (a4)+, d4
    rol.l   #8, d4
    move.b  d4, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    cmp.w   #127, d7
    ble.s   @11
    move.w  #127, d7
@11:
    cmp.w   #-127, d7
    bge.s   @12
    move.w  #-127, d7
@12:
    add.b   #128, d7
    move.b  d7, d6
    rol.l   #8, d6
    rol.l   #8, d1
    move.b  d1, d0
    asr.b   d5, d0
    swap    d7
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d2
    move.b  d2, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d3
    move.b  d3, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d4
    move.b  d4, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    cmp.w   #127, d7
    ble.s   @13
    move.w  #127, d7
@13:
    cmp.w   #-127, d7
    bge.s   @14
    move.w  #-127, d7
@14:
    add.b   #128, d7
    move.b  d7, d6
    rol.l   #8, d6
    rol.l   #8, d1
    move.b  d1, d0
    move.l  (a6)+, d7
    asr.b   d5, d0
    swap    d7
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d2
    move.b  d2, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d3
    move.b  d3, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d4
    move.b  d4, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    cmp.w   #127, d7
    ble.s   @15
    move.w  #127, d7
@15:
    cmp.w   #-127, d7
    bge.s   @16
    move.w  #-127, d7
@16:
    add.b   #128, d7
    move.b  d7, d6
    rol.l   #8, d6
    rol.l   #8, d1
    move.b  d1, d0
    asr.b   d5, d0
    swap    d7
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d2
    move.b  d2, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d3
    move.b  d3, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    rol.l   #8, d4
    move.b  d4, d0
    asr.b   d5, d0
    ext.w   d0
    add.w   d0, d7
    rol.l   #8, d5
    cmp.w   #127, d7
    ble.s   @17
    move.w  #127, d7
@17:
    cmp.w   #-127, d7
    bge.s   @18
    move.w  #-127, d7
@18:
    add.b   #128, d7
    move.b  d7, d6
    move.l  d6, (a0)+
    swap    d0
    dbra    d0, @10
    movea.l (a7)+, a6
    move.l  a4, VOICE_CUR(a6)
    suba.l  #sizeof(MixChannel), a6
    move.l  a3, VOICE_CUR(a6)
    suba.l  #sizeof(MixChannel), a6
    move.l  a2, VOICE_CUR(a6)
    suba.l  #sizeof(MixChannel), a6
    move.l  a1, VOICE_CUR(a6)
    addq.w  #4, a7
    movem.l (a7)+, d0-d7/a0-a6
    rts
}

#else

#define SOURCE(p, v) if ((v)->priority == 0) p = (unsigned long *)gSilence; else p = (v)->cur
#define CH(w, n) left += (char)(((w) >> (n)) & 0xFF) >> v->volLeft; \
    right += (char)(((w) >> (n)) & 0xFF) >> v->volRight
#define CH0(w, n) left = (char)(((w) >> (n)) & 0xFF) >> v->volLeft; \
    right = (char)(((w) >> (n)) & 0xFF) >> v->volRight
#define MIX(n) { \
    v = first; \
    CH0(w0, n); v++; \
    CH(w1, n); v++; \
    CH(w2, n); v++; \
    CH(w3, n); v++; \
    CH(w4, n); v++; \
    CH(w5, n); v++; \
    CH(w6, n); v++; \
    CH(w7, n); \
    if (left > kSampleMax) left = kSampleMax; \
    if (left < -kSampleMax) left = -kSampleMax; \
    left += kSampleBias; \
    if (right > kSampleMax) right = kSampleMax; \
    if (right < -kSampleMax) right = -kSampleMax; \
    right += kSampleBias; \
    right |= left << 8; \
    *out++ = right; }

// FUNCTION: EV 0x1006DEDC
static void MixSoftwareSounds(short *out)
{
    unsigned long *p0, *p1, *p2, *p3, *p4, *p5, *p6, *p7;
    unsigned long w0, w1, w2, w3, w4, w5, w6, w7;
    short left, right;
    MixChannel *v;
    MixChannel *first = gVoices;
    short i;

    v = first;
    SOURCE(p0, v);
    v++;
    SOURCE(p1, v);
    v++;
    SOURCE(p2, v);
    v++;
    SOURCE(p3, v);
    v++;
    SOURCE(p4, v);
    v++;
    SOURCE(p5, v);
    v++;
    SOURCE(p6, v);
    v++;
    SOURCE(p7, v);
    for (i = 0; i < kMixFrames / 4; i++) {
        w0 = *p0++;
        w1 = *p1++;
        w2 = *p2++;
        w3 = *p3++;
        w4 = *p4++;
        w5 = *p5++;
        w6 = *p6++;
        w7 = *p7++;
        MIX(24)
        MIX(16)
        MIX(8)
        MIX(0)
    }

    v = first;
    v->cur = p0;
    v++;
    v->cur = p1;
    v++;
    v->cur = p2;
    v++;
    v->cur = p3;
    v++;
    v->cur = p4;
    v++;
    v->cur = p5;
    v++;
    v->cur = p6;
    v++;
    v->cur = p7;
}

#endif

// FUNCTION: EV 0x1006E644
static void InitSoundMixerState(void)
{
    short i;

    gSilence = NewPtrClear(kMixFrames);
    gMixBuffer = NewPtrClear(gChannels * kMixFrames * 2L);
    for (i = 0; i < kMaxChannels; i++) {
        gVoices[i].snd = 0;
        gVoices[i].cur = 0;
        gVoices[i].blocks = 0;
        gVoices[i].callback = 0;
        gVoices[i].priority = 0;
        gVoices[i].volLeft = 0;
        gVoices[i].volRight = 0;
    }
    gHasSoundMgr3 = IsSoundManagerV3Plus();
}

// FUNCTION: EV 0x1006E6F0
static SndChannelPtr AllocSoundChannelControlBlock(void)
{
    SndChannelPtr chan;

    chan = (SndChannelPtr)NewPtrClear(sizeof(SndChannel));
    if (chan != 0)
        chan->qLength = stdQLength;
    return chan;
}

static Boolean IsMacTrapAvailable(int trap);

// FUNCTION: EV 0x1006E728
static Boolean IsSoundManagerV3Plus(void)
{
    Boolean ok = false;
#if EV_VER <= 102
    unsigned long v;
#else
    NumVersion v;
#endif

    if (IsMacTrapAvailable((short)_SoundDispatch)) {
        v = SndSoundManagerVersion();
#if EV_VER <= 102
        ok = (v >> 24) >= 3;
#else
        ok = v.majorRev >= 3;
#endif
    } else {
        ok = false;
    }
    return ok;
}

// FUNCTION: EV 0x1006E784
static Boolean IsMacTrapAvailable(int trap)
{
    char trapType;
    Boolean available = false;

    if ((trap & 0x0800) == 0)
        trapType = OSTrap;
    else
        trapType = ToolTrap;
    if (trapType == ToolTrap && (trap & 0x03FF) >= 0x200
            && GetToolboxTrapAddress(_InitGraf) == GetToolboxTrapAddress(0xAA6E))
        available = false;
    else
        available = NGetTrapAddress(trap, trapType) != GetToolboxTrapAddress(_Unimplemented);
    return available;
}

// FUNCTION: EV 0x1006E848
static SndDoubleBufferPtr AllocSoundBuffer(void)
{
    SndDoubleBufferPtr buf;
    unsigned short *p;
    short i;
    short count;

    buf = (SndDoubleBufferPtr)NewPtr(gChannels * kMixFrames + sizeof(SndDoubleBuffer));
    if (buf != 0) {
        buf->dbNumFrames = kMixFrames;
        buf->dbUserInfo[0] = 0;
#if !GENERATINGPOWERPC
        buf->dbUserInfo[0] = SetCurrentA5();
#endif
        p = (unsigned short *)buf->dbSoundData;
        count = gChannels << 9;
        for (i = 0; i < count; i++)
            *p++ = kSampleBias << 8 | kSampleBias;
        buf->dbFlags = dbBufferReady;
    }
    return buf;
}
