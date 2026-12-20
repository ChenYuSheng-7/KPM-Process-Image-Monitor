#include"Common.h"



VOID PloadImageNotifyRoutine(
	PUNICODE_STRING FullImageName,
	HANDLE ProcessId,
	PIMAGE_INFO ImageInfo) {
	//-----------------------------------
	ULONG KProcessId;		//进程ID
	ULONGLONG KImageInfo;	//基址
	WCHAR KImagePath[IMAGE_PATH_CAPACITY] = { 0 };	//路径
	ULONG KType;			//类型
	ULONG KSequence;		//序号
	ULONG KRead;			//读取位置.
	ULONG KWrite;			//下个写入位置
	ULONG KCount;			//当前事件数量
	ULONG KDiscard;			//丢弃事件数量
	//-----------------------------------
	//获取时间戳
	LARGE_INTEGER CurrentTime;
	KeQuerySystemTimePrecise(&CurrentTime);
	ULONGLONG Time = (ULONGLONG)CurrentTime.QuadPart;
	//获取上下文
	PDEVICE_CONTEXT PDeviceContext = GetDeviceContext(ContextDevice);
	//锁
	WdfWaitLockAcquire(PDeviceContext->WaitLock, NULL);
	//清零数组,避免回环后有残留
	RtlZeroMemory(&PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write],sizeof(PROCESS_EVENT));
	//赋值ProcessID,Time,ImageInfo,FullImageName,Type
	PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].ProcessID = HandleToULong(ProcessId);
	PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].Sequence = QSequence++;
	PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].Time = Time;
	//路径
	if (FullImageName != NULL) {
		RtlStringCchCopyUnicodeString(PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].ImagePath, IMAGE_PATH_CAPACITY, FullImageName);
		RtlStringCchCopyUnicodeString(KImagePath, IMAGE_PATH_CAPACITY, FullImageName);//一致快照
	}
	else {
		PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].ImagePath[0] = L'\0';
	}
	//新加载的内核模式组件(例如驱动程序)设置为1,对于映射到用户空间的映像,设置为0.
	//为提高安全性,我们选择不向用户侧发送内核模式组件的映像的虚拟基址.
	if (ImageInfo->SystemModeImage==1) {
		PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].ImageBase = 0;
	}else {
		PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].ImageBase = (ULONGLONG)(ULONG_PTR)ImageInfo->ImageBase;
	}
	PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].Type = IMAGE_LOAD;
	//一致快照
	KProcessId = PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].ProcessID;
	KSequence = PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].Sequence;
	KType = PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].Type;
	KImageInfo = PDeviceContext->Event.EventBuffer[PDeviceContext->Event.Write].ImageBase;
	//KImagePath已在上方记录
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
	
	//DbgPrint("Event.Time:%I64u  ProcessId:%lu  Sequence:%lu  Type:%lu  Event.Read:%lu  Event.Write:%lu  Event.Count:%lu  Event.Discard:%lu   Event.ImagePath:%ls  Evnet.KImageInfo:0x%016I64X\n",
	//	      Time ,            KProcessId,    KSequence,     KType,    KRead,          KWrite,         KCount,          KDiscard,            KImagePath,        KImageInfo);
	
	//尝试交付
	Deliver();

	return;
}