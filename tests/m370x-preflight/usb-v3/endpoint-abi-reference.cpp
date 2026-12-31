#include <IOKit/usb/USB.h>
#include <stddef.h>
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
