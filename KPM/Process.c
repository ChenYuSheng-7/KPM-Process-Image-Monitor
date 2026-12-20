#include"Common.h"

ULONG QSequence = 1;

VOID MyProcessNotify(
	PEPROCESS Process,
	HANDLE ProcessID,
	PPS_CREATE_NOTIFY_INFO CreateInfo
) {
	UNREFERENCED_PARAMETER(Process);
	UNREFERENCED_PARAMETER(CreateInfo);
	//----------------------------------------------------------------
	ULONG KProcessId;	//进程ID
	ULONG KSequence;		//序号
	ULONG KType;			//类型
	ULONG KRead;     //读取位置.
	ULONG KWrite;	//下个写入位置
	ULONG KCount;	//当前事件数量
	ULONG KDiscard;  //丢弃事件数量
	//----------------------------------------------------------------
	LARGE_INTEGER CurrentTime;
	KeQuerySystemTimePrecise(&CurrentTime);
	ULONGLONG Time = (ULONGLONG)CurrentTime.QuadPart;
	PDEVICE_CONTEXT PDeviceContext = GetDeviceContext(ContextDevice);
	WdfWaitLockAcquire(PDeviceContext->WaitLock, NULL);
	//清零数组,避免回环后有残留
	RtlZeroMemory(&PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write], sizeof(PROCESS_EVENT));
	//根据写入索引,写入缓冲区id,序号,类型
	PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].ProcessID = HandleToULong(ProcessID);
	PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].Sequence = QSequence++;
	PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].Time = Time;
	PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].ImagePath[0] = L'\0';
	PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].ImageBase = 0;
	//如果CreateInfo == NULL 那么就是进程关闭,反之则为创建.
	//当前规定0为退出,1为创建
	if (CreateInfo == NULL) {
		PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].Type = CLOSE;
	}
	else {
		PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].Type = CREATE;
	}
	//一致快照
	KProcessId = PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].ProcessID;
	KSequence = PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].Sequence;
	KType = PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].Type;
	//更新事件计数,读取下标,丢弃计数.
	//如果缓冲区事件数量小于上限,那么就更新事件数量,如果大于,那么就不再增加.
	if (PDeviceContext->Event.Count < BUFFER_SIZE_MAX) {
		PDeviceContext->Event.Count++;
	}
	else {
		PDeviceContext->Event.Read = (PDeviceContext->Event.Read + 1) % BUFFER_SIZE_MAX;
		PDeviceContext->Event.Discard++;
	}

	KRead = PDeviceContext->Event.Read;
	KWrite = PDeviceContext->Event.Write;
	KCount = PDeviceContext->Event.Count;
	KDiscard = PDeviceContext->Event.Discard;
	//更新写入下标
	PDeviceContext->Event.Write = (PDeviceContext->Event.Write + 1) % BUFFER_SIZE_MAX;
	WdfWaitLockRelease(PDeviceContext->WaitLock);

	//DbgPrint("ProcessId:%lu  Sequence:%lu  Type:%lu  Event.Read:%lu  Event.Write:%lu  Event.Count:%lu  Event.Discard:%lu  Event.Time:%I64u\n"
	//		, KProcessId,    KSequence,    KType,    KRead,          KWrite,          KCount,          KDiscard,		  Time);
	
	//尝试交付
	Deliver();

	return;
}