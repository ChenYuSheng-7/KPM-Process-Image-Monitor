#include"Common.h"

VOID RECEIVE(WDFREQUEST Request, WDFQUEUE Queue) {
	NTSTATUS status;
	WDFDEVICE device = NULL;
	device = WdfIoQueueGetDevice(Queue);
	PDEVICE_CONTEXT PDevice_Context = GetDeviceContext(device);
	status = WdfRequestForwardToIoQueue(Request, PDevice_Context->ManualQueue);
	if (!NT_SUCCESS(status)) {
		DbgPrint("[RECEIVE] WdfRequestForwardToIoQueue Exit: 0x%x\n",status);
		WdfRequestCompleteWithInformation(Request, status, 0);
		return;
	}
	else {
		DbgPrint("[RECEIVE] Forward Success\n");
	}
	//尝试交付
	Deliver();

	return;
}