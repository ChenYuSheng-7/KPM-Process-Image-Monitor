#include"Common.h"
 
VOID EvtIoDeviceControl(WDFQUEUE Queue,
	WDFREQUEST Request,
	size_t OutputBufferLength,
	size_t InputBufferLength,
	ULONG IoControlCode) {
	UNREFERENCED_PARAMETER(OutputBufferLength);
	UNREFERENCED_PARAMETER(InputBufferLength);

	switch (IoControlCode) {
		case IOCTL_RECEIVE:
			RECEIVE(Request, Queue);
			break;
		default:
			DbgPrint("[Control] Unknown IOCTL !");
			WdfRequestCompleteWithInformation(Request, STATUS_INVALID_DEVICE_STATE, 0);
	}
}