#include <stdbool.h>
#include <stdint.h>

#include "vbam/gba/Globals.h"
#define GBA_TRACK_MAX 16
#define GBA_PCM_CH_MAX 12
#define GBA_CGB_CH_MAX 4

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
  bool sound_info_found;
  const void* p_sound_channel_pc;
  uint32_t p_sound_channel_gba;
  const void* p_cgb_channel_pc;
  uint32_t p_cgb_channel_gba;
};

void mp2k_search(struct mp2kChMskHandle* handle, const void* rom,
                 size_t romsize, uint16_t songno, GBASystem* gba);

int mp2k_channel_mask(struct mp2kChMskHandle* handle, uint16_t channel_mask,
                      uint16_t ch_volume);

void mp2k_init(struct mp2kChMskHandle* handle);

size_t mp2k_dump_track(struct mp2kChMskHandle* handle,
                       struct MusicPlayerTrack mpt[16]);

bool mp2k_update_sound_info_address(struct mp2kChMskHandle* handle,
                                    const struct MusicPlayerTrack mpt[16],
                                    size_t track_count);
uint32_t mp2k_dump_sound_channel(struct mp2kChMskHandle* handle,
                                 struct SoundChannel chan[GBA_PCM_CH_MAX]);
uint32_t mp2k_dump_cgb_channel(struct mp2kChMskHandle* handle,
                               struct CgbChannel cgb_ch[GBA_CGB_CH_MAX]);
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
    /* 0x24 */ uint8_t type;
    /* 0x25 */ uint8_t key;
    /* 0x26 */ uint8_t len;
    /* 0x27 */ uint8_t pan_sweep;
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
  /* 0x00 */ uint8_t statusFlags;  // 1byte
  /* 0x01 */ uint8_t type;
  /* 0x02 */ uint8_t rightVolume;
  /* 0x03 */ uint8_t leftVolume;
  /* 0x04 */ uint8_t attack;
  /* 0x05 */ uint8_t decay;
  /* 0x06 */ uint8_t sustain;
  /* 0x07 */ uint8_t release;
  /* 0x08 */ uint8_t key;  // midi key as it was translated into final pitch
  /* 0x09 */ uint8_t envelopeValueRatio; // 0x00-0xFF ratio
  /* 0x0A */ uint8_t envelopeVolumeRight;
  /* 0x0B */ uint8_t envelopeVolumeLeft;
  /* 0x0C */ uint8_t pseudoEchoVolume;
  /* 0x0D */ uint8_t pseudoEchoLength;
  /* 0x0E */ uint8_t dummy1;
  /* 0x0F */ uint8_t dummy2;

  /* 0x10 */ uint8_t gateTime;
  /* 0x11 */ uint8_t midiKey;  // midi key as it was used in the track data
  /* 0x12 */ uint8_t velocity;
  /* 0x13 */ uint8_t priority;
  /* 0x14 */ uint8_t rhythmPan;            // 21byte
  /* 0x15 */ uint8_t dummy3[3];            // 24byte
  /* 0x18 */ uint32_t count;               // 28
  /* 0x1C */ uint32_t fw;                  // 32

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

struct CgbChannel {
  uint8_t dummy[32];
  uint32_t freq;
  uint32_t dummy2[7];
};
static_assert(sizeof(CgbChannel) == 0x40);

struct SoundInfo {
  uint32_t ident;
  uint8_t dummy[12];

  uint32_t pcmSamplesPerVBlank;
  uint32_t pcmFreq;
  uint32_t divFreq;
  uint32_t p_cgb_ch;

  uint32_t dummy2[2 + 4 + 2];
  uint8_t dummy3[16];

  uint8_t dummy4[16];

  struct SoundChannel chans[GBA_PCM_CH_MAX];
};

// struct TrackKeyInfo {
//   struct KeyInfo {
//     uint32_t frequency;
//     uint8_t key;  // midi key as it was translated into final pitch
//     uint8_t midiKey;  // midi key as it was used in the track data
//   } keys[12];
// };