#include"Common.h"

NTSTATUS
DriverEntry(
    _In_ PDRIVER_OBJECT     DriverObject,
    _In_ PUNICODE_STRING    RegistryPath) {
    NTSTATUS status;
    WDFDRIVER Driver;
    WDF_OBJECT_ATTRIBUTES DriverAttributes;
    WDF_OBJECT_ATTRIBUTES_INIT(&DriverAttributes);
    DriverAttributes.ParentObject = NULL;
    WDF_DRIVER_CONFIG DriverConfig;
    WDF_DRIVER_CONFIG_INIT(&DriverConfig,NULL);
    DriverConfig.EvtDriverUnload = DriverUnload;
    DriverConfig.DriverInitFlags = WdfDriverInitNonPnpDriver;
    status = WdfDriverCreate(DriverObject, RegistryPath,
        &DriverAttributes, &DriverConfig, &Driver);
    if (!NT_SUCCESS(status)) {
        DbgPrint("[Driver] DriverCreate Exit: 0x%x\n", status);
        return status;
    }
    DbgPrint("[Driver] DriverCreate Success\n");

    status = Device(Driver);

    return status;
}
