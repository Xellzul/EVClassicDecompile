/* sound.h -- sound mixer. Notes: Research/notes/classic-headers.md */
#ifndef SOUND_H
#define SOUND_H

#include <Types.h>

#define kMaxVoiceVolume		128

typedef void (*SoundCallback)(void);

unsigned char CountMatchingSoundVoices(long snd);
OSErr BootSoundSubsystem(unsigned long sampleRate, Boolean stereo);
unsigned short GetMasterVolume(void);
Boolean PlayMixerSound(Ptr snd, short priority, short left, short right, SoundCallback callback);
Boolean PlayMixerSoundPan(short channel, Ptr snd, short priority, short left, short right, SoundCallback callback);
void FlushMixQueueEntries(long snd);
Ptr LoadSndResource(short id);
void SetMasterVolume(short volume);
void TeardownSoundSubsystem(void);
void ClearMixerChannel(short channel);

#endif
