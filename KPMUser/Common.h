#include<iostream>
#include<Windows.h>
#include<vector>
#include<thread>
#include<atomic>
#include <iomanip>
using namespace std;

#define IOCTL_RECEIVE CTL_CODE(FILE_DEVICE_UNKNOWN,0x800,METHOD_BUFFERED,FILE_READ_DATA | FILE_WRITE_DATA)
#define CLOSE 0
#define CREATE 1
#define IMAGE_LOAD 2
#define BUFFER_SIZE_MAX 64
#define IMAGE_PATH_CAPACITY 260

int main();

bool RECEIVE(HANDLE hDevice);
VOID TimeConversion(ULONGLONG Time);

typedef struct _PROCESS_EVENT {
	ULONG ProcessID;	//进程ID
	ULONG Sequence;		//序号
	ULONG Type;			//类型
	ULONGLONG Time;           // 系统时间戳
	WCHAR ImagePath[IMAGE_PATH_CAPACITY];     // 映像路径
	ULONGLONG ImageBase;      // 映像加载基址
}PROCESS_EVENT, * PPROCESS_EVENT;

typedef struct _ReadUser {
	ULONG ReadNum;	//本次读取数量
	ULONG Current;	//缓冲区现存事件数量
	ULONG Discard;  //丢弃事件数量
	ULONG Reserved;  // 保留字段，填补对齐空间，固定为0
	PROCESS_EVENT EVENT[BUFFER_SIZE_MAX];
}ReadUser, * PReadUser;
