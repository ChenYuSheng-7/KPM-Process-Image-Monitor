#include<ntddk.h>
#include<wdf.h>
#include <ntstrsafe.h>


#define IOCTL_RECEIVE CTL_CODE(FILE_DEVICE_UNKNOWN,0x800,METHOD_BUFFERED,FILE_READ_DATA | FILE_WRITE_DATA)
#define CLOSE 0
#define CREATE 1
#define IMAGE_LOAD 2
#define BUFFER_SIZE_MAX 256
#define IMAGE_PATH_CAPACITY 260

extern WDFDEVICE ContextDevice;
extern ULONG QSequence;
extern WDFQUEUE ManualQueue;

NTSTATUS DriverEntry(
    _In_ PDRIVER_OBJECT     DriverObject,
    _In_ PUNICODE_STRING    RegistryPath);

VOID DriverUnload(WDFDRIVER Driver);
NTSTATUS Device(WDFDRIVER Driver);
NTSTATUS QueueCreate(WDFDEVICE Device); 
VOID EvtIoDeviceControl(WDFQUEUE Queue,
	WDFREQUEST Request,
	size_t OutputBufferLength,
	size_t InputBufferLength,
	ULONG IoControlCode);

VOID RECEIVE(WDFREQUEST Request, WDFQUEUE Queue);
VOID Deliver();
VOID MyProcessNotify(PEPROCESS Process, HANDLE ProcessId,
					 PPS_CREATE_NOTIFY_INFO CreateInfo);
NTSTATUS EventInit(WDFDEVICE Device);
VOID PloadImageNotifyRoutine(
	PUNICODE_STRING FullImageName,
	HANDLE ProcessId,
	PIMAGE_INFO ImageInfo);

typedef struct _PROCESS_EVENT {
	ULONG ProcessID;	//进程ID
	ULONG Sequence;		//序号
	ULONG Type;			//类型
	ULONGLONG Time;           // 系统时间戳
	WCHAR ImagePath[IMAGE_PATH_CAPACITY];     // 映像路径
	ULONGLONG ImageBase;      // 映像加载基址
}PROCESS_EVENT, * PPROCESS_EVENT;

typedef struct _Event {
	ULONG Read;     //读取位置.
	ULONG Write;	//下个写入位置
	ULONG Count;	//当前事件数量
	ULONG Discard;  //丢弃事件数量
	PROCESS_EVENT EventBuffer[BUFFER_SIZE_MAX];
}EVENT, * PEVENT;

typedef struct _DEVICE_CONTEXT {
	EVENT Event;
	WDFWAITLOCK WaitLock;	//锁
	WDFQUEUE ManualQueue;
}DEVICE_CONTEXT,* PDEVICE_CONTEXT;

typedef struct _ReadUser {
	ULONG ReadNum;	//本次读取数量
	ULONG Current;	//缓冲区现存事件数量
	ULONG Discard;  //丢弃事件数量
	ULONG Reserved;  // 保留字段，填补对齐空间，固定为0
	PROCESS_EVENT EVENT[1];
}ReadUser, * PReadUser;


WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(DEVICE_CONTEXT,GetDeviceContext);
