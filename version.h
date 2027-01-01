#pragma once
#define VC_VERSION "0.1.0"
#define VC_VERSION_NUM 0,1,0,0
#define VC_WIDEN1(x) L##x
#define VC_WIDEN(x) VC_WIDEN1(x)
#define VC_VERSION_W VC_WIDEN(VC_VERSION)
