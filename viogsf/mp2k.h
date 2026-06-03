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

struct MusicPlayerInstances {
  uint32_t mp_area;
  uint32_t mp_track;
  uint32_t unk_A;
};