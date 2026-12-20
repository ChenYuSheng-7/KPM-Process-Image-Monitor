#include"Common.h"

WDFDEVICE ContextDevice = NULL;


NTSTATUS Device(WDFDRIVER Driver) {
	NTSTATUS status;
	PWDFDEVICE_INIT  deviceInit = NULL;
	DECLARE_CONST_UNICODE_STRING(SDDL, L"D:P(A;;GA;;;SY)(A;;GA;;;BA)");
	deviceInit = WdfControlDeviceInitAllocate(Driver, &SDDL);
	if (deviceInit == NULL) {
		DbgPrint("[Device] WdfControlDeviceInitAllocate Exit\n");
		return STATUS_INSUFFICIENT_RESOURCES;
	}
	DECLARE_CONST_UNICODE_STRING(MyDeviceName, L"\\Device\\KPM");
	status = WdfDeviceInitAssignName(deviceInit,&MyDeviceName);
	if (!NT_SUCCESS(status)) {
		DbgPrint("[Device] WdfDeviceInitAssignName Exit: 0x%x\n",status);
		WdfDeviceInitFree(deviceInit);
		deviceInit = NULL;
		return status;
	}
	WDF_OBJECT_ATTRIBUTES  DeviceAttribs;
	WDF_OBJECT_ATTRIBUTES_INIT(&DeviceAttribs);
	WDF_OBJECT_ATTRIBUTES_SET_CONTEXT_TYPE(&DeviceAttribs, DEVICE_CONTEXT);
	DeviceAttribs.ExecutionLevel = WdfExecutionLevelPassive;
	WDFDEVICE Device;
	status = WdfDeviceCreate(&deviceInit,&DeviceAttribs,&Device);
	if (!NT_SUCCESS(status)) {
		DbgPrint("[Device] WdfDeviceCreate Exit: 0x%x\n", status);
		WdfDeviceInitFree(deviceInit);
		deviceInit = NULL;
		return status;
	}
	DbgPrint("[Device] WdfDeviceCreate Success\n");
	ContextDevice = Device;
	DECLARE_CONST_UNICODE_STRING(DeviceName, L"\\DosDevices\\KPM");
	status = WdfDeviceCreateSymbolicLink(Device,&DeviceName);
	if (!NT_SUCCESS(status)) {
		DbgPrint("[Device] WdfDeviceCreateSymbolicLink Exit: 0x%x\n", status);
		return status;
	}
	status = QueueCreate(Device);
	if (!NT_SUCCESS(status)) {
		DbgPrint("[Device] QueueCreate Exit: 0x%x\n", status);
		return status;
	}
	//初始化Event
	status = EventInit(Device);
	if (!NT_SUCCESS(status)) {
		DbgPrint("[Device] EventInit Exit: 0x%x\n", status);
		return status;
	}
	DbgPrint("[Device] EventInit Success\n");
	WdfControlFinishInitializing(Device);
	DbgPrint("[Device] Device Init Success\n");
	//进程监控
	status = PsSetCreateProcessNotifyRoutineEx(MyProcessNotify, FALSE);
	if (!NT_SUCCESS(status)) {
		DbgPrint("[Device] Open PsSetCreateProcessNotifyRoutineEx Exit: 0x%x\n", status);
		return status;
	}
	DbgPrint("[Device] Open PsSetCreateProcessNotifyRoutineEx Success\n");
	//DLL监控
	status = PsSetLoadImageNotifyRoutine(PloadImageNotifyRoutine);
	//如果注册失败,那么就关闭原本的监控.
	if (!NT_SUCCESS(status)) {
		DbgPrint("[Device] Open PsSetLoadImageNotifyRoutine Exit: 0x%x\n", status);
		NTSTATUS exit;
		exit = PsSetCreateProcessNotifyRoutineEx(MyProcessNotify, TRUE);
		if (!NT_SUCCESS(exit)) {
			DbgPrint("[Device] Close PsSetCreateProcessNotifyRoutineEx Exit: 0x%x\n", exit);
		}
		return status;
	}

	return status;
}