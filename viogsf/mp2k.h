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


void mp2k_channel_mask(struct mp2kChMskHandle* handle, uint16_t channel_mask, uint16_t ch_volume);

void mp2k_init(struct mp2kChMskHandle* handle);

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

struct MusicPlayerTrack
{
    uint8_t flags;
    uint8_t wait;
    uint8_t patternLevel;
    uint8_t repN;
    uint8_t gateTime;
    uint8_t key;
    uint8_t velocity;
    uint8_t runningStatus;
    uint8_t keyM;
    uint8_t pitM;
    int8_t keyShift;
    int8_t keyShiftX;
    int8_t tune;
    uint8_t pitX;
    int8_t bend;
    uint8_t bendRange;
    uint8_t volMR;
    uint8_t volML;
    uint8_t vol;
    uint8_t volX;
    int8_t pan;
    int8_t panX;
    int8_t modM;
    uint8_t mod;
    uint8_t modT;
    uint8_t lfoSpeed;
    uint8_t lfoSpeedC;
    uint8_t lfoDelay;
    uint8_t lfoDelayC;
    uint8_t priority;
    uint8_t pseudoEchoVolume;
    uint8_t pseudoEchoLength;
    uint32_t chan;
    uint32_t tone;
    uint8_t gap[10];
    uint16_t unk_3A;
    uint32_t unk_3C;
    uint32_t cmdPtr;
    uint32_t patternStack[3];
};