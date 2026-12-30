#ifndef SOUNDMIXER_H
#define SOUNDMIXER_H

#include <Types.h>

#define kMaxVoiceVolume 128
#define kMaxChannels    8

typedef void (*SoundCallback)(Ptr snd, short channel);

unsigned char CountMatchingSoundVoices(Ptr snd);
OSErr BootSoundSubsystem(unsigned long sampleRate, Boolean stereo);
short GetMasterVolume(void);
Boolean PlayMixerSound(Ptr snd, short priority, short left, short right, SoundCallback callback);
Boolean PlayMixerSoundPan(short channel, Ptr snd, short priority, short left, short right,
                          SoundCallback callback);
void FlushMixQueueEntries(Ptr snd);
Ptr LoadSndResource(short id);
void SetMasterVolume(short volume);
void TeardownSoundSubsystem(void);
void ClearMixerChannel(short channel);

#endif
