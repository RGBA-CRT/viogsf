#include <stdbool.h>
#include <stdint.h>

#include "vbam/gba/Globals.h"

struct mp2kChMskHandle {
  bool inspected;
  bool enable;
  GBASystem* gba;
  const uint8_t* rom;
  size_t romsize;
  uint32_t m4aSongNumStart_ofs;
  uint32_t m4aMPlayVolumeControl_ofs;
  uint32_t music_player_table_addr;
  uint32_t song_table_addr;
  uint32_t song_table_max;
  uint16_t mp_index;
  uint16_t song_no;
};
void mp2k_search(struct mp2kChMskHandle* handle, const void* rom,
                 size_t romsize, uint16_t songno, GBASystem* gba);

int mp2k_channel_mask(struct mp2kChMskHandle* handle, uint16_t channel_mask,
                      uint16_t ch_volume);

void mp2k_init(struct mp2kChMskHandle* handle);

size_t mp2k_dump_track(struct mp2kChMskHandle* handle,
                       struct MusicPlayerTrack mpt[16]);

uint32_t mp2k_dump_sound_channel(struct mp2kChMskHandle* handle,
                                 const struct MusicPlayerTrack mpt[16],
                                 size_t track_count,
                                 struct SoundChannel chan[12]);
// sizeof(MusicPlayerArea) = 0x40
struct MusicPlayerArea {
  uint32_t song_header;
  uint32_t status;
  uint8_t track_count;
  uint8_t priority;
  uint8_t cmd;
  uint8_t unk_B;
  uint32_t clock;
  uint8_t gap[8];
  uint32_t mem_acc_area;
  uint16_t unk_C[7];
  uint32_t tracks;
  uint32_t tone;
  uint32_t ident;
  uint32_t unk_D;
  uint32_t unk_E;
};

// sizeof = 12bytes
struct MusicPlayerInstances {
  uint32_t mp_area;
  uint32_t mp_track;
  uint32_t unk_A;
};

struct MusicPlayerTrack {
  /* 0x00 */ uint8_t flags;
  /* 0x01 */ uint8_t wait;
  /* 0x02 */ uint8_t patternLevel;
  /* 0x03 */ uint8_t repN;
  /* 0x04 */ uint8_t gateTime;
  /* 0x05 */ uint8_t key;
  /* 0x06 */ uint8_t velocity;
  /* 0x07 */ uint8_t runningStatus;
  /* 0x08 */ uint8_t keyM;
  /* 0x09 */ uint8_t pitM;
  /* 0x0A */ int8_t keyShift;
  /* 0x0B */ int8_t keyShiftX;
  /* 0x0C */ int8_t tune;
  /* 0x0D */ uint8_t pitX;
  /* 0x0E */ int8_t bend;
  /* 0x0F */ uint8_t bendRange;
  /* 0x10 */ uint8_t volMR;
  /* 0x11 */ uint8_t volML;
  /* 0x12 */ uint8_t vol;
  /* 0x13 */ uint8_t volX;
  /* 0x14 */ int8_t pan;
  /* 0x15 */ int8_t panX;
  /* 0x16 */ int8_t modM;
  /* 0x17 */ uint8_t mod;
  /* 0x18 */ uint8_t modT;
  /* 0x19 */ uint8_t lfoSpeed;
  /* 0x1A */ uint8_t lfoSpeedC;
  /* 0x1B */ uint8_t lfoDelay;
  /* 0x1C */ uint8_t lfoDelayC;
  /* 0x1D */ uint8_t priority;
  /* 0x1E */ uint8_t pseudoEchoVolume;
  /* 0x1F */ uint8_t pseudoEchoLength;
  /* 0x20 */ uint32_t p_chan;
  struct T_TONE_DATA {
    /* 0x21 */ uint8_t type;
    /* 0x22 */ uint8_t key;
    /* 0x23 */ uint8_t len;
    /* 0x24 */ uint8_t pan_sweep;
    /* 0x28 */ uint32_t p_wav;
    /* 0x2C */ uint8_t attack;
    /* 0x2D */ uint8_t decay;
    /* 0x2E */ uint8_t sustain;
    /* 0x2F */ uint8_t release;
  } tone;
  /* 0x30 */ uint8_t gap[10];
  /* 0x3A */ uint16_t unk_3A;
  /* 0x3C */ uint32_t unk_3C;
  /* 0x40 */ uint32_t cmdPtr;
  /* 0x44 */ uint32_t patternStack[3];
  // END 0x50
};
static_assert(sizeof(MusicPlayerTrack) == 0x50);

struct SoundChannel {
  uint8_t statusFlags;  // 1byte
  uint8_t type;
  uint8_t rightVolume;
  uint8_t leftVolume;
  uint8_t attack;
  uint8_t decay;
  uint8_t sustain;
  uint8_t release;
  uint8_t key;  // midi key as it was translated into final pitch
  uint8_t envelopeVolume;
  uint8_t envelopeVolumeRight;
  uint8_t envelopeVolumeLeft;
  uint8_t pseudoEchoVolume;
  uint8_t pseudoEchoLength;
  uint8_t dummy1;
  uint8_t dummy2;
  uint8_t gateTime;
  uint8_t midiKey;  // midi key as it was used in the track data
  uint8_t velocity;
  uint8_t priority;
  uint8_t rhythmPan;            // 21byte
  uint8_t dummy3[3];            // 24byte
  uint32_t count;               // 28
  uint32_t fw;                  // 32
  uint32_t frequency;           // 36
  uint32_t p_wav;               // 40
  uint32_t p_currentPointer;    // 44
  uint32_t p_track;             // 48
  uint32_t prevChannelPointer;  // 52
  uint32_t nextChannelPointer;  // 56
  uint32_t dummy4;              // 60
  uint16_t xpi;                 // 62
  uint16_t xpc;                 // 64
};
static_assert(sizeof(SoundChannel) == 0x40);
