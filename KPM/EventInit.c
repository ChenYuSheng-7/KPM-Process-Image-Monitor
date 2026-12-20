#include"Common.h"

NTSTATUS EventInit(WDFDEVICE Device) {
	NTSTATUS status;
	//获取上下文并进行初始化
	PDEVICE_CONTEXT PDeviceContext = GetDeviceContext(Device);
	PDeviceContext->Event.Read = 0;
	PDeviceContext->Event.Write = 0;
	PDeviceContext->Event.Count = 0;
	PDeviceContext->Event.Discard = 0;
	PDeviceContext->Event.EventBuffer[0].Sequence = 0; //初始化事件序号计数
	//创建锁
	WDF_OBJECT_ATTRIBUTES LockAttributes;
	WDF_OBJECT_ATTRIBUTES_INIT(&LockAttributes);
	LockAttributes.ParentObject = Device;
	status = WdfWaitLockCreate(&LockAttributes, &PDeviceContext->WaitLock);
	if (!NT_SUCCESS(status)) {
		DbgPrint("[EventInit] WdfWaitLockCreate Exit: 0x%x\n",status);
		return status;
	}
	//输出初始化结果
	DbgPrint("[EventInit] ------------------------------------\n");
	DbgPrint("Event.Read = %lu\n", PDeviceContext->Event.Read);
	DbgPrint("Event.Write = %lu\n", PDeviceContext->Event.Write);
	DbgPrint("Event.Count = %lu\n", PDeviceContext->Event.Count);
	DbgPrint("Event.Discard = %lu\n", PDeviceContext->Event.Discard);
	DbgPrint("Event.EventBuffer[0].Sequence = %lu\n", PDeviceContext->Event.EventBuffer[0].Sequence);
	DbgPrint("WdfWaitLockCreate Success\n");
	DbgPrint("[EventInit] ------------------------------------\n");


	return STATUS_SUCCESS;
}