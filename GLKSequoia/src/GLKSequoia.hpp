#ifndef GLK_SEQUOIA_HPP
#define GLK_SEQUOIA_HPP

#include <IOKit/IOService.h>
#include <IOKit/pci/IOPCIDevice.h>
#include <IOKit/IOMemoryDescriptor.h>

class GLKSequoia : public IOService {
    OSDeclareDefaultStructors(GLKSequoia)

public:
    bool init(OSDictionary *dictionary = nullptr) override;
    IOService *probe(IOService *provider, SInt32 *score) override;
    bool start(IOService *provider) override;
    void stop(IOService *provider) override;
    void free() override;

private:
    IOPCIDevice   *pciDev     = nullptr;
    IOMemoryMap   *bar0Map    = nullptr;
    volatile uint8_t *mmioBase = nullptr;
    IOByteCount    bar0Length = 0;

    uint32_t readMMIO32(uint32_t offset) const;
    void dumpPCIAndMemoryState();
    void dumpDisplayEngineState();
};

#endif // GLK_SEQUOIA_HPP
