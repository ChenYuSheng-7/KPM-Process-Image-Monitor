#include"Common.h"

VOID Deliver() {
	NTSTATUS status;
	WDFDEVICE device;
	ULONG KRead;
	ULONG KDiscard;
	ULONG KCurrent;
	size_t Length = 0;
	PReadUser User = { 0 };
	size_t header = FIELD_OFFSET(ReadUser,EVENT);  //计算标头大小
	//获取上下文
	device = WdfIoQueueGetDevice(ManualQueue);
	PDEVICE_CONTEXT Device_Context = GetDeviceContext(device);
	WdfWaitLockAcquire(Device_Context->WaitLock, NULL);
	//如果没有事件,释放锁并结束此次函数
	if (Device_Context->Event.Count == 0) {
		WdfWaitLockRelease(Device_Context->WaitLock);
		DbgPrint("[Deliver] No events for now\n");
		return;
	}
	WDFREQUEST ReceiveNextRequest = NULL;  //创建新的用于接收的请求变量
	//检索最近的请求
	status = WdfIoQueueRetrieveNextRequest(Device_Context->ManualQueue,&ReceiveNextRequest);
	//如果失败,释放锁并结束此次函数
	if (!NT_SUCCESS(status)) {
		WdfWaitLockRelease(Device_Context->WaitLock);
		//DbgPrint("[Deliver] WdfIoQueueRetrieveNextRequest Exit: 0x%x\n", status);
		// -----------------------------------------------------------
		//DbgPrint(" There might not be any new requests for now \n");|资源占用过高,暂时注释
		//------------------------------------------------------------
		return;
	}	
	//检索输出缓冲区
	status = WdfRequestRetrieveOutputBuffer(
		ReceiveNextRequest, header + sizeof(PROCESS_EVENT), &User, &Length
	);
	if (!NT_SUCCESS(status)) {
		WdfWaitLockRelease(Device_Context->WaitLock);
		DbgPrint("[Deliver]:Deliver WdfRequestRetrieveOutputBuffer Exit :0x%x\n",status);
		WdfRequestCompleteWithInformation(ReceiveNextRequest, status, 0);
		return;
	}
	//缓冲区能够容纳的事件数量
	ULONG ActualBuffer = (ULONG)((Length - header) / sizeof(PROCESS_EVENT));
	//根据驱动侧实际数量实际读取
	if (Device_Context->Event.Count < ActualBuffer) {
		ActualBuffer = Device_Context->Event.Count;
	}
	User->ReadNum = ActualBuffer;  //本次读取事件数量
	//开始读取
	for (ULONG i = 0; i < ActualBuffer;i++) {
		User->EVENT[i] = Device_Context->Event.EventBuffer
						 [(Device_Context->Event.Read + i) % BUFFER_SIZE_MAX];
	}
	Device_Context->Event.Read = (Device_Context->Event.Read + ActualBuffer) % BUFFER_SIZE_MAX;
	Device_Context->Event.Count = Device_Context->Event.Count - ActualBuffer;
	User->Discard = Device_Context->Event.Discard;
	User->Current = Device_Context->Event.Count;
	User->Reserved = 0;
	KRead = Device_Context->Event.Read;
	KCurrent = Device_Context->Event.Count;
	KDiscard = Device_Context->Event.Discard;
	WdfWaitLockRelease(Device_Context->WaitLock);
	//计算实际传输大小
	ULONG_PTR Information = (ActualBuffer * sizeof(PROCESS_EVENT)) + header;
	DbgPrint("[Deliver] Buffer Read:%lu  Current:%lu  Discard%lu \n", KRead, KCurrent, KDiscard);
	WdfRequestCompleteWithInformation(ReceiveNextRequest, STATUS_SUCCESS, Information);
	DbgPrint("[Deliver] NextRequest Success \n" );


	return;
}
