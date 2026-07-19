// MusicPlayer2000のチャンネルマスクを実現するモジュール
// reference:
// https://github.com/loveemu/saptapper/
// https://loveemu.github.io/vgmdocs/Summary_of_GBA_Standard_Sound_Driver_MusicPlayer2000.ja-JP.html

#include "mp2k.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include "vbam/gba/GBA.h"
#include "vbam/gba/GBAinline.h"

extern void dlog(const char* format, ...);

void Dump(const uint8_t* buf, size_t size, uint32_t adr);
void DumpGba(GBASystem* gba, uint32_t adr, size_t size);

#define SONG_LIST_LIMIT 0x10000

#define MPT_FLAGS_ENABLE 0x80

// オペランド部分はチェックしない
static const uint8_t m4aSongNumStartPattern[] = {
    0x00, 0xb5,  // push
    0x00, 0x04,  // lsl
    0x07, 0x4a,  // ldr
    0x08, 0x49,  // ldr
    0x40, 0x0b,  // lsr
    0x40, 0x18,  // add
    0x83, 0x88,  // ldrh
    0x59, 0x00,  // lsl
    0xc9, 0x18,  // add
    0x89, 0x00,  // lsl
    0x89, 0x18,  // add
    0x0a, 0x68,  // ldr
    0x01, 0x68,  // ldr
    0x10, 0x1c,  // add
    0x00, 0xf0,  // bll
};
unsigned m4aSongNumStartPatternAllowDiff = 8;

static const uint8_t m4aMPlayVolumeControlPattern[] = {
    0xf0, 0xb5, /* push       {r4,r5,r6,r7,lr} */
    0x4f, 0x46, /* mov        r7,r9 */
    0x46, 0x46, /* mov        r6,r8 */
    0xc0, 0xb4, /* push       {r6,r7} */
    0x04, 0x1c, /* add        r4,mplayInfo,#0x0 */
    0x09, 0x04, /* lsl        trackBits,trackBits,#0x10 */
    0x0f, 0x0c, /* lsr        r7,trackBits,#0x10 */
    0x12, 0x06, /* lsl        volume,volume,#0x18 */
    0x16, 0x0e, /* lsr        r6,volume,#0x18 */
    0x63, 0x6b, /* ldr        r3,[r4,#0x34] */
};
unsigned m4aMPlayVolumeControlPatternAllowDiff = 4;

bool thumb1_inst_pattern_cmp(const uint8_t* mem, const uint8_t* target,
                             size_t target_size, unsigned diff_allow) {
  unsigned diff = 0;
  for (size_t i = 0; i < target_size; i += 2) {
    if (mem[i] != target[i]) {
      diff++;
    }
    if (diff >= diff_allow) {
      return false;
    }
  }
  return true;
}

bool thumb1_search(const void* mem, size_t memsize, size_t offset,
                   const void* target, size_t target_size, unsigned target_diff,
                   const void** p_found_offset) {
  const uint8_t* _mem = (const uint8_t*)mem;
  const uint8_t* _target = (const uint8_t*)target;
  for (size_t i = offset; i < memsize; i++) {
    if (_mem[i] == _target[0]) {
      if (thumb1_inst_pattern_cmp(&_mem[i], _target, target_size,
                                  target_diff)) {
        if (p_found_offset) {
          *p_found_offset = &_mem[i];
        }
        return true;
      }
    }
  }
  return false;
}

uint32_t read_rom32(const void* rom, size_t romsize, size_t offset) {
  if (offset > romsize) {
    return 0;
  }
  return *(uint32_t*)(&((uint8_t*)rom)[offset]);
}

#define GBA_ROM_SIZE_MAX 0x2000000 - 1
#define GBA_ROM_START 0x08000000
#define GBA_ROM_END (GBA_ROM_START + GBA_ROM_SIZE_MAX)

bool is_rom_addr(uint32_t ptr) {
  return (ptr >= GBA_ROM_START) && (ptr <= GBA_ROM_END);
}
bool is_wram_32_addr(uint32_t ptr) {
  return (ptr >= 0x03000000) && (ptr <= 0x03007FFF);
}
bool is_wram_256_addr(uint32_t ptr) {
  return (ptr >= 0x02000000) && (ptr <= 0x0203FFFF);
}
bool is_wram_addr(uint32_t ptr) {
  return is_wram_32_addr(ptr) || is_wram_256_addr(ptr);
}

uint32_t read_rom_ptr32(const void* rom, size_t romsize, size_t offset) {
  uint32_t ptr = read_rom32(rom, romsize, offset);
  if (!is_rom_addr(ptr)) {
    return 0;
  }
  uint32_t ptr_ofs = ptr & (GBA_ROM_SIZE_MAX - 1);
  uint32_t ret = read_rom32(rom, romsize, ptr_ofs);
  dlog("rom_ofs=%x ptr=%x ofs=%x --> ret %x\n", offset, ptr, ptr_ofs, ret);
  return ret;
}

struct __attribute__((__packed__)) SongTableEntry {
  uint32_t song_header_adr;
  uint16_t ms;
  uint16_t me;
};

#define to_rom_ofs(x) (x & GBA_ROM_SIZE_MAX)
#define to_rom_adr(x) (x | GBA_ROM_START)
#define MP2K_IDENT 0x68736d53

// return: 1=OK, 0=EntryEmpty, -1=may be out of range
int get_song_table_entry(struct mp2kChMskHandle* handle, size_t index,
                         const struct SongTableEntry** p_entry, bool print) {
  if (!is_rom_addr(handle->song_table_addr)) return -1;

  size_t entry_ofs = to_rom_ofs(handle->song_table_addr) +
                     index * sizeof(struct SongTableEntry);
  if (handle->romsize <= entry_ofs ||
      handle->romsize < entry_ofs + sizeof(struct SongTableEntry)) {
    return -1;
  }

  auto entry = (const struct SongTableEntry*)(&handle->rom[entry_ofs]);
  if (print)
    dlog("%s: %4d %8x %4x %4x", __func__, index, entry->song_header_adr,
         entry->ms, entry->me);
  if (!entry->song_header_adr) {
    if (print) dlog(" ---> skip\n");
    // nullは未収録扱い
    return 0;
  }
  if (!is_rom_addr(entry->song_header_adr) ||
      (to_rom_ofs(entry->song_header_adr) > handle->romsize)) {
    if (print) dlog(" ---> rom over\n");
    return -1;
  }
  // todo:mp2ktoolだとアラインチェックもやっている
  if (entry->ms > 32 || entry->me > 32) {
    if (print) dlog(" ---> MusicPlayer number error.\n");
    return -1;
  }

  if (p_entry) *p_entry = entry;
  if (print) dlog("\n");
  return 1;
}

uint32_t get_songlist_max(struct mp2kChMskHandle* handle) {
  uint32_t i = 0;
  uint16_t max_ms = 0;
  const struct SongTableEntry* entry;
  for (i = 0; i < SONG_LIST_LIMIT; i++) {
    int ret = get_song_table_entry(handle, i, &entry, false);
    if (ret > 0 && entry) {
      if (max_ms < entry->ms) max_ms = entry->ms;
    }
    if (ret < 0) break;
  }
  dlog("%s: song=%u max_ms=%u\n", __func__, i, max_ms);
  return i;
}

// mp_addr間違っているので直す。
// 今は mp_tableの0をmp_instanceの0と同一視してしまっている
#define CPUGetAddress(gba, addr)                     \
  (((u32*)&(gba)->map[(addr) >> 24].address[(addr) & \
                                            (gba)->map[(addr) >> 24].mask]))

struct MusicPlayerArea* mp_instance(struct mp2kChMskHandle* handle,
                                    uint16_t mp_index) {
  uint32_t read_pointer =
      handle->music_player_table_addr + mp_index * sizeof(MusicPlayerInstances);
  uint32_t mp_area_addr = CPUReadMemoryQuick(handle->gba, read_pointer);
  if (!is_wram_addr(mp_area_addr)) {
    dlog("%s: MusicPlayer work area is not on RAM. %x[%d]=%x --> %x\n",
         __func__, handle->music_player_table_addr, mp_index, read_pointer,
         mp_area_addr);
    return NULL;
  }

  // dlog("%s: MusicPlayerArea. %x[%d]=%x --> %x\n", __func__,
  //      handle->music_player_table_addr, mp_index, read_pointer,
  //      mp_area_addr);
  return (struct MusicPlayerArea*)CPUGetAddress(handle->gba, mp_area_addr);
}

void _mp2k_search(struct mp2kChMskHandle* handle, const void* rom,
                  size_t romsize, uint16_t songno, GBASystem* gba) {
  auto _rom8 = (const uint8_t*)rom;
  handle->enable = false;
  handle->gba = gba;
  handle->rom = (const uint8_t*)rom;
  handle->romsize = romsize;
  handle->song_no = songno;

  // 基本的な曲セレクト関数を検索。saptapperなどで実績のある方法。
  const void* found = NULL;
  if (!thumb1_search(rom, romsize, 0, m4aSongNumStartPattern,
                     sizeof(m4aSongNumStartPattern),
                     m4aSongNumStartPatternAllowDiff, &found)) {
    dlog("%s: m4aSongNumStartPattern not found.\n", __func__);
    return;
  }
  handle->m4aSongNumStart_ofs = (intptr_t)found - (intptr_t)rom;

  // m4aSongNumStartのリテラルプールからMusicPlayerインスタンスアドレスを取得
  handle->music_player_table_addr =
      CPUReadMemoryQuick(gba, to_rom_adr(handle->m4aSongNumStart_ofs + 0x24));
  if (!is_rom_addr(handle->music_player_table_addr)) {
    dlog("%s: MusicPlayerInstance table is not on ROM. %x\n", __func__,
         handle->music_player_table_addr);
    return;
  }

  // m4aSongNumStartのリテラルプールからSongTableROMアドレスを取得
  handle->song_table_addr =
      CPUReadMemoryQuick(gba, to_rom_adr(handle->m4aSongNumStart_ofs + 0x28));
  if (!is_rom_addr(handle->song_table_addr)) {
    dlog("%s: song table is not on ROM. %x\n", __func__,
         handle->song_table_addr);
    return;
  }

  // song tableの長さ推測
  handle->song_table_max = get_songlist_max(handle);

  // ボリュームコントロール関数を検索
  if (!thumb1_search(rom, romsize, 0, m4aMPlayVolumeControlPattern,
                     sizeof(m4aMPlayVolumeControlPattern),
                     m4aMPlayVolumeControlPatternAllowDiff, &found)) {
    dlog("%s: m4aMPlayVolumeControlPattern not found.\n", __func__);
    // ボリュームコントロール関数は通常カバレッジに入ってこないのでOptimizeツールをかけると
    // 削除されてしまうので、エミュの外側から制御するようにした。
    // 実験目的で検索は行うが、見つからなくても不問とする。
    // return;
  }
  handle->m4aMPlayVolumeControl_ofs = (intptr_t)found - (intptr_t)rom;

  // MusicPlayerインスタンスの特定
  {
    // song_noからsong_tableを引く
    const struct SongTableEntry* st = NULL;
    if (get_song_table_entry(handle, handle->song_no, &st, true) <= 0) {
      dlog("%s: current song is not found in song_table.\n", __func__);
      return;
    }
    handle->mp_index = st->ms;

    // Verify: MusicPlayerインスタンスが目的のsong_noを指しているか確認
    auto mpa = mp_instance(handle, handle->mp_index);
    if (mpa) {
      if (mpa->ident != MP2K_IDENT) {
        dlog("%s: #### WARNING #### ident missmatch=%x (ideal %x)\n", __func__,
             mpa->ident, MP2K_IDENT);
      }
      if (mpa->song_header != st->song_header_adr) {
        dlog(
            "%s: #### WARNING #### song header missmatch. MusicPlayer[%d]:%x "
            "vs SongTable[%d]:%x\n",
            __func__, handle->mp_index, mpa->song_header, handle->song_no,
            st->song_header_adr);
        // return;
      }
    }
  }

  handle->enable = true;
  return;
}

void mp2k_search(struct mp2kChMskHandle* handle, const void* rom,
                 size_t romsize, uint16_t songno, GBASystem* gba) {
  _mp2k_search(handle, rom, romsize, songno, gba);
  dlog(
      "%s: m4aSongNumStart=%x m4aMPlayVolumeControl=%x songTable=%x mpTbl=%x "
      "song=%d mp_idx=%d\n",
      __func__, handle->m4aSongNumStart_ofs, handle->m4aMPlayVolumeControl_ofs,
      handle->song_table_addr, handle->music_player_table_addr, handle->song_no,
      handle->mp_index);

  if (handle->enable) {
    dlog("\nfound m4aSongNumStart:\n");
    DumpGba(gba, to_rom_adr(handle->m4aSongNumStart_ofs),
            sizeof(m4aSongNumStartPattern));
    dlog("m4aSongNumStartPattern:\n");
    Dump(m4aSongNumStartPattern, sizeof(m4aSongNumStartPattern), 0);

    uint8_t diff_buf[sizeof(m4aSongNumStartPattern)];
    unsigned diff = 0;
    for (size_t i = 0; i < sizeof(diff_buf); i++) {
      if (m4aSongNumStartPattern[i] !=
          CPUReadByteQuick(gba, to_rom_adr(handle->m4aSongNumStart_ofs + i))) {
        diff++;
        diff_buf[i] = 0xFF;
      } else {
        diff_buf[i] = 0x00;
      }
    }
    dlog("Diff pattern: count=%u\n", diff);
    Dump(diff_buf, sizeof(diff_buf), 0);

    dlog("\nsongTable:\n");
    DumpGba(gba, handle->song_table_addr, 32);

    dlog("\nMusicPlayerArea: #%d\n", handle->mp_index);
    Dump((uint8_t*)mp_instance(handle, handle->mp_index),
         sizeof(MusicPlayerArea), 0);

    // uint32_t song_header_addr =
    //     CPUReadMemoryQuick(gba, handle->music_player_table_addr);
    // if (is_rom_addr(song_header_addr)) {
    //   dlog("\nSongHeader:\n");
    //   DumpGba(gba, song_header_addr, 32);
    // }
  }
}

// return: 0=ok, minus=error, other=retry
int mp2k_channel_mask(struct mp2kChMskHandle* handle, uint16_t channel_mask,
                      uint16_t ch_volume) {
  if (!handle->enable) {
    return -1;
  }
  struct MusicPlayerArea* mp = mp_instance(handle, handle->mp_index);
  if (!mp) {
    return -4;
  }
  if (mp->ident != MP2K_IDENT) {
    dlog("########## %s: ident missmatch. please retry.\n", __func__);
    return 1;
  }

  uint32_t track_count = mp->track_count;
  uint16_t bitmask = 1;
  uint32_t track_ptr = mp->tracks;
  if (!is_wram_addr(track_ptr)) {
    dlog("########## %s: invalid track pointer: %x\n", __func__, track_ptr);
    return -2;
  }
  if (track_count > 16) {
    dlog("########## %s: too many tracks: %x\n", __func__, track_count);
    return -3;
  }

  uint8_t new_volume = 0;
  for (size_t i = 0; i < track_count; i++) {
    if (channel_mask & bitmask) {
      new_volume = (uint8_t)(ch_volume >> 8);
    } else {
      new_volume = 0x40;
    }
    // dlog("new_vol %d=%x\n", i, new_volume);

    uint8_t flag = CPUReadByteQuick(handle->gba, track_ptr);
    if (flag & MPT_FLAGS_ENABLE) {
      CPUWriteByte(handle->gba, track_ptr, flag | 3);
      CPUWriteByte(handle->gba, track_ptr + 19, new_volume);
    } else {
      // dlog("track %d is not exist\n", i);
    }

    // dlog("####### %d =============\n", i);
    // DumpGba(handle->gba, track_ptr, 64);
    bitmask <<= 1;
    track_ptr += 80;
  }
  dlog("%s: done.\n", __func__);

  return 0;
}

void Dump(const uint8_t* buf, size_t size, uint32_t adr) {
  if (!buf) {
    dlog("%s: NULL\n", __func__);
  }
  size_t ofs = 0;
  do {
    dlog("%08x: ", adr + ofs);
    for (size_t i = 0; i < 16; i++) {
      dlog("%02x ", buf[ofs + i]);
    }
    for (size_t i = 0; i < 16; i++) {
      uint8_t c = buf[ofs + i];
      if ((c < 0x20) || (c > 0x7F)) c = '.';
      dlog("%c", c);
    }
    ofs += 16;
    dlog("\n");
  } while (ofs < size);
}

void DumpGba(GBASystem* gba, uint32_t adr, size_t size) {
  size_t ofs = 0;
  do {
    dlog("%08x: ", adr + ofs);
    for (size_t i = 0; i < 16; i++) {
      dlog("%02x ", CPUReadByteQuick(gba, adr + ofs + i));
    }
    for (size_t i = 0; i < 16; i++) {
      uint8_t c = CPUReadByteQuick(gba, adr + ofs + i);
      if ((c < 0x20) || (c > 0x7F)) c = '.';
      dlog("%c", c);
    }
    ofs += 16;
    dlog("\n");
  } while (ofs < size);
}

void mp2k_init(struct mp2kChMskHandle* handle) {
  memset(handle, 0x00, sizeof(struct mp2kChMskHandle));
}

size_t mp2k_dump_track(struct mp2kChMskHandle* handle,
                       struct MusicPlayerTrack mpt[16]) {
  assert(handle->enable);

  struct MusicPlayerArea* mp = mp_instance(handle, handle->mp_index);
  if (!mp) {
    return 0;
  }

  // if (mp->ident != MP2K_IDENT) {
  //   dlog("########## %s: ident missmatch. please retry.\n", __func__);
  //   return 1;
  // }

  uint32_t track_count = mp->track_count;
  uint32_t track_ptr = mp->tracks;
  if (!is_wram_addr(track_ptr)) {
    return 0;
  }
  if (track_count > 16) {
    track_count = 16;
  }

  uint32_t* dump_ram_addr = CPUGetAddress(handle->gba, track_ptr);
  // dlog("trk=%d d=%p gba=%x\n", track_count, dump_ram_addr, track_ptr);
  memcpy(mpt, dump_ram_addr, sizeof(MusicPlayerTrack) * track_count);
  // dlog("cpy end\n");

  return track_count;
}

#define SOUND_CHANNEL_ARRAY_OFFSET 0x50
bool mp2k_update_sound_info_address(struct mp2kChMskHandle* handle,
                            const struct MusicPlayerTrack mpt[16],
                            size_t track_count) {
  if(!handle->sound_info_found){
    // find SoundChannel struct origin
    uint32_t min_track = 0xFFFFFFFF;
    for (size_t i = 0; i < track_count; i++) {
      if ((mpt[i].flags & MPT_FLAGS_ENABLE) && mpt[i].p_chan) {
        if (min_track > mpt[i].p_chan) min_track = mpt[i].p_chan;
      }
    }

    if (!is_wram_addr(min_track)) {
      // NOT FOUND.
      return false;
    }

    // Get host pointer of MusicPlayerTrack.
    uint32_t* dump_ram_addr = CPUGetAddress(handle->gba, min_track);
    if (!dump_ram_addr) {
      dlog("%s: range err %x\n", __func__, min_track);
      return false;
    }

    handle->p_sound_channel_gba = min_track;
    handle->p_sound_channel_pc = dump_ram_addr;

    // try to detect SoundInfo struct(it contains SoundChannel[12])
    // やっていることはcontainer_of。SoundChannel[0]の位置からSoundInfoを逆引きしている。
    // カスタムサウンドドライバや、GBC音源が常に鳴っていて低めのメモリアドレスだったらうまくいかないかも     
    if (!is_wram_addr(min_track - SOUND_CHANNEL_ARRAY_OFFSET)) {
      // RAM address over.
      return true;
    }
    SoundInfo* si = (SoundInfo*)((intptr_t)dump_ram_addr - SOUND_CHANNEL_ARRAY_OFFSET);
    if(si->ident == MP2K_IDENT){
      // IDENTが見つかったら、次回からはキャッシュした値を使う。
      dlog("%s: SoundInfo found. cached. p_gba=%x\n", __func__, handle->p_sound_channel_gba);
      handle->sound_info_found = true;
    }
    
    uint32_t* cgb_addr = CPUGetAddress(handle->gba, si->p_cgb_ch);
    if (!cgb_addr) {
      dlog("%s: cgb range err %x\n", __func__, si->p_cgb_ch);
      return true;
    }

    handle->p_cgb_channel_gba = si->p_cgb_ch;
    handle->p_cgb_channel_pc = cgb_addr;

    return true;
  }else{
    return true;
  }
}

uint32_t mp2k_dump_sound_channel(struct mp2kChMskHandle* handle,
                                 struct SoundChannel chan[GBA_PCM_CH_MAX]) {
  if (handle->p_sound_channel_pc) {
    memcpy(chan, handle->p_sound_channel_pc, (sizeof(SoundChannel) * GBA_PCM_CH_MAX));
  }
  return handle->p_sound_channel_gba;
}

uint32_t mp2k_dump_cgb_channel(struct mp2kChMskHandle* handle,
                                 struct CgbChannel cgb_ch[GBA_CGB_CH_MAX]) {
  if (handle->p_cgb_channel_pc) {
    memcpy(cgb_ch, handle->p_cgb_channel_pc, (sizeof(CgbChannel) * GBA_CGB_CH_MAX));
  }
  return handle->p_cgb_channel_gba;
}