/*
 * IOUSBInterface.cpp - PureDarwin reconstruction (Apple's original was 0
 * bytes; only IOUSBInterface.h survived). Implements withDescriptors/init,
 * property publishing (so IOKit personality matching on interface class/
 * subclass/protocol/vendor/product works), and FindNextPipe/GetPipeObj
 * (synchronous, no command gate - matches IOUSBController's approach here).
 */

#include <IOKit/usb/IOUSBInterface.h>
#include <IOKit/usb/IOUSBDevice.h>
#include <IOKit/usb/IOUSBPipe.h>
#include <IOKit/usb/IOUSBPipeV2.h>
#include <IOKit/usb/IOUSBController.h>
#include <IOKit/usb/IOUSBLog.h>
#include <IOKit/IOLib.h>
#include <IOKit/IOBufferMemoryDescriptor.h>
#include "PDUSBEndpointQuery.h"

#define super IOUSBNub

OSDefineMetaClassAndStructors(IOUSBInterface, IOUSBNub)

static bool
matchUSBNumber(OSDictionary *table, const char *key, UInt32 value)
{
    OSObject *obj = table->getObject(key);
    if (!obj)
        return true;
    OSNumber *num = OSDynamicCast(OSNumber, obj);
    if (!num)
        return false;
    return num->unsigned32BitValue() == value;
}

IOUSBInterface *IOUSBInterface::withDescriptors(const IOUSBConfigurationDescriptor *cfDesc,
                                                 const IOUSBInterfaceDescriptor *ifDesc)
{
    IOUSBInterface *me = OSTypeAlloc(IOUSBInterface);
    if (me && !me->init(cfDesc, ifDesc)) {
        me->release();
        return NULL;
    }
    return me;
}

bool IOUSBInterface::init(const IOUSBConfigurationDescriptor *cfDesc, const IOUSBInterfaceDescriptor *ifDesc)
{
    if (!super::init())
        return false;

    _expansionData = (ExpansionData *)IOMalloc(sizeof(ExpansionData));
    if (!_expansionData)
        return false;
    bzero(_expansionData, sizeof(ExpansionData));

    bzero(_pipeList, sizeof(_pipeList));
    _configDesc = cfDesc;
    _interfaceDesc = ifDesc;
    _device = NULL;

    _bInterfaceNumber   = ifDesc->bInterfaceNumber;
    _bAlternateSetting  = ifDesc->bAlternateSetting;
    _bNumEndpoints      = ifDesc->bNumEndpoints;
    _bInterfaceClass    = ifDesc->bInterfaceClass;
    _bInterfaceSubClass = ifDesc->bInterfaceSubClass;
    _bInterfaceProtocol = ifDesc->bInterfaceProtocol;
    _iInterface         = ifDesc->iInterface;
    return true;
}

bool IOUSBInterface::start(IOService *provider)
{
    _device = OSDynamicCast(IOUSBDevice, provider);
    if (!super::start(provider))
        return false;
    if (!_device)
        return false;
    SetProperties();
    if (CreatePipes() != kIOReturnSuccess)
        IOLog("IOUSBInterface::start: not all endpoints could be opened\n");
    return true;
}

void IOUSBInterface::stop(IOService *provider)
{
    ClosePipes();
    super::stop(provider);
}

bool IOUSBInterface::finalize(IOOptionBits options) { return super::finalize(options); }
bool IOUSBInterface::terminate(IOOptionBits options) { return super::terminate(options); }

bool IOUSBInterface::handleIsOpen(const IOService *forClient) const { return super::handleIsOpen(forClient); }
bool IOUSBInterface::handleOpen(IOService *forClient, IOOptionBits options, void *arg)
{
    if (!_expansionData || !forClient)
        return false;
    if (_expansionData->_openClient && _expansionData->_openClient != forClient)
        return false;
    if (!super::handleOpen(forClient, options, arg))
        return false;
    _expansionData->_openClient = forClient;
    return true;
}
void IOUSBInterface::handleClose(IOService *forClient, IOOptionBits options)
{
    if (_expansionData && _expansionData->_openClient == forClient)
        _expansionData->_openClient = NULL;
    super::handleClose(forClient, options);
}
bool IOUSBInterface::open(IOService *forClient, IOOptionBits options, void *arg) { return super::open(forClient, options, arg); }
void IOUSBInterface::close(IOService *forClient, IOOptionBits options) { super::close(forClient, options); }

IOReturn IOUSBInterface::message(UInt32 type, IOService *provider, void *argument)
{
    return super::message(type, provider, argument);
}

IOReturn IOUSBInterface::DeviceRequest(IOUSBDevRequest *request, IOUSBCompletion *completion)
{
    if (!_device)
        return kIOReturnNotAttached;
    return _device->DeviceRequest(request, completion);
}

IOReturn IOUSBInterface::DeviceRequest(IOUSBDevRequestDesc *request, IOUSBCompletion *completion)
{
    if (!_device)
        return kIOReturnNotAttached;
    return _device->DeviceRequest(request, completion);
}

bool IOUSBInterface::matchPropertyTable(OSDictionary *table, SInt32 *score)
{
    if (!super::matchPropertyTable(table, score))
        return false;
    if (!matchUSBNumber(table, kUSBInterfaceNumber, _bInterfaceNumber))
        return false;
    if (!matchUSBNumber(table, kUSBInterfaceClass, _bInterfaceClass))
        return false;
    if (!matchUSBNumber(table, kUSBInterfaceSubClass, _bInterfaceSubClass))
        return false;
    if (!matchUSBNumber(table, kUSBInterfaceProtocol, _bInterfaceProtocol))
        return false;
    if (_device) {
        if (!matchUSBNumber(table, kUSBVendorID, _device->GetVendorID()))
            return false;
        if (!matchUSBNumber(table, kUSBProductID, _device->GetProductID()))
            return false;
        if (!matchUSBNumber(table, kUSBDeviceReleaseNumber, _device->GetDeviceRelease()))
            return false;
    }
    return true;
}

void IOUSBInterface::free()
{
    ClosePipes();
    if (_expansionData) { IOFree(_expansionData, sizeof(ExpansionData)); _expansionData = NULL; }
    super::free();
}

void IOUSBInterface::SetProperties(void)
{
    setProperty(kUSBInterfaceNumber, (unsigned long long)_bInterfaceNumber, 8);
    setProperty(kUSBInterfaceClass, (unsigned long long)_bInterfaceClass, 8);
    setProperty(kUSBInterfaceSubClass, (unsigned long long)_bInterfaceSubClass, 8);
    setProperty(kUSBInterfaceProtocol, (unsigned long long)_bInterfaceProtocol, 8);
    if (_device) {
        setProperty(kUSBVendorID, (unsigned long long)_device->GetVendorID(), 16);
        setProperty(kUSBProductID, (unsigned long long)_device->GetProductID(), 16);
        setProperty(kUSBDeviceReleaseNumber, (unsigned long long)_device->GetDeviceRelease(), 16);
    }
}

IOReturn IOUSBInterface::CreatePipes(void)
{
    if (!_device || !_configDesc || !_interfaceDesc || !_device->_configList)
        return kIOReturnNotAttached;
    IOBufferMemoryDescriptor *config = NULL;
    for (unsigned i = 0; i < _device->_descriptor.bNumConfigurations; ++i) {
        IOBufferMemoryDescriptor *buffer = _device->_configList[i];
        if (buffer && buffer->getBytesNoCopy() == _configDesc) {
            config = buffer;
            break;
        }
    }
    if (!config) return kIOReturnNotAttached;
    const UInt8 *base = (const UInt8 *)config->getBytesNoCopy();
    size_t length = config->getLength();
    if (!base || length < 9) return kIOReturnBadArgument;
    size_t total = (size_t)base[2] | ((size_t)base[3] << 8);
    uintptr_t addr = (uintptr_t)_interfaceDesc, origin = (uintptr_t)base;
    if (total > length || addr < origin || addr - origin > total ||
        total - (addr - origin) < sizeof(IOUSBInterfaceDescriptor))
        return kIOReturnBadArgument;
    size_t off = addr - origin;
    if (base[off] < sizeof(IOUSBInterfaceDescriptor) ||
        base[off] > total - off || base[off+1] != kUSBInterfaceDesc)
        return kIOReturnBadArgument;
    off += base[off];
    unsigned found = 0;
    bool seen[kUSBMaxPipes] = {};
    IOReturn first = kIOReturnSuccess;
    while (off < total && found < _bNumEndpoints) {
        if (total - off < 2 || base[off] < 2 || base[off] > total - off) {
            if (first == kIOReturnSuccess) first = kIOReturnBadArgument;
            break;
        }
        UInt8 len = base[off], type = base[off+1];
        if (type == kUSBInterfaceDesc) break;
        if (type == kUSBEndpointDesc) {
            if (len < sizeof(IOUSBEndpointDescriptor)) {
                if (first == kIOReturnSuccess) first = kIOReturnBadArgument;
                break;
            }
            const IOUSBEndpointDescriptor *epd = (const IOUSBEndpointDescriptor *)(base + off);
            unsigned idx = (epd->bEndpointAddress & 0x0F) +
                           ((epd->bEndpointAddress & 0x80) ? (kUSBMaxPipes / 2) : 0);
            ++found;
            if (idx >= kUSBMaxPipes || seen[idx]) {
                if (first == kIOReturnSuccess) first = kIOReturnBadArgument;
                break;
            }
            seen[idx] = true;
            IOUSBPipe *pipe = _pipeList[idx];
            if (pipe) {
                IOReturn r = pipe->_descriptor == epd ?
                    pipe->ReopenEndpoint() : kIOReturnBadArgument;
                if (first == kIOReturnSuccess && r != kIOReturnSuccess) first = r;
            } else {
                if (_device->GetSpeed() == kUSBDeviceSpeedSuper) {
                    const IOUSBSuperSpeedEndpointCompanionDescriptor *sscd =
                        IOUSBPipe::ValidatedCompanion(epd, _device);
                    if (sscd)
                        pipe = _device->MakePipe(epd,
                            const_cast<IOUSBSuperSpeedEndpointCompanionDescriptor *>(sscd), this);
                } else {
                    pipe = _device->MakePipe(epd, this);
                }
                if (pipe) _pipeList[idx] = pipe;
                else if (first == kIOReturnSuccess) first = kIOReturnUnsupported;
            }
        }
        off += len;
    }
    if (found != _bNumEndpoints && first == kIOReturnSuccess)
        first = kIOReturnBadArgument;
    return first;
}

void IOUSBInterface::ClosePipes(void)
{
    if (ClosePipesGated(true) != kIOReturnSuccess)
        IOLog("IOUSBInterface::ClosePipes: endpoint teardown failed\n");
    for (unsigned i = 0; i < kUSBMaxPipes; ++i) {
        if (_pipeList[i]) {
            _pipeList[i]->release();
            _pipeList[i] = NULL;
        }
    }
}

IOReturn IOUSBInterface::ResetPipes(void)
{
    IOReturn first = kIOReturnSuccess;
    for (unsigned i = 0; i < kUSBMaxPipes; ++i)
        if (_pipeList[i] && _pipeList[i]->IsEndpointOpen()) {
            IOReturn r = _pipeList[i]->Reset();
            if (first == kIOReturnSuccess && r != kIOReturnSuccess) first = r;
        }
    return first;
}
IOReturn IOUSBInterface::AbortPipesGated(void)
{
    IOReturn first = kIOReturnSuccess;
    for (unsigned i = 0; i < kUSBMaxPipes; ++i)
        if (_pipeList[i] && _pipeList[i]->IsEndpointOpen()) {
            IOReturn r = _pipeList[i]->Abort();
            if (first == kIOReturnSuccess && r != kIOReturnSuccess) first = r;
        }
    return first;
}
IOReturn IOUSBInterface::ClosePipesGated(bool close)
{
    IOReturn first = kIOReturnSuccess;
    for (unsigned i = 0; i < kUSBMaxPipes; ++i) {
        IOUSBPipe *pipe = _pipeList[i];
        if (!pipe) continue;
        if (pipe->IsEndpointOpen()) {
            IOReturn r = pipe->Abort();
            if (first == kIOReturnSuccess && r != kIOReturnSuccess) first = r;
            r = pipe->ClosePipe();
            if (first == kIOReturnSuccess && r != kIOReturnSuccess) first = r;
        }
        if (close && !pipe->IsEndpointOpen()) {
            _pipeList[i] = NULL;
            pipe->release();
        }
    }
    return first;
}
IOReturn IOUSBInterface::ReopenPipesGated()
{
    bool have = false;
    IOReturn first = kIOReturnSuccess;
    for (unsigned i = 0; i < kUSBMaxPipes; ++i) {
        if (!_pipeList[i]) continue;
        have = true;
        IOReturn r = _pipeList[i]->ReopenEndpoint();
        if (first == kIOReturnSuccess && r != kIOReturnSuccess) first = r;
    }
    return have ? first : CreatePipes();
}
void IOUSBInterface::RememberStreamsGated(void) { (void)RememberStreams(); }
IOReturn IOUSBInterface::RecreateStreamsGated(void) { return RecreateStreams(); }

void IOUSBInterface::UnlinkPipes()
{
    if (ClosePipesGated(false) != kIOReturnSuccess)
        IOLog("IOUSBInterface::UnlinkPipes failed\n");
}
void IOUSBInterface::ReopenPipes()
{
    if (ReopenPipesGated() != kIOReturnSuccess)
        IOLog("IOUSBInterface::ReopenPipes failed\n");
}
IOReturn IOUSBInterface::RememberStreams()
{
    // No UIM stream allocation is implemented. Do not pretend configured
    // streams can be preserved if a future controller provides them.
    for (unsigned i = 0; i < kUSBMaxPipes; ++i) {
        IOUSBPipeV2 *v2 = OSDynamicCast(IOUSBPipeV2, _pipeList[i]);
        if (v2 && v2->GetConfiguredStreams()) return kIOReturnUnsupported;
    }
    return kIOReturnSuccess;
}
IOReturn IOUSBInterface::RecreateStreams()
{
    return RememberStreams();
}

// the interface's own descriptor fields, declared in the header but never defined
UInt8 IOUSBInterface::GetConfigValue() { return _configDesc ? _configDesc->bConfigurationValue : 0; }
IOUSBDevice *IOUSBInterface::GetDevice() { return _device; }
UInt8 IOUSBInterface::GetInterfaceNumber() { return _interfaceDesc ? _interfaceDesc->bInterfaceNumber : 0; }
UInt8 IOUSBInterface::GetAlternateSetting() { return _interfaceDesc ? _interfaceDesc->bAlternateSetting : 0; }
UInt8 IOUSBInterface::GetNumEndpoints() { return _interfaceDesc ? _interfaceDesc->bNumEndpoints : 0; }
UInt8 IOUSBInterface::GetInterfaceClass() { return _interfaceDesc ? _interfaceDesc->bInterfaceClass : 0; }
UInt8 IOUSBInterface::GetInterfaceSubClass() { return _interfaceDesc ? _interfaceDesc->bInterfaceSubClass : 0; }
UInt8 IOUSBInterface::GetInterfaceProtocol() { return _interfaceDesc ? _interfaceDesc->bInterfaceProtocol : 0; }
UInt8 IOUSBInterface::GetInterfaceStringIndex() { return _interfaceDesc ? _interfaceDesc->iInterface : 0; }

IOUSBPipe *IOUSBInterface::GetPipeObj(UInt8 index)
{
    if (index >= kUSBMaxPipes) return NULL;
    return _pipeList[index];
}

IOUSBPipe *IOUSBInterface::FindNextPipe(IOUSBPipe *current, IOUSBFindEndpointRequest *request)
{
    return FindNextPipe(current, request, false);
}

IOUSBPipe *IOUSBInterface::FindNextPipe(IOUSBPipe *current, IOUSBFindEndpointRequest *request, bool withRetain)
{
    int start = 0;
    if (current) {
        for (int i = 0; i < kUSBMaxPipes; i++)
            if (_pipeList[i] == current) { start = i + 1; break; }
    }
    for (int i = start; i < kUSBMaxPipes; i++) {
        IOUSBPipe *p = _pipeList[i];
        if (!p) continue;
        if (request) {
            if (request->type != kUSBAnyType && request->type != p->GetType()) continue;
            if (request->direction != kUSBAnyDirn && request->direction != p->GetDirection()) continue;
        }
        if (withRetain) p->retain();
        return p;
    }
    return NULL;
}

// class and vendor descriptors that follow this interface, up to the next interface descriptor
const IOUSBDescriptorHeader *IOUSBInterface::FindNextAssociatedDescriptor(const void *current, UInt8 type)
{
    if (!_configDesc || !_interfaceDesc) return NULL;
    const UInt8 *base = (const UInt8 *)_configDesc;
    UInt16 total = _configDesc->wTotalLength;
    const UInt8 *from = current ? (const UInt8 *)current : (const UInt8 *)_interfaceDesc;
    UInt32 off = (UInt32)(from - base) + from[0];

    while (off + 2 <= total) {
        UInt8 len = base[off];
        UInt8 t = base[off + 1];
        if (len < 2 || off + len > total || t == kUSBInterfaceDesc) break;
        if (type == kUSBAnyDesc || t == type)
            return (const IOUSBDescriptorHeader *)(base + off);
        off += len;
    }
    return NULL;
}

// SET_INTERFACE to the other setting of this interface, then the pipes are those of its endpoints
IOReturn IOUSBInterface::SetAlternateInterface(IOService *forClient, UInt16 alternateSetting)
{
    if (!_device || !_configDesc) return kIOReturnNotAttached;
    if (!isOpen(forClient)) return kIOReturnExclusiveAccess;

    const IOUSBInterfaceDescriptor *alt = NULL;
    while ((alt = FindNextAltInterface(alt, NULL)) != NULL) {
        if (alt->bAlternateSetting == alternateSetting) break;
    }
    if (alt == NULL) return kIOReturnBadArgument;

    IOUSBDevRequest r;
    r.bmRequestType = USBmakebmRequestType(kUSBOut, kUSBStandard, kUSBInterface);
    r.bRequest = kUSBRqSetInterface;
    r.wValue = alternateSetting;
    r.wIndex = _bInterfaceNumber;
    r.wLength = 0;
    r.pData = NULL;
    r.wLenDone = 0;
    IOReturn ret = _device->DeviceRequest(&r);
    if (ret != kIOReturnSuccess) return ret;

    ClosePipes();
    _interfaceDesc = alt;
    _bAlternateSetting = alt->bAlternateSetting;
    _bNumEndpoints = alt->bNumEndpoints;
    _bInterfaceClass = alt->bInterfaceClass;
    _bInterfaceSubClass = alt->bInterfaceSubClass;
    _bInterfaceProtocol = alt->bInterfaceProtocol;
    _iInterface = alt->iInterface;
    SetProperties();
    return CreatePipes();
}

const IOUSBInterfaceDescriptor *IOUSBInterface::FindNextAltInterface(const IOUSBInterfaceDescriptor *current,
                                                                      IOUSBFindInterfaceRequest *request)
{
    if (!_configDesc) return NULL;
    const UInt8 *base = (const UInt8 *)_configDesc;
    UInt16 total = _configDesc->wTotalLength;
    UInt32 off = current ? (UInt32)((const UInt8 *)current - base) + current->bLength : 0;

    while (off + 2 <= total) {
        UInt8 len = base[off];
        UInt8 type = base[off + 1];
        if (len < 2 || off + len > total) break;
        if (type == kUSBInterfaceDesc && len >= sizeof(IOUSBInterfaceDescriptor)) {
            const IOUSBInterfaceDescriptor *ifd = (const IOUSBInterfaceDescriptor *)(base + off);
            if (ifd->bInterfaceNumber == _bInterfaceNumber)
                return ifd;
        }
        off += len;
    }
    return NULL;
}

UInt8 IOUSBInterface::hex2char(UInt8 digit)
{
    return (digit < 10) ? ('0' + digit) : ('a' + digit - 10);
}

UInt16 IOUSBInterface::CalculateFullMaxPacketSize(IOUSBEndpointDescriptor *ed,
                                                   IOUSBSuperSpeedEndpointCompanionDescriptor *sscd)
{
    return ed ? ed->wMaxPacketSize : 0;
}

// Match the existing reserved declarations without changing vtable order.
OSMetaClassDefineReservedUnused(IOUSBInterface, 10);
OSMetaClassDefineReservedUnused(IOUSBInterface, 11);
OSMetaClassDefineReservedUnused(IOUSBInterface, 12);
OSMetaClassDefineReservedUnused(IOUSBInterface, 13);
OSMetaClassDefineReservedUnused(IOUSBInterface, 14);
OSMetaClassDefineReservedUnused(IOUSBInterface, 15);
OSMetaClassDefineReservedUnused(IOUSBInterface, 16);
OSMetaClassDefineReservedUnused(IOUSBInterface, 17);
OSMetaClassDefineReservedUnused(IOUSBInterface, 18);
OSMetaClassDefineReservedUnused(IOUSBInterface, 19);

// Return descriptor properties from the device-owned buffer, not from an open
// pipe. Use the actual allocation length rather than trusting wTotalLength.
IOReturn IOUSBInterface::GetEndpointProperties(UInt8 alternateSetting,
    UInt8 endpointNumber, UInt8 direction, UInt8 *transferType,
    UInt16 *maxPacketSize, UInt8 *interval)
{
    if (!transferType || !maxPacketSize || !interval ||
        endpointNumber > 15 || (direction != kUSBIn && direction != kUSBOut))
        return kIOReturnBadArgument;
    if (!_device || !_configDesc || !_device->_configList)
        return kIOReturnNotAttached;
    IOBufferMemoryDescriptor *config = NULL;
    for (unsigned i = 0; i < _device->_descriptor.bNumConfigurations; ++i) {
        IOBufferMemoryDescriptor *buffer = _device->_configList[i];
        if (buffer && buffer->getBytesNoCopy() == _configDesc) {
            config = buffer;
            break;
        }
    }
    if (!config) return kIOReturnNotAttached;
    PDEndpointInfo info = {};
    PDEndpointResult ret = pdUSBFindEndpoint(
        (const unsigned char *)config->getBytesNoCopy(), config->getLength(),
        _bInterfaceNumber, alternateSetting, endpointNumber, direction, &info);
    if (ret == PDEndpointNotFound) return kIOUSBEndpointNotFound;
    if (ret != PDEndpointOK) return kIOReturnBadArgument;
    *transferType = info.transferType;
    *maxPacketSize = info.maxPacketSize;
    *interval = info.interval;
    return kIOReturnSuccess;
}

IOReturn IOUSBInterface::GetInterfaceStatus(USBStatus *status)
{
    if (!status) return kIOReturnBadArgument;
    if (!_device) return kIOReturnNotAttached;
    UInt8 data[2] = {};
    IOUSBDevRequest req = {};
    req.bmRequestType = USBmakebmRequestType(kUSBIn, kUSBStandard, kUSBInterface);
    req.bRequest = kUSBRqGetStatus;
    req.wValue = 0;
    req.wIndex = _bInterfaceNumber;
    req.wLength = sizeof(data);
    req.pData = data;
    IOReturn ret = _device->DeviceRequest(&req);
    if (ret != kIOReturnSuccess) return ret;
    if (req.wLenDone != sizeof(data)) return kIOReturnUnderrun;
    *status = (USBStatus)data[0] | ((USBStatus)data[1] << 8);
    return kIOReturnSuccess;
}

// Assert against the public SDK version-3 field offsets before accessing them.
static_assert(sizeof(IOUSBEndpointProperties)==15, "size");
static_assert(offsetof(IOUSBEndpointProperties,bVersion)==0, "version");
static_assert(offsetof(IOUSBEndpointProperties,bAlternateSetting)==1, "alt");
static_assert(offsetof(IOUSBEndpointProperties,bDirection)==2, "direction");
static_assert(offsetof(IOUSBEndpointProperties,bEndpointNumber)==3, "endpoint");
static_assert(offsetof(IOUSBEndpointProperties,bTransferType)==4, "type");
static_assert(offsetof(IOUSBEndpointProperties,bUsageType)==5, "usage");
static_assert(offsetof(IOUSBEndpointProperties,bSyncType)==6, "sync");
static_assert(offsetof(IOUSBEndpointProperties,bInterval)==7, "interval");
static_assert(offsetof(IOUSBEndpointProperties,wMaxPacketSize)==8, "packet");
static_assert(offsetof(IOUSBEndpointProperties,bMaxBurst)==10, "burst");
static_assert(offsetof(IOUSBEndpointProperties,bMaxStreams)==11, "streams");
static_assert(offsetof(IOUSBEndpointProperties,bMult)==12, "mult");
static_assert(offsetof(IOUSBEndpointProperties,wBytesPerInterval)==13, "bytes");
static_assert(kUSBEndpointPropertiesVersion3==3, "version constant");

IOReturn IOUSBInterface::GetEndpointPropertiesV3(IOUSBEndpointProperties *properties)
{
    if (!properties || properties->bVersion != kUSBEndpointPropertiesVersion3 ||
        properties->bEndpointNumber > 15 || properties->bDirection > kUSBIn)
        return kIOReturnBadArgument;
    if (!_device || !_configDesc || !_device->_configList)
        return kIOReturnNotAttached;
    IOBufferMemoryDescriptor *config = NULL;
    for (unsigned i = 0; i < _device->_descriptor.bNumConfigurations; ++i) {
        IOBufferMemoryDescriptor *buffer = _device->_configList[i];
        if (buffer && buffer->getBytesNoCopy() == _configDesc) {
            config = buffer;
            break;
        }
    }
    if (!config) return kIOReturnNotAttached;
    PDEndpointInfo info = {};
    PDEndpointResult ret = pdUSBFindEndpoint(
        (const unsigned char *)config->getBytesNoCopy(), config->getLength(),
        _bInterfaceNumber, properties->bAlternateSetting, properties->bEndpointNumber,
        properties->bDirection, &info);
    if (ret == PDEndpointNotFound) return kIOUSBEndpointNotFound;
    if (ret != PDEndpointOK) return kIOReturnBadArgument;
    PDEndpointV3 v = {};
    ret = pdUSBEndpointV3(info, _device->GetSpeed(), &v);
    if (ret == PDEndpointUnsupported) return kIOReturnUnsupported;
    if (ret != PDEndpointOK) return kIOReturnBadArgument;
    properties->bTransferType = v.transferType;
    properties->bUsageType = v.usageType;
    properties->bSyncType = v.syncType;
    properties->bInterval = v.interval;
    properties->wMaxPacketSize = v.maxPacketSize;
    properties->bMaxBurst = v.maxBurst;
    properties->bMaxStreams = v.maxStreams;
    properties->bMult = v.mult;
    properties->wBytesPerInterval = v.bytesPerInterval;
    return kIOReturnSuccess;
}

// USB 3.x function suspend is a standard OUT interface control request.
// Only the two defined option bits are accepted; no silent device status
// changes are emulated in software.
IOReturn IOUSBInterface::SetFunctionSuspendFeature(UInt8 options)
{
    const UInt8 valid = (1u << kUSBLowPowerSuspendStateBit) |
                        (1u << kUSBFunctionRemoteWakeEnableBit);
    if (options & ~valid) return kIOReturnBadArgument;
    if (!_device) return kIOReturnNotAttached;
    if (_device->GetSpeed() != kUSBDeviceSpeedSuper) return kIOReturnUnsupported;

    IOUSBDevRequest req = {};
    req.bmRequestType = USBmakebmRequestType(kUSBOut, kUSBStandard, kUSBInterface);
    req.bRequest = kUSBRqSetFeature;
    req.wValue = kUSBFeatureFunctionSuspend;
    req.wIndex = (UInt16)_bInterfaceNumber | ((UInt16)options << 8);
    req.wLength = 0;
    IOReturn ret = _device->DeviceRequest(&req);
    if (ret != kIOReturnSuccess) return ret;
    if (req.wLenDone != 0) return kIOReturnOverrun;
    return kIOReturnSuccess;
}

IOReturn IOUSBInterface::EnableRemoteWake(bool enable)
{
    if (!_device) return kIOReturnNotAttached;
    if (_device->GetSpeed() != kUSBDeviceSpeedSuper) return kIOReturnUnsupported;
    USBStatus status = 0;
    IOReturn ret = GetInterfaceStatus(&status);
    if (ret != kIOReturnSuccess) return ret;
    const bool capable = (status & (1u << kUSBFunctionRemoteWakeCapableBit)) != 0;
    const bool enabled = (status & (1u << kUSBFunctionRemoteWakeupBit)) != 0;
    if (enable && !capable) return kIOReturnUnsupported;
    if (enable == enabled) return kIOReturnSuccess;
    // Request function remote wake, without requesting low-power suspend.
    return SetFunctionSuspendFeature(enable ? (1u << kUSBFunctionRemoteWakeEnableBit) : 0);
}
