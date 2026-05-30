#define XSFDRIVER_VERSIONS "0.08"
#define XSFDRIVER_MODULENAME "viogsf.bin"
#define XSFDRIVER_ENTRYNAME "XSFSetup"
#define XSFDRIVER_ISSYSTEMTAG(taglen, tag) (((taglen) > 0) && ((tag)[0] == '_'))
#define XSFDRIVER_GUID1 { 0x05dc1f04, 0xf5aa, 0x4e95, { 0x8a, 0x09, 0xea, 0xab, 0x12, 0xed, 0x6f, 0x24 } } /* {05DC1F04-F5AA-4e95-8A09-EAAB12ED6F24} */
#define XSFDRIVER_GUID2 { 0x46158956, 0xa4ae, 0x479f, { 0xac, 0x13, 0xc1, 0x89, 0x43, 0x7e, 0x19, 0x21 } } /* {46158956-A4AE-479f-AC13-C189437E1921} */
#define XSFDRIVER_CHANNELMAP { { 1, "Square 1" } , { 1, "Square 2" } , { 1, "Wave Pattern" } , { 1, "Noise" } , { 1, "PCM A" } , { 1, "PCM B" } , { 0, 0 } }
#define XSFDRIVER_SIMPLENAME "GSF Decoder"
#define XSFDRIVER_EXTENDPARAM1NAME L"Filtering"
#define XSFDRIVER_EXTENDPARAM1LABEL L"Filtering(0.5:default)"
#define XSFDRIVER_EXTENDPARAM1DEFAULT L"0.5"
#define XSFDRIVER_EXTENDPARAM2NAME L"Declicking"
#define XSFDRIVER_EXTENDPARAM2LABEL L"Declicking(1:on)"
#define XSFDRIVER_EXTENDPARAM2DEFAULT L"1"


#define VBAM_NAME "VBA-M"
#define VBAM_VERSIONS "r956"
#define VBAM_COPYRIGHT "Copyright (C) VBA-M development team , Forgotten and the VBA development team"

#define WINAMPPLUGIN_COPYRIGHT VBAM_COPYRIGHT
#define WINAMPPLUGIN_NAME "GSF Decoder " XSFDRIVER_VERSIONS "/ " VBAM_NAME " " VBAM_VERSIONS " (x86)"
#define WINAMPPLUGIN_EXTS "GSF;MINIGSF\0Gameboy Advance Sound Format files(*.GSF;*.MINIGSF)\0\0\0"
#define WINAMPPLUGIN_TAG_XSFBY "gsfby"

#define KBMEDIAPLUGIN_VERSION 8
#define KBMEDIAPLUGIN_COPYRIGHT VBAM_COPYRIGHT
#define KBMEDIAPLUGIN_NAME "GSF plugin " XSFDRIVER_VERSIONS " / " VBAM_NAME " " VBAM_VERSIONS
#define KBMEDIAPLUGIN_EXTS(n)	\
	static const char n##_gsfext[] = ".gsf";	\
	static const char n##_minigsfext[] = ".minigsf";	\
	static const char * const (n) [] = {	\
		n##_gsfext,	\
		n##_minigsfext,	\
		0,	\
	};

#define FOOBAR2000COMPONENT_NAME "GSF decoder / " VBAM_NAME " " VBAM_VERSIONS
#define FOOBAR2000COMPONENT_VERSION XSFDRIVER_VERSIONS
#define FOOBAR2000COMPONENT_ABOUT VBAM_NAME " " VBAM_VERSIONS "\n" VBAM_COPYRIGHT "\n"
#define FOOBAR2000COMPONENT_TYPE "Gameboy Advance Sound Format files"
#define FOOBAR2000COMPONENT_EXTS "*.GSF;*.MINIGSF"
#define FOOBAR2000COMPONENT_EXT_CHECK (!stricmp_utf8(p_extension,"GSF") || !stricmp_utf8(p_extension,"MINIGSF"))
#define FOOBAR2000COMPONENT_ENCODING "gsf"

