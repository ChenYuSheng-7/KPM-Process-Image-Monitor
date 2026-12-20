#include"Common.h"

WDFQUEUE ManualQueue;

NTSTATUS QueueCreate(WDFDEVICE Device) {
	NTSTATUS status;
	WDF_IO_QUEUE_CONFIG Config;
	WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&Config, WdfIoQueueDispatchSequential);
	Config.PowerManaged = WdfFalse;
	Config.EvtIoDeviceControl = EvtIoDeviceControl;
	WDF_OBJECT_ATTRIBUTES QueueAttributes;
	WDF_OBJECT_ATTRIBUTES_INIT(&QueueAttributes);
	QueueAttributes.ParentObject = Device;
	WDFQUEUE SequentialQueue;
	status = WdfIoQueueCreate(Device, &Config, &QueueAttributes, &SequentialQueue);
	if (!NT_SUCCESS(status)) {
		DbgPrint("[Queue] SequentialQueueCreate Exit: 0x%x\n", status);
		return status;
	}
	DbgPrint("[Queue] SequentialQueueCreate Success\n");

	WDF_IO_QUEUE_CONFIG ManualConfig;
	WDF_IO_QUEUE_CONFIG_INIT(&ManualConfig, WdfIoQueueDispatchManual);
	ManualConfig.PowerManaged = WdfFalse;
	WDF_OBJECT_ATTRIBUTES ManualAttributes;
	WDF_OBJECT_ATTRIBUTES_INIT(&ManualAttributes);
	ManualAttributes.ParentObject = Device;
	status = WdfIoQueueCreate(Device, &ManualConfig, &ManualAttributes, &ManualQueue);
	if (!NT_SUCCESS(status)) {
		DbgPrint("[Queue] ManualueueQueueCreate Exit: 0x%x\n", status);
		return status;
	}
	DbgPrint("[Queue] ManualQueueCreate Success\n");
	PDEVICE_CONTEXT PDevice_Context = GetDeviceContext(Device);
	PDevice_Context->ManualQueue = ManualQueue;

	return status;
}