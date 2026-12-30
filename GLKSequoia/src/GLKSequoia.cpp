#include "GLKSequoia.hpp"
#include "GLKRegs.h"

#include <IOKit/IOLib.h>
#include <libkern/libkern.h>

#define super IOService
OSDefineMetaClassAndStructors(GLKSequoia, IOService)

bool GLKSequoia::init(OSDictionary *dictionary) {
    if (!super::init(dictionary)) {
        return false;
    }
    pciDev     = nullptr;
    bar0Map    = nullptr;
    mmioBase   = nullptr;
    bar0Length = 0;
    return true;
}

IOService *GLKSequoia::probe(IOService *provider, SInt32 *score) {
    IOService *res = super::probe(provider, score);
    if (!res) {
        return nullptr;
    }

    auto *pci = OSDynamicCast(IOPCIDevice, provider);
    if (!pci) {
        return nullptr;
    }

    const uint16_t vendor = pci->configRead16(kIOPCIConfigVendorID);
    const uint16_t device = pci->configRead16(kIOPCIConfigDeviceID);

    if (vendor != kGLKVendorID || device != kGLKDeviceID_UHD600) {
        return nullptr;
    }

    IOLog("GLKSequoia: probe matched Intel UHD Graphics 600 (PCI %04x:%04x)\n",
          vendor, device);
    return res;
}

uint32_t GLKSequoia::readMMIO32(uint32_t offset) const {
    if (!mmioBase || offset + sizeof(uint32_t) > bar0Length) {
        return 0xFFFFFFFFu;
    }
    volatile const uint32_t *reg =
        reinterpret_cast<volatile const uint32_t *>(mmioBase + offset);
    return *reg;
}

void GLKSequoia::dumpPCIAndMemoryState() {
    const uint16_t vendor    = pciDev->configRead16(kIOPCIConfigVendorID);
    const uint16_t device    = pciDev->configRead16(kIOPCIConfigDeviceID);
    const uint8_t  rev       = pciDev->configRead8(kIOPCIConfigRevisionID);
    const uint16_t subVendor = pciDev->configRead16(kIOPCIConfigSubSystemVendorID);
    const uint16_t subDevice = pciDev->configRead16(kIOPCIConfigSubSystemID);
    const uint16_t cmd       = pciDev->configRead16(kIOPCIConfigCommand);
    const uint16_t ggc       = pciDev->configRead16(kPCIRegGGC);
    const uint32_t bdsm      = pciDev->configRead32(kPCIRegBDSM) & 0xFFF00000u;
    const uint32_t asls      = pciDev->configRead32(kPCIRegASLS);

    const uint32_t stolenMB  = decodeGLKStolenMB(ggc);
    const uint32_t gttMB     = decodeGLKGttMB(ggc);
    const bool isHP8648      = (subVendor == kHPSubsysVendorID &&
                                subDevice == kHP8648SubsysDevID &&
                                rev == kGLKRefreshRevID);

    char idBuf[96];
    snprintf(idBuf, sizeof(idBuf),
             "VEN_%04X&DEV_%04X&SUBSYS_%04X%04X&REV_%02X",
             vendor, device, subDevice, subVendor, rev);

    setProperty("GLK-HardwareID", idBuf);
    setProperty("GLK-HP8648-Verified", isHP8648);
    setProperty("GLK-PCI-Command", static_cast<unsigned long long>(cmd), 16);
    setProperty("GLK-GGC-Raw", static_cast<unsigned long long>(ggc), 16);
    setProperty("GLK-Stolen-MB", static_cast<unsigned long long>(stolenMB), 32);
    setProperty("GLK-GTT-MB", static_cast<unsigned long long>(gttMB), 32);
    setProperty("GLK-BDSM-Phys", static_cast<unsigned long long>(bdsm), 32);
    setProperty("GLK-OpRegion-ASLS", static_cast<unsigned long long>(asls), 32);

    IOLog("GLKSequoia: HW=%s (HP8648=%d) CMD=0x%04x\n", idBuf, isHP8648 ? 1 : 0, cmd);
    IOLog("GLKSequoia: GGC=0x%04x (Stolen=%u MB, GTT=%u MB) BDSM=0x%08x ASLS=0x%08x\n",
          ggc, stolenMB, gttMB, bdsm, asls);

    // Report BAR0 (GTTMMADR) and BAR2 (GMADR) physical addresses & sizes
    if (IODeviceMemory *bar0 = pciDev->getDeviceMemoryWithRegister(kIOPCIConfigBaseAddress0)) {
        const uint64_t phys = static_cast<uint64_t>(bar0->getPhysicalAddress());
        const uint64_t len  = static_cast<uint64_t>(bar0->getLength());
        setProperty("GLK-BAR0-Phys", phys, 64);
        setProperty("GLK-BAR0-Size", len, 64);
        IOLog("GLKSequoia: BAR0 (GTTMMADR) phys=0x%llx size=0x%llx\n", phys, len);
    }

    if (IODeviceMemory *bar2 = pciDev->getDeviceMemoryWithRegister(kIOPCIConfigBaseAddress2)) {
        const uint64_t phys = static_cast<uint64_t>(bar2->getPhysicalAddress());
        const uint64_t len  = static_cast<uint64_t>(bar2->getLength());
        setProperty("GLK-BAR2-Phys", phys, 64);
        setProperty("GLK-BAR2-Size", len, 64);
        IOLog("GLKSequoia: BAR2 (GMADR)    phys=0x%llx size=0x%llx\n", phys, len);
    }
}

void GLKSequoia::dumpDisplayEngineState() {
    // Strictly READ-ONLY snapshot of the live EFI GOP / VESA display pipeline
    const uint32_t cdclk     = readMMIO32(kRegCDCLK_CTL);
    const uint32_t dePllEn   = readMMIO32(kRegBXT_DE_PLL_EN);
    const uint32_t dePllCtl  = readMMIO32(kRegBXT_DE_PLL_CTL);
    const uint32_t pllA      = readMMIO32(kRegPORT_PLL_A);
    const uint32_t pllB      = readMMIO32(kRegPORT_PLL_B);
    const uint32_t pllC      = readMMIO32(kRegPORT_PLL_C);
    const uint32_t ddiA      = readMMIO32(kRegDDI_BUF_CTL_A);
    const uint32_t ddiB      = readMMIO32(kRegDDI_BUF_CTL_B);
    const uint32_t ddiC      = readMMIO32(kRegDDI_BUF_CTL_C);

    setProperty("GLK-CDCLK_CTL", static_cast<unsigned long long>(cdclk), 32);
    setProperty("GLK-DE_PLL_EN", static_cast<unsigned long long>(dePllEn), 32);
    setProperty("GLK-DE_PLL_CTL", static_cast<unsigned long long>(dePllCtl), 32);
    setProperty("GLK-PORT_PLL_A", static_cast<unsigned long long>(pllA), 32);
    setProperty("GLK-PORT_PLL_B", static_cast<unsigned long long>(pllB), 32);
    setProperty("GLK-PORT_PLL_C", static_cast<unsigned long long>(pllC), 32);
    setProperty("GLK-DDI_BUF_A", static_cast<unsigned long long>(ddiA), 32);
    setProperty("GLK-DDI_BUF_B", static_cast<unsigned long long>(ddiB), 32);
    setProperty("GLK-DDI_BUF_C", static_cast<unsigned long long>(ddiC), 32);

    IOLog("GLKSequoia: CDCLK=0x%08x DE_PLL_EN=0x%08x DE_PLL_CTL=0x%08x (ratio=%u)\n",
          cdclk, dePllEn, dePllCtl, dePllCtl & 0xFFu);
    IOLog("GLKSequoia: PORT_PLL A=0x%08x B=0x%08x C=0x%08x\n", pllA, pllB, pllC);
    IOLog("GLKSequoia: DDI_BUF  A=0x%08x(en=%d) B=0x%08x(en=%d) C=0x%08x(en=%d)\n",
          ddiA, (ddiA & kDDIBufEnableBit) ? 1 : 0,
          ddiB, (ddiB & kDDIBufEnableBit) ? 1 : 0,
          ddiC, (ddiC & kDDIBufEnableBit) ? 1 : 0);

    static const char kPipeNames[3] = { 'A', 'B', 'C' };
    for (uint32_t p = 0; p < 3; ++p) {
        const uint32_t off       = p * kPipeStride;
        const uint32_t pipeConf  = readMMIO32(kRegPIPECONF_A + off);
        const uint32_t pipeSrc   = readMMIO32(kRegPIPESRC_A + off);
        const uint32_t transDDI  = readMMIO32(kRegTRANS_DDI_A + off);
        const uint32_t planeCtl  = readMMIO32(kRegPLANE_CTL_1_A + off);
        const uint32_t planeStr  = readMMIO32(kRegPLANE_STRIDE_1A + off);
        const uint32_t planeSz   = readMMIO32(kRegPLANE_SIZE_1_A + off);
        const uint32_t planeSurf = readMMIO32(kRegPLANE_SURF_1_A + off);

        const bool pipeOn = (pipeConf & kPipeConfEnableBit) != 0;
        const uint32_t srcW = ((pipeSrc >> 16) & 0x1FFFu) + 1u;
        const uint32_t srcH = (pipeSrc & 0x1FFFu) + 1u;
        const uint32_t plW  = (planeSz & 0x1FFFu) + 1u;
        const uint32_t plH  = ((planeSz >> 16) & 0x1FFFu) + 1u;

        char key[32];
        char val[160];
        snprintf(key, sizeof(key), "GLK-Pipe-%c", kPipeNames[p]);
        snprintf(val, sizeof(val),
                 "on=%d conf=0x%08x src=%ux%u ddi=0x%08x(%s,%s) planeCtl=0x%08x sz=%ux%u str=0x%x surf=0x%08x",
                 pipeOn ? 1 : 0, pipeConf, srcW, srcH,
                 transDDI, decodeTransDDIPort(transDDI), decodeTransDDIMode(transDDI),
                 planeCtl, plW, plH, planeStr, planeSurf);
        setProperty(key, val);

        IOLog("GLKSequoia: Pipe %c: %s\n", kPipeNames[p], val);
    }
}

bool GLKSequoia::start(IOService *provider) {
    if (!super::start(provider)) {
        return false;
    }

    pciDev = OSDynamicCast(IOPCIDevice, provider);
    if (!pciDev) {
        IOLog("GLKSequoia: provider is not IOPCIDevice\n");
        return false;
    }

    setProperty("GLK-Phase", "Phase-1-ReadOnly-Hardware-Probe");
    setProperty("GLK-Version", "0.1.0");

    dumpPCIAndMemoryState();

    // Ensure PCI memory space is enabled before mapping BAR0 (never disabled on stop)
    const uint16_t cmd = pciDev->configRead16(kIOPCIConfigCommand);
    if ((cmd & kIOPCICommandMemorySpace) == 0) {
        pciDev->setMemoryEnable(true);
    }

    bar0Map = pciDev->mapDeviceMemoryWithRegister(kIOPCIConfigBaseAddress0);
    if (!bar0Map) {
        IOLog("GLKSequoia: failed to map BAR0 (GTTMMADR)\n");
        setProperty("GLK-BAR0-Mapped", false);
    } else {
        mmioBase   = reinterpret_cast<volatile uint8_t *>(bar0Map->getVirtualAddress());
        bar0Length = bar0Map->getLength();
        setProperty("GLK-BAR0-Mapped", true);
        IOLog("GLKSequoia: BAR0 mapped (len=0x%llx), reading display registers...\n",
              static_cast<unsigned long long>(bar0Length));
        dumpDisplayEngineState();
    }

    registerService();
    return true;
}

void GLKSequoia::stop(IOService *provider) {
    IOLog("GLKSequoia: stopping Phase 1 probe driver\n");
    mmioBase   = nullptr;
    bar0Length = 0;
    OSSafeReleaseNULL(bar0Map);
    pciDev = nullptr;
    super::stop(provider);
}

void GLKSequoia::free() {
    OSSafeReleaseNULL(bar0Map);
    super::free();
}
