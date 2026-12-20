#include"Common.h"

VOID DriverUnload(WDFDRIVER Driver) {
	UNREFERENCED_PARAMETER(Driver);
	NTSTATUS status;
	status = PsSetCreateProcessNotifyRoutineEx(MyProcessNotify, TRUE);
	if (!NT_SUCCESS(status)) {
		DbgPrint("[DriverUnload] Close PsSetCreateProcessNotifyRoutineEx Exit: 0x%x\n", status);
	}
	else {
		DbgPrint("[DriverUnload] Close PsSetCreateProcessNotifyRoutineEx Success\n");
	}
	status = PsRemoveLoadImageNotifyRoutine(PloadImageNotifyRoutine);
	if (!NT_SUCCESS(status)) {
		DbgPrint("[DriverUnload] Close PloadImageNotifyRoutine Exit: 0x%x\n", status);
	}
	else {
		DbgPrint("[DriverUnload] Close PloadImageNotifyRoutine Success\n");
	}
	DbgPrint("[DriverUnload] Driver Uninstalled\n");

}