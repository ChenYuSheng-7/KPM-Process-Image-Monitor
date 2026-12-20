#include"Common.h"

vector<thread> read;
atomic<bool>Sign{ false };

bool End() {
	DWORD status;
	if (read.empty()) {
		cout << "暂无未完成的请求\n";
		return true;
	}
	DWORD error;
	cout << "正在集中取消未完成的请求\n";
	for (int i = 0; i < read.size(); i++) {
		if (!read[i].joinable()) {
			continue;
		}
		bool success = false;
		while (!success) {
			status = WaitForSingleObject(read[i].native_handle(), 300);

			switch (status) {
			case WAIT_OBJECT_0:
				if (read[i].joinable()) {
					read[i].join();
					success = true;
				}
				break;
			case WAIT_TIMEOUT:
				if (CancelSynchronousIo(read[i].native_handle())) {
					cout << "成功取消请求[" << i << "]\n";
				}
				else {
					error = GetLastError();
					cout << "CancelSynchronousIo Exit:" << error << "\n";
					if (error != ERROR_NOT_FOUND) {
						return false;
					}
				}
				break;
			default:
				error = GetLastError();
				cout << "等待异常\n";
				cout << "WaitForSingleObject Exit: " << error << "\n";
				return false;
			}
		}
	}
	read.clear();
	return true;
}

VOID Read(HANDLE hReceive) {
	cout << "Read线程启动: "
		<< GetCurrentThreadId() << endl;
	while (Sign.load()) {
		if (!RECEIVE(hReceive)) {
			cout << "RECEIVE Exit\n";
			break;
		}
	}
	cout << "Read线程结束: "
		<< GetCurrentThreadId() << endl;
	return;
}

int main() {
	bool ok;
	HANDLE hReceive = CreateFile(
		L"\\\\.\\KPM",
		GENERIC_READ | GENERIC_WRITE,
		FILE_SHARE_READ | FILE_SHARE_WRITE,
		NULL,
		OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		NULL
	);
	DWORD error;
	error = GetLastError();
	if (hReceive == INVALID_HANDLE_VALUE) {
		cout << "hReceive CreateFile Exit: " << error << endl;
		return 1;
	}
	else {
		cout << "hReceive CreateFile Success\n";
	}
	//--------------------------------------------------------------
	cout << "----------------\n";
	cout << "|请输入指令     |\n";
	cout << "|循环读取: 1    |\n";
	cout << "|停止读取: 2    |\n";
	cout << "|输入-1退出选择 |\n";
	cout << "----------------\n";
	//--------------------------------------------------------------
	int num = INT_MAX;
	while (1) {
		if (!(cin >> num)) {
			cout << "非法输入!\n";
			break;
		}
		if (num == -1) {
			Sign.store(false);
			cout << "已退出选择\n";
			break;
		}
		switch (num) {
		case 1: {
			if (!(Sign.load())) {
				Sign.store(true);
				cout << "已开始读取\n";
				read.emplace_back(Read, hReceive);
			}
			else {
				cout << "请勿重复提交\n";
			}
			break;
		}
		case 2: {
			if (Sign.load()) {
				Sign.store(false);
				if (!End()) {
					goto exit;
				}
				cout << "已停止读取\n";
			}
			else {
				cout << "请勿重复提交\n";
			}
			break;
		}
		default: {
			cout << "未知指令\n";
			break;
		}
		}
	}
	if (Sign.load()) {
		Sign.store(false);
	}
	End();

	//轮询结束线程
	exit:
	for (int i = 0; i < read.size(); i++) {
		if (read[i].joinable()) {
			read[i].join();
		}
	}
	ok = CloseHandle(hReceive);
	error = GetLastError();
	if (ok) {
		cout << "CloseHandle hReceive Success\n";
	}
	else {
		error = GetLastError();
		cout << "CloseHandle hReceive Exit:" << error << "\n";
	}
	cout << "已退出" << endl;
	system("pause");

	return 0;
}
