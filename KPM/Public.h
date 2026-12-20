/*++

Module Name:

    public.h

Abstract:

    This module contains the common declarations shared by driver
    and user applications.

Environment:

    user and kernel

--*/

//
// Define an Interface Guid so that apps can find the device and talk to it.
//

DEFINE_GUID (GUID_DEVINTERFACE_KPM,
    0x5d330265,0x629d,0x4399,0xba,0x42,0x95,0x86,0xf7,0x2e,0xe0,0x30);
// {5d330265-629d-4399-ba42-9586f72ee030}
