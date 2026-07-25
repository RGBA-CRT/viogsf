#include "../xsfc/drvimpl.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
#include <zlib.h>

#include "../xsfc/tagget.h"
#include "mp2k.h"
#include "vbam/gba/Globals.h"
#include "vbam/gba/Sound.h"

void ChMaskInit();

void dlog(const char *format, ...)
{
	va_list ap;
	static char buf[1024];

	va_start(ap, format);
	int ret = vsnprintf(buf, sizeof(buf), format, ap);
	va_end(ap);
	if (ret >= 0)
	{
		// OutputDebugString(buf);

		DWORD dwAB;
		WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), buf, ret, &dwAB, NULL);
	}
}

static struct
{
	u8 *ptr;
	u32 len;
	u32 fil;
	u32 cur;
} buffer = {0, 0, 0, 0};

class GSFSoundDriver : public GBASoundOut
{
	void freebuffer()
	{
		if (buffer.ptr)
		{
			delete[] buffer.ptr;
			buffer.ptr = 0;
		}
		buffer.len = 0;
		buffer.fil = 0;
		buffer.cur = 0;
	}

  public:
	GSFSoundDriver() {}
	~GSFSoundDriver() { freebuffer(); }

	bool init(long sampleRate)
	{
		freebuffer();
		u32 len = (sampleRate / 10) << 2;
		buffer.ptr = new (xsfc::nothrow) u8[len];
		if (!buffer.ptr)
		{
			return false;
		}
		buffer.len = len;
		dlog("init sound buffer: %d\n", buffer.len);
		return true;
	}

	void pause() {}

	void reset() {}

	void resume() {}

	void write(const void *samples, unsigned long bytes)
	{
		u16 *finalWave = (u16 *)samples;
		int length = bytes;
		if (u32(length) > buffer.len - buffer.fil)
		{
			length = buffer.len - buffer.fil;
		}
		if (length > 0)
		{
			CopyMemory(buffer.ptr + buffer.fil, finalWave, length);
			buffer.fil += length;
		}

		// dlog("write sound buffer: %d %d %d\n", length, buffer.len,
		// buffer.fil);
	}

	void setThrottle(unsigned short throttle) {}
};

static struct
{
	unsigned char *rom;
	unsigned romsize;
	unsigned entry;
	uint16_t may_be_song_no;
} loaderwork = {0, 0, 0};

static struct
{
	GBASystem core;
	GSFSoundDriver drv;
	mp2kChMskHandle mp2k;

	bool do_channel_mask;
	uint16_t channel_mask;
	uint16_t ch_volume;
	uint32_t delay_do_chmask;
} vba_work = {};

static void load_term(void)
{
	if (loaderwork.rom)
	{
		free(loaderwork.rom);
		loaderwork.rom = 0;
	}
	loaderwork.romsize = 0;
	loaderwork.entry = 0;
}

int mapgsf(u8 *d, int l, int &s)
{
	if ((unsigned)l > loaderwork.romsize)
	{
		l = loaderwork.romsize;
	}
	if (l)
	{
		CopyMemory(d, loaderwork.rom, l);
	}
	s = l;
	return l;
}

static DWORD getdwordle(const BYTE *pData)
{
	return pData[0] | (((DWORD)pData[1]) << 8) | (((DWORD)pData[2]) << 16) |
		   (((DWORD)pData[3]) << 24);
}

static int load_map(int level, unsigned char *udata, unsigned usize)
{
	unsigned char *iptr;
	unsigned isize;
	unsigned char *xptr;
	unsigned xentry = getdwordle(udata + 0);
	unsigned xsize = getdwordle(udata + 8);
	unsigned xofs = getdwordle(udata + 4) & 0x1ffffff;
	if (level == 1)
	{
		loaderwork.entry = xentry;
		dlog("%s: first level: load entry: %x\n", __func__, loaderwork.entry);
	}
	{
		iptr = loaderwork.rom;
		isize = loaderwork.romsize;
		loaderwork.rom = 0;
		loaderwork.romsize = 0;
	}
	if (!iptr)
	{
		unsigned rsize = xofs + xsize;
		{
			rsize -= 1;
			rsize |= rsize >> 1;
			rsize |= rsize >> 2;
			rsize |= rsize >> 4;
			rsize |= rsize >> 8;
			rsize |= rsize >> 16;
			rsize += 1;
		}
		iptr = (unsigned char *)malloc(rsize + 10);
		if (!iptr)
			return XSF_FALSE;
		memset(iptr, 0, rsize + 10);
		isize = rsize;

		dlog("%s: allocate ROM: %x, rsize: %x+%x\n", __func__, rsize, xofs,
			 xsize);
	}
	else if (isize < xofs + xsize)
	{
		unsigned rsize = xofs + xsize;
		{
			rsize -= 1;
			rsize |= rsize >> 1;
			rsize |= rsize >> 2;
			rsize |= rsize >> 4;
			rsize |= rsize >> 8;
			rsize |= rsize >> 16;
			rsize += 1;
		}
		xptr = (unsigned char *)realloc(iptr, xofs + rsize + 10);
		if (!xptr)
		{
			free(iptr);
			return XSF_FALSE;
		}
		iptr = xptr;
		isize = rsize;
		dlog("%s: re-allocate ROM: %x, rsize: %x+%x\n", __func__, rsize, xofs,
			 xsize);
	}
	memcpy(iptr + xofs, udata + 12, xsize);
	{
		loaderwork.rom = iptr;
		loaderwork.romsize = isize;
	}

	if (xsize == 2)
	{
		// new saptapper
		loaderwork.may_be_song_no = getdwordle(udata + 12);
	}
	else if (xsize == 1)
	{
		// old sappy
		loaderwork.may_be_song_no = udata[12];
	}
	dlog("%s: load ROM: %x, %d bytes\n", __func__, xofs, xsize);
	return XSF_TRUE;
}

static int load_mapz(int level, unsigned char *zdata, unsigned zsize,
					 unsigned zcrc)
{
	int ret;
	int zerr;
	uLongf usize = 16;
	uLongf rsize = usize;
	unsigned char *udata;
	unsigned char *rdata;

	udata = (unsigned char *)malloc(usize);
	if (!udata)
		return XSF_FALSE;

	while (Z_OK != (zerr = uncompress(udata, &usize, zdata, zsize)))
	{
		if (Z_MEM_ERROR != zerr && Z_BUF_ERROR != zerr)
		{
			free(udata);
			return XSF_FALSE;
		}
		if (usize >= 12)
		{
			usize = getdwordle(udata + 8) + 12;
			if (usize < rsize)
			{
				rsize += rsize;
				usize = rsize;
			}
			else
				rsize = usize;
		}
		else
		{
			rsize += rsize;
			usize = rsize;
		}
		free(udata);
		udata = (unsigned char *)malloc(usize);
		if (!udata)
			return XSF_FALSE;
	}

	rdata = (unsigned char *)realloc(udata, usize);
	if (!rdata)
	{
		free(udata);
		return XSF_FALSE;
	}

	if (0)
	{
		unsigned ccrc = crc32(crc32(0L, Z_NULL, 0), rdata, usize);
		if (ccrc != zcrc)
			return XSF_FALSE;
	}

	ret = load_map(level, rdata, usize);
	free(rdata);
	return ret;
}

static int load_psf_one(int level, unsigned char *pfile, unsigned bytes)
{
	unsigned char *ptr = pfile;
	unsigned code_size;
	unsigned resv_size;
	unsigned code_crc;
	if (bytes < 16 || getdwordle(ptr) != 0x22465350)
		return XSF_FALSE;

	resv_size = getdwordle(ptr + 4);
	code_size = getdwordle(ptr + 8);
	code_crc = getdwordle(ptr + 12);

	if (resv_size)
	{
	}

	if (code_size)
	{
		ptr = pfile + 16 + resv_size;
		if (16 + resv_size + code_size > bytes)
			return XSF_FALSE;
		if (!load_mapz(level, ptr, code_size, code_crc))
			return XSF_FALSE;
	}

	return XSF_TRUE;
}

typedef struct
{
	const char *tag;
	size_t taglen;
	int level;
	int found;
} loadlibwork_t;

static int load_psf_and_libs(int level, void *pfile, unsigned bytes);

static XSFTag::enum_callback_returnvalue
load_psfcb(void *pWork, const char *pNameTop, const char *pNameEnd,
		   const char *pValueTop, const char *pValueEnd)
{
	loadlibwork_t *pwork = (loadlibwork_t *)pWork;
	XSFTag::enum_callback_returnvalue ret = XSFTag::enum_continue;
	if (pNameEnd - pNameTop == pwork->taglen &&
		!_strnicmp(pNameTop, pwork->tag, pwork->taglen))
	{
		ptrdiff_t l = pValueEnd - pValueTop;
		char *lib = (char *)malloc(l + 1);
		if (!lib)
		{
			ret = XSFTag::enum_break;
		}
		else
		{
			void *libbuf;
			unsigned libsize;
			memcpy(lib, pValueTop, l);
			lib[l] = '\0';
			if (!xsf_get_lib(lib, &libbuf, &libsize))
			{
				ret = XSFTag::enum_break;
			}
			else
			{
				if (!load_psf_and_libs(pwork->level + 1, libbuf, libsize))
					ret = XSFTag::enum_break;
				else
					pwork->found++;
				free(libbuf);
			}
			free(lib);
		}
	}
	return ret;
}

static int load_psf_and_libs(int level, void *pfile, unsigned bytes)
{
	int haslib = 0;
	loadlibwork_t work;

	work.level = level;
	work.tag = "_lib";
	work.taglen = strlen(work.tag);
	work.found = 0;

	if (level <= 10 && XSFTag::Enum(load_psfcb, &work, pfile, bytes) < 0)
		return XSF_FALSE;

	haslib = work.found;

	if (!load_psf_one(level, (unsigned char *)pfile, bytes))
		return XSF_FALSE;

	/*	if (haslib) */
	{
		int n = 2;
		do
		{
			char tbuf[16];
#ifdef HAVE_SPRINTF_S
			sprintf_s(tbuf, sizeof(tbuf), "_lib%d", n++);
#else
			sprintf(tbuf, "_lib%d", n++);
#endif
			work.tag = tbuf;
			work.taglen = strlen(work.tag);
			work.found = 0;
			if (XSFTag::Enum(load_psfcb, &work, pfile, bytes) < 0)
				return XSF_FALSE;
		} while (work.found);
	}
	return XSF_TRUE;
}

static int load_psf(void *pfile, unsigned bytes)
{
	load_term();

	return load_psf_and_libs(1, pfile, bytes);
}

static u16 getwordle(const unsigned char *pData)
{
	return pData[0] | (((u16)pData[1]) << 8);
}

// clang-format off
static double watof(const wchar_t *p)
{
	int i = 1;
	int s = 1;
	double r = 0;
	double b = 1;
	while (p && *p)
	{
		switch (*p)
		{
#if ((L'9' - L'0') == 9) && ((L'8' - L'0') == 8) && ((L'7' - L'0') == 7) && ((L'6' - L'0') == 6) && ((L'5' - L'0') == 5) && ((L'4' - L'0') == 4) && ((L'3' - L'0') == 3) && ((L'2' - L'0') == 2) && ((L'1' - L'0') == 1)
		case L'0':	case L'1':	case L'2':	case L'3':	case L'4':
		case L'5':	case L'6':	case L'7':	case L'8':	case L'9':
			r = r * 10.0 + (*p - L'0'); if (!i) b *= 0.1; break;
#else
		case L'0': r = r * 10 + 0; if (!i) b *= 0.1; break;
		case L'1': r = r * 10 + 1; if (!i) b *= 0.1; break;
		case L'2': r = r * 10 + 2; if (!i) b *= 0.1; break;
		case L'3': r = r * 10 + 3; if (!i) b *= 0.1; break;
		case L'4': r = r * 10 + 4; if (!i) b *= 0.1; break;
		case L'5': r = r * 10 + 5; if (!i) b *= 0.1; break;
		case L'6': r = r * 10 + 6; if (!i) b *= 0.1; break;
		case L'7': r = r * 10 + 7; if (!i) b *= 0.1; break;
		case L'8': r = r * 10 + 8; if (!i) b *= 0.1; break;
		case L'9': r = r * 10 + 9; if (!i) b *= 0.1; break;
#endif
		case L'.': i = 0; break;
		case L'-': s = -s; break;
		case L' ': break;
		}
		p++;
	}
	return s * r * b;
}
// clang-format on

void xsf_set_extend_param(unsigned dwId, const wchar_t *lpPtr)
{
	if (dwId == 1)
	{
		vba_work.core.soundFiltering = float(watof(lpPtr));
	}
	if (dwId == 2)
	{
		vba_work.core.soundDeclicking = watof(lpPtr) != 0;
	}
}

int xsf_start(void *pfile, unsigned bytes)
{
	if (!load_psf(pfile, bytes))
		return XSF_FALSE;

	vba_work.core.cpuIsMultiBoot = ((loaderwork.entry >> 24) == 2);

	int size = CPULoadRom(&vba_work.core, loaderwork.rom, loaderwork.romsize);

	soundInit(&vba_work.core, &vba_work.drv);
	soundReset(&vba_work.core);

	dlog("sample_rate=%d\n", soundGetSampleRate(&vba_work.core));
	vba_work.drv.init(soundGetSampleRate(&vba_work.core));

	CPUInit(&vba_work.core);
	CPUReset(&vba_work.core);

	dlog("start done\n");

	ChMaskInit();

	return XSF_TRUE;
}

extern "C" unsigned long dwChannelMute;
static unsigned long dwChannelMuteOld = 0;

int xsf_gen(void *pbuffer, unsigned samples)
{
	int ret = 0;
	u32 bytes = samples << 2;
	u8 *des = (u8 *)pbuffer;
	while (bytes > 0)
	{
		u32 remain = buffer.fil - buffer.cur;
		while (remain == 0)
		{
			buffer.cur = 0;
			buffer.fil = 0;

			if (dwChannelMuteOld != dwChannelMute)
			{
				soundSetEnable(&vba_work.core, (((dwChannelMute & 0x30) << 4) |
												(dwChannelMute & 0xf)) ^
												   0x30f);
				dwChannelMuteOld = dwChannelMute;
			}
			CPULoop(&vba_work.core, 250000);

			remain = buffer.fil - buffer.cur;
		}
		u32 len = remain;
		if (len > bytes)
		{
			len = bytes;
		}
		CopyMemory(des, buffer.ptr + buffer.cur, len);
		bytes -= len;
		des += len;
		buffer.cur += len;
		ret += len;
	}
	// dlog("%x: %d samples, ret=%d\n", pbuffer, samples, ret);

	if (!vba_work.mp2k.inspected)
	{
		mp2k_search(&vba_work.mp2k, loaderwork.rom, loaderwork.romsize,
					loaderwork.may_be_song_no, &vba_work.core);
		vba_work.mp2k.inspected = true;
		vba_work.delay_do_chmask = soundGetSampleRate(&vba_work.core) / 4;
	}
	if (vba_work.mp2k.enable && vba_work.do_channel_mask)
	{
		int ret = mp2k_channel_mask(&vba_work.mp2k, vba_work.channel_mask,
									vba_work.ch_volume);
		if (ret <= 0)
		{
			vba_work.do_channel_mask = false;
		}
		else
		{
			/* do nothing. retry ch mask next gen. */
		}
	}

	if (vba_work.delay_do_chmask)
	{
		if (vba_work.delay_do_chmask > (ret >> 2))
		{
			vba_work.delay_do_chmask -= (ret >> 2);
		}
		else
		{
			vba_work.delay_do_chmask = 0;
			vba_work.do_channel_mask = true;
		}
	}
	return ret;
}

void xsf_term(void)
{
	CPUCleanUp(&vba_work.core);
	soundShutdown(&vba_work.core);
	ChMaskInit();
	load_term();
}

void ChMaskInit()
{
	mp2k_init(&vba_work.mp2k);
	vba_work.do_channel_mask = true;
	vba_work.channel_mask = 0x0000;
	vba_work.ch_volume = 0x0100;
}

extern "C" {
#define __api_attr __stdcall
uint32_t __api_attr GetChannelCount()
{
	const uint32_t GBA_HW_SOUND_CHANNEL = 6; // sq1, 2, WM, noise, PCM1, PCM2
	return GBA_HW_SOUND_CHANNEL + (vba_work.mp2k.enable ? 16 : 0);
}

void __api_attr SetChannelMaskVolume(uint32_t volume)
{
	vba_work.ch_volume = static_cast<uint16_t>(volume >> 16);
	vba_work.do_channel_mask = true;
}

void __api_attr SetChannelMask(uint32_t chmask1, uint32_t reserved1,
							   uint32_t reserved2, uint32_t reserved3)
{
	/* chmask1:
				  bit0-3: GB sq1, sq2, WM, noise
				  bit4-5: pcmA, pcmB
				  bit6-21: mp2k 16ch
	*/
	vba_work.channel_mask = static_cast<uint16_t>((chmask1 >> 6) & 0xFFFF);
	dwChannelMute = chmask1 & 0x3F;
	vba_work.do_channel_mask = true;
}

#include <vbam/apu/Gb_Apu.h>

struct SoundStatusGba
{
	uint8_t dmg_reg[0x30];
	uint8_t agb_extend_wm[0x10];

	union {
		struct
		{
			uint8_t mp2k_enable;
			uint8_t mp2k_track_count;
			uint8_t mp2k_mp_idx;
			uint8_t sound_info_reverb;
			uint16_t mp2k_song_no;
			uint16_t mp2k_song_max;
			uint32_t mp2k_sound_channel_offset;
			uint32_t mp2k_cgb_channel_offset;
			uint32_t sound_info_pcm_freq;
		};
		uint8_t dummy[0x20];
	};

	MusicPlayerTrack mpt[GBA_TRACK_MAX];
	SoundChannel sound_channels[GBA_PCM_CH_MAX];
	CgbChannel cgb_ch[GBA_CGB_CH_MAX];
};

size_t __api_attr DumpSoundStatus(uint8_t *buf, size_t size)
{
	if (size < sizeof(SoundStatusGba) || !buf)
	{
		return 0;
	}
	auto sound_stat = (SoundStatusGba *)buf;

	const size_t dmg_reg_size =
		sizeof(sound_stat->dmg_reg) + sizeof(sound_stat->agb_extend_wm);
	for (size_t i = 0; i < dmg_reg_size; i++)
	{
		sound_stat->dmg_reg[i] =
			vba_work.core.gb_apu->read_register_backdoor(0xff10 + i);
	}

	sound_stat->mp2k_enable = vba_work.mp2k.enable;
	if (sound_stat->mp2k_enable)
	{
		sound_stat->mp2k_song_no = vba_work.mp2k.song_no;
		sound_stat->mp2k_song_max = vba_work.mp2k.song_table_max;
		sound_stat->mp2k_mp_idx = vba_work.mp2k.mp_index;

		sound_stat->mp2k_track_count =
			mp2k_dump_track(&vba_work.mp2k, sound_stat->mpt);

		mp2k_update_sound_info_address(&vba_work.mp2k, sound_stat->mpt,
									   sound_stat->mp2k_track_count);
		sound_stat->mp2k_sound_channel_offset =
			mp2k_dump_sound_channel(&vba_work.mp2k, sound_stat->sound_channels);
		sound_stat->mp2k_cgb_channel_offset =
			mp2k_dump_cgb_channel(&vba_work.mp2k, sound_stat->cgb_ch);

		sound_stat->sound_info_pcm_freq = vba_work.mp2k.pcm_freq;
		sound_stat->sound_info_reverb = vba_work.mp2k.reverb;
	}
	return sizeof(SoundStatusGba);
}
} // extern "C"
