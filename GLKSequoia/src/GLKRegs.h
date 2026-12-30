#ifndef GLK_REGS_H
#define GLK_REGS_H

#include <stdint.h>

// Target Hardware: HP Slim Desktop S01-aD0xxx (Board 8648)
// Intel Celeron J4025 / Intel UHD Graphics 600 (Gemini Lake Refresh, Gen9LP, 12 EU)
static constexpr uint16_t kGLKVendorID        = 0x8086;
static constexpr uint16_t kGLKDeviceID_UHD600 = 0x3185;
static constexpr uint16_t kHPSubsysVendorID   = 0x103C;
static constexpr uint16_t kHP8648SubsysDevID  = 0x8648;
static constexpr uint8_t  kGLKRefreshRevID    = 0x06;

// PCI Configuration Space Offsets (Intel IGD)
static constexpr uint8_t kPCIRegGGC   = 0x50; // GMCH Graphics Control (16-bit)
static constexpr uint8_t kPCIRegBDSM  = 0x5C; // Base of Data Stolen Memory (32-bit)
static constexpr uint8_t kPCIRegASLS  = 0xFC; // OpRegion / VBT Base Physical Address (32-bit)

// BAR0 MMIO Offsets (Verified against Linux drm/i915 for Broxton / Gemini Lake)
static constexpr uint32_t kRegCDCLK_CTL       = 0x46000;
static constexpr uint32_t kRegBXT_DE_PLL_EN   = 0x46070;
static constexpr uint32_t kRegBXT_DE_PLL_CTL  = 0x6D000;

// Port PLL Enable Registers (DDI A / B / C)
static constexpr uint32_t kRegPORT_PLL_A      = 0x46074;
static constexpr uint32_t kRegPORT_PLL_B      = 0x46078;
static constexpr uint32_t kRegPORT_PLL_C      = 0x4607C;
static constexpr uint32_t kPortPLLEnableBit   = (1u << 31);
static constexpr uint32_t kPortPLLLockBit     = (1u << 30);

// DDI Buffer Control Registers (Port A / B / C, stride 0x100)
static constexpr uint32_t kRegDDI_BUF_CTL_A   = 0x64000;
static constexpr uint32_t kRegDDI_BUF_CTL_B   = 0x64100;
static constexpr uint32_t kRegDDI_BUF_CTL_C   = 0x64200;
static constexpr uint32_t kDDIBufEnableBit    = (1u << 31);

// Per-Pipe Register Bases (Pipe A = 0, Pipe B = 1, Pipe C = 2; stride 0x1000)
static constexpr uint32_t kPipeStride         = 0x1000;
static constexpr uint32_t kRegPIPESRC_A       = 0x6001C;
static constexpr uint32_t kRegTRANS_DDI_A     = 0x60400;
static constexpr uint32_t kRegPIPECONF_A      = 0x70008;
static constexpr uint32_t kRegPLANE_CTL_1_A   = 0x70180;
static constexpr uint32_t kRegPLANE_STRIDE_1A = 0x70188;
static constexpr uint32_t kRegPLANE_SIZE_1_A  = 0x70190;
static constexpr uint32_t kRegPLANE_SURF_1_A  = 0x7019C;

static constexpr uint32_t kPipeConfEnableBit  = (1u << 31);
static constexpr uint32_t kPipeConfStateBit   = (1u << 30);
static constexpr uint32_t kTransDDIEnableBit  = (1u << 31);
static constexpr uint32_t kPlaneCtlEnableBit  = (1u << 31);

// Gen9 / Gemini Lake GGC Stolen Memory (GMS) Decoder (returns MB)
static inline uint32_t decodeGLKStolenMB(uint16_t ggc) {
    uint32_t gms = (ggc >> 8) & 0xFFu;
    if (gms >= 0x01u && gms <= 0x10u) {
        return gms * 32u;
    }
    if (gms >= 0xF0u && gms <= 0xFEu) {
        return (gms - 0xEFu) * 4u;
    }
    return 0u;
}

// Gen9 / Gemini Lake GGMS Decoder (GTT memory in MB)
static inline uint32_t decodeGLKGttMB(uint16_t ggc) {
    uint32_t ggms = (ggc >> 6) & 0x3u;
    if (ggms == 0u) return 0u;
    return 1u << ggms; // 1->2MB, 2->4MB, 3->8MB
}

// Decode TRANS_DDI_FUNC_CTL DDI Mode field (bits [26:24])
static inline const char *decodeTransDDIMode(uint32_t val) {
    switch ((val >> 24) & 0x7u) {
        case 0: return "HDMI";
        case 1: return "DVI";
        case 2: return "DP-SST";
        case 3: return "DP-MST";
        default: return "Unknown";
    }
}

// Decode TRANS_DDI_FUNC_CTL Port Select field (bits [30:28])
static inline const char *decodeTransDDIPort(uint32_t val) {
    switch ((val >> 28) & 0x7u) {
        case 0: return "None/eDP-A";
        case 1: return "Port-B";
        case 2: return "Port-C";
        case 3: return "Port-D";
        case 4: return "Port-E";
        default: return "Reserved";
    }
}

#endif // GLK_REGS_H
