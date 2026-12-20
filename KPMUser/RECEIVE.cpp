#include"Common.h"

bool RECEIVE(HANDLE hDevice) {
	DWORD lpBytesReturned = NULL;
	ReadUser lpOutBuffer = { 0 };
	bool ok = DeviceIoControl(
		hDevice,
		IOCTL_RECEIVE,
		NULL,
		0,
		&lpOutBuffer,
		sizeof(lpOutBuffer),
		&lpBytesReturned,
		NULL
	);
	DWORD error;
	if (!ok) {
		error = GetLastError();
		if (error == 995) {
			cout << "[RECEIVE] 请求已被取消\n";
			return false;
		}
		cout <<"[RECEIVE] DeviceIoControl Exit: " << error << "\n";
		return false;
	}
	size_t header = FIELD_OFFSET(ReadUser, EVENT);
	if (lpBytesReturned < header) {
		cout << "数据大小小于标头,放弃读取\n";
		//出于设计理念,不希望一批偶发的事件影响持续读取
		return true;
	}
	ULONG num = (lpBytesReturned - header) / sizeof(PROCESS_EVENT);
	if (num != lpOutBuffer.ReadNum || num > BUFFER_SIZE_MAX) {
		cout << "实际数量与传输数量不符,放弃读取\n";
		//出于设计理念,不希望一批偶发的事件影响持续读取
		return true;
	}
	cout << "-----------------------------------\n";
	for (ULONG i = 0; i < num; i++) {
		TimeConversion(lpOutBuffer.EVENT[i].Time);
		cout << "ProcessId:  " << lpOutBuffer.EVENT[i].ProcessID << "\n";
		cout << "Sequence:  " << lpOutBuffer.EVENT[i].Sequence << "\n";
		if (lpOutBuffer.EVENT[i].Type == 0) {
			cout << "Type:  Close\n";
		}
		else if (lpOutBuffer.EVENT[i].Type == 1) {
			cout << "Type:  Create\n" ;
		}
		else if (lpOutBuffer.EVENT[i].Type == 2) {
			cout << "Type:  IMAGE_LOAD\n";
			cout << "映像基址:  " << hex << lpOutBuffer.EVENT[i].ImageBase << dec << "\n";
			wcout << "映像路径: " << lpOutBuffer.EVENT[i].ImagePath << "\n";
		}
		else {
			cout << "Type:  未知\n" ;
		}
		cout << "-----------------------------------\n";
	}
	cout << "-----------------------------------\n";
	cout << "本次读取事件数量:  " << num << "\n";
	cout << "实际返回事件数量:  " << lpOutBuffer.ReadNum << "\n";
	cout << "本次应返回 Bytes:  " << (sizeof(PROCESS_EVENT) * num) + header << "\n";
	cout << "本次实际返回 Bytes:  " << lpBytesReturned << "\n";
	cout << "缓冲区现存事件:  " << lpOutBuffer.Current << "\n";
	cout << "共丢弃事件:  " << lpOutBuffer.Discard << "\n";
	cout << "-----------------------------------\n";
	return true;
}