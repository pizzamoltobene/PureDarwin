/* SPDX-License-Identifier: APSL-2.0
 * Native IOUSBPipeV2 using the existing non-stream UIM.
 */
#include <IOKit/usb/IOUSBPipeV2.h>
#include <IOKit/usb/IOUSBDevice.h>
#include <IOKit/usb/IOUSBInterface.h>

OSDefineMetaClassAndStructors(IOUSBPipeV2, IOUSBPipe)

IOUSBPipeV2 *IOUSBPipeV2::ToEndpoint(const IOUSBEndpointDescriptor *ed,
    IOUSBSuperSpeedEndpointCompanionDescriptor *sscd, IOUSBDevice *device,
    IOUSBController *controller, IOUSBInterface *interface)
{
    if (!ed || !device || !controller) return NULL;
    IOUSBPipeV2 *pipe = OSTypeAlloc(IOUSBPipeV2);
    if (!pipe) return NULL;
    if (!pipe->InitToEndpoint(ed, sscd, device->GetSpeed(), device->GetAddress(),
                              controller, device, interface)) {
        pipe->release();
        return NULL;
    }
    return pipe;
}
bool IOUSBPipeV2::InitToEndpoint(const IOUSBEndpointDescriptor *ed,
    IOUSBSuperSpeedEndpointCompanionDescriptor *sscd, UInt8 speed,
    USBDeviceAddress address, IOUSBController *controller, IOUSBDevice *device,
    IOUSBInterface *interface)
{
    if (!ed || !controller || !device) return false;
    if (speed == kUSBDeviceSpeedSuper) {
        if (!sscd || sscd != ValidatedCompanion(ed, device) ||
            sscd->bMaxBurst > 15 || (ed->wMaxPacketSize & 0xf800))
            return false;
        if ((ed->bmAttributes & 3) == kUSBIsoc &&
            ((sscd->bmAttributes & 3) == 3 || (sscd->bmAttributes & 0xfc)))
            return false;
    } else if (sscd) return false;
    _sscd = sscd;
    _maxStream = sscd && (ed->bmAttributes & 3) == kUSBBulk ?
        sscd->bmAttributes & 0x1f : 0;
    _maxBurst = sscd ? sscd->bMaxBurst : 0;
    _configuredStreams = 0;
    _mult = sscd && (ed->bmAttributes & 3) == kUSBIsoc ? sscd->bmAttributes & 3 : 0;
    _bytesPerInterval = sscd && ((ed->bmAttributes & 3) == kUSBIsoc ||
        (ed->bmAttributes & 3) == kUSBInterrupt) ? sscd->wBytesPerInterval : 0;
    _v2PipeExpansionData = NULL;
    return InitWithCompanion(ed, sscd, speed, address, controller, device, interface);
}
IOReturn IOUSBPipeV2::SetPipePolicy(UInt16 maxPacketSize, UInt8 maxInterval)
{ return IOUSBPipe::SetPipePolicy(maxPacketSize, maxInterval); }
IOReturn IOUSBPipeV2::Read(UInt32 streamID, IOMemoryDescriptor *buffer,
    UInt32 noDataTimeout, UInt32 completionTimeout, IOByteCount reqCount,
    IOUSBCompletion *completion, IOByteCount *bytesRead)
{
    if (streamID != 0) return kIOReturnUnsupported;
    return ReadWithoutStreams(buffer, noDataTimeout, completionTimeout,
                              reqCount, completion, bytesRead);
}
IOReturn IOUSBPipeV2::Write(UInt32 streamID, IOMemoryDescriptor *buffer,
    UInt32 noDataTimeout, UInt32 completionTimeout, IOByteCount reqCount,
    IOUSBCompletion *completion)
{
    if (streamID != 0) return kIOReturnUnsupported;
    return WriteWithoutStreams(buffer, noDataTimeout, completionTimeout, reqCount, completion);
}
IOReturn IOUSBPipeV2::Abort(UInt32 streamID)
{
    if (streamID != 0 && streamID != kUSBAllStreams) return kIOReturnUnsupported;
    return AbortWithoutStreams();
}
UInt32 IOUSBPipeV2::SupportsStreams() { return 0; }
IOReturn IOUSBPipeV2::CreateStreams(UInt32 maxStreams)
{ return maxStreams == 0 && _configuredStreams == 0 ? kIOReturnSuccess : kIOReturnUnsupported; }
UInt32 IOUSBPipeV2::GetConfiguredStreams() { return _configuredStreams; }
const IOUSBSuperSpeedEndpointCompanionDescriptor *IOUSBPipeV2::GetSuperSpeedEndpointCompanionDescriptor() { return _sscd; }
UInt8 IOUSBPipeV2::GetMaxBurst() { return (UInt8)_maxBurst; }
UInt8 IOUSBPipeV2::GetMult() { return (UInt8)_mult; }
UInt16 IOUSBPipeV2::GetBytesPerInterval() { return (UInt16)_bytesPerInterval; }
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 0);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 1);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 2);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 3);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 4);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 5);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 6);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 7);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 8);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 9);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 10);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 11);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 12);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 13);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 14);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 15);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 16);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 17);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 18);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 19);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 20);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 21);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 22);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 23);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 24);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 25);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 26);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 27);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 28);
OSMetaClassDefineReservedUnused(IOUSBPipeV2, 29);
