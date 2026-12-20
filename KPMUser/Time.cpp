#include"Common.h"

VOID TimeConversion(ULONGLONG Time) {
	FILETIME FileTime;
	SYSTEMTIME UtcTime;
	SYSTEMTIME LocalTime;
	ULARGE_INTEGER Temp;
	Temp.QuadPart = Time;
	FileTime.dwLowDateTime = Temp.LowPart;
	FileTime.dwHighDateTime = Temp.HighPart;
	bool t = FileTimeToSystemTime(&FileTime, &UtcTime);
	if (t == 0) {
		return;
	}
	t = SystemTimeToTzSpecificLocalTime(NULL, &UtcTime, &LocalTime);
	if (t == 0) {
		return;
	}
	//输出格式+补0
	cout << "[" << setw(2) << setfill('0') << LocalTime.wHour 
		 << ":" << setw(2) << setfill('0') << LocalTime.wMinute 
		 << ":" << setw(2) << setfill('0') << LocalTime.wSecond
		 << ":" << setw(3) << setfill('0') << LocalTime.wMilliseconds << "]" << endl;
	return ;
}