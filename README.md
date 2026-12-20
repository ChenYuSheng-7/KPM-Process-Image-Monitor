# KPM - Windows 平台进程与映像加载监控

KPM 由一个 C 语言编写的 KMDF 驱动和一个 C++ 控制台程序组成.驱动记录进程创建,退出和映像加载,用户程序按序号批量读取.没有事件时,读取请求留在手动队列中等待,用户可以随时发出停止指令.

最开始测试时,我需要先提交读取请求,再手动发送一条触发指令.后来我想让程序一直读下去,就把触发这一步交给了驱动.

## 事件交付

驱动采用顺序队列和手动队列.顺序队列负责分发请求,手动队列保存等待读取的请求.进程和映像事件共用一个能存放 256 条记录的环形缓冲区.

**读取请求到达时**,顺序队列的 'EvtIoDeviceControl' 回调根据 'IOCTL_RECEIVE' 调用 'RECEIVE()'.请求成功转发到手动队列后,驱动立即调用一次 'Deliver()'.如果缓冲区里已经有事件,就不用再等下一条事件.

**事件入环时**,进程或映像回调获取同一把等待锁,分配序号,按写入下标 'Write' 写入记录.

- 缓冲区未满时,事件数量 'Count' 加一.
- 缓冲区已满时,覆盖最旧的记录,读取下标 'Read' 向前移动一位,累计丢弃数 'Discard' 加一,'Count' 保持不变.

两种情况下都会推进 'Write',释放锁后再调用一次 'Deliver()'.

**交付时**,'Deliver()' 获取锁,检查缓冲区里有没有事件.有事件才从手动队列中取出下一个可用请求.没有事件时,请求留在队列里.取不到请求时,未读事件留在缓冲区里.

取到请求并确认输出空间足够后,驱动复制一批事件,更新读取下标和剩余事件数量,释放锁,最后完成请求.

**用户端**用一个读取线程同步调用 'DeviceIoControl',每批最多取 64 条,处理后继续提交.控制台主线程负责接收菜单输入.停止读取时,主线程先清除运行标志,再等待线程退出.超时时尝试取消同步 I/O.若暂时找不到可取消的请求,继续检查,确认线程退出后再回收.

## 一次进程启动会产生几条记录?

下面是虚拟机测试中连续的三条记录.进程 3552 创建后,驱动先后记录了主程序和一个 DLL 的映射.每条记录都有独立序号,可以按 PID 关联查看.

~~~text
[01:05:30:667]
ProcessId:  3552
Sequence:  1099
Type:  Create
-----------------------------------
[01:05:30:668]
ProcessId:  3552
Sequence:  1100
Type:  IMAGE_LOAD
映像基址:  7ff6ccbc0000
映像路径: \Device\HarddiskVolume3\Program Files\Common Files\microsoft shared\ink\TabTip.exe
-----------------------------------
[01:05:30:668]
ProcessId:  3552
Sequence:  1101
Type:  IMAGE_LOAD
映像基址:  7ffe63150000
映像路径: \Device\HarddiskVolume3\Windows\System32\ntdll.dll
~~~

时间按本地时区显示,最后一段是毫秒.内核模式映像也会产生记录,其基址字段置为 0.项目只观察事件,不拦截进程或修改映像.

## 源码位置

| 想了解的内容 | 对应源码 |
| --- | --- |
| 设备初始化,注册和卸载 | [Device.c](KPM/Device.c) - [DriverUnload.c](KPM/DriverUnload.c) |
| 事件采集和环形缓冲区 | [Process.c](KPM/Process.c) - [Image.c](KPM/Image.c) |
| 队列创建,分发,转发,交付 | [Queue.c](KPM/Queue.c) - [Control.c](KPM/Control.c) - [RECEIVE.c](KPM/RECEIVE.c) - [Deliver.c](KPM/Deliver.c) |
| 两端通信结构 | [内核端定义](KPM/Common.h) - [用户端定义](KPMUser/Common.h) |
| 启停,接收和时间转换 | [main.cpp](KPMUser/main.cpp) - [RECEIVE.cpp](KPMUser/RECEIVE.cpp) - [Time.cpp](KPMUser/Time.cpp) |

## 构建与运行

建议在可还原的 Windows x64 测试虚拟机中验证.仓库只包含源码,驱动部署和签名由测试环境提供.

1. 准备 Visual Studio,MSVC v143,Windows SDK 和对应的 WDK.SDK 与 WDK 的构建号应匹配.分别打开两个工程,或将它们添加到同一个空白解决方案中.
2. 优先选择 **Debug | x64**,生成 [KPM.vcxproj](KPM/KPM.vcxproj) 和 [KPMUser.vcxproj](KPMUser/KPMUser.vcxproj).当前仅驱动的该配置显式指定 '/INTEGRITYCHECK'.使用其他配置前请核查生成映像的完整性标志与签名,否则进程回调注册可能返回 'STATUS_ACCESS_DENIED'.
3. 在测试虚拟机中按现有签名和部署流程注册名为 'KPM' 的内核驱动服务.驱动代码采用非 PnP 控制设备.工程保留了 WDK 的 INF 模板,包含占位项,未作为安装包验证.
4. 服务已注册后,在管理员终端执行 'sc.exe start KPM'.以管理员身份运行 'KPMUser.exe',程序打开 '\\\\.\KPM'.输入数字并回车.
5. 退出控制台程序后,执行 'sc.exe stop KPM' 停止服务并卸载驱动.只有在不再需要该服务时,才执行 'sc.exe delete KPM' 删除服务注册项.'.sys' 文件会保留.

| 输入 | 行为 |
| --- | --- |
| '1' | 开始持续接收,已在读取时拒绝重复启动 |
| '2' | 停止接收并回收线程,可以再次输入 '1' |
| '-1' | 停止接收,关闭设备句柄并退出 |

可从 [Microsoft 的 WDK 指南](https://learn.microsoft.com/windows-hardware/drivers/download-the-wdk) 了解工具链,进程回调注册条件见 [PsSetCreateProcessNotifyRoutineEx](https://learn.microsoft.com/windows-hardware/drivers/ddi/ntddk/nf-ntddk-pssetcreateprocessnotifyroutineex) 和 [/INTEGRITYCHECK](https://learn.microsoft.com/cpp/build/reference/integritycheck-require-signature-check).

## 验证结果

第一轮虚拟机日志记录了 **992 条事件**.其中 528 条在环满后被覆盖,273 条完成交付,截取日志时还剩 191 条.按序号比对,273 条交付记录的 PID,类型和毫秒时间均匹配,259 条映像记录的路径和基址也匹配.

测试时,短时间内产生大量事件会让虚拟机明显卡顿.我试过给虚拟机增加处理器数量,没看到明显改善.关闭逐条输出进程和映像事件的 'DbgPrint' 后,接下来的两次测试中我没再遇到卡顿.两次共交付 608 条记录,13 批返回长度全部符合预期.详见[测试数据与复测步骤](docs/TESTS.md).

## 已知限制

- 事件保存在内存中.读取速度落后时可能覆盖旧记录,多个客户端共享同一条消费队列.
- 映像路径最多容纳 259 个 UTF-16 代码单元和结尾空字符.路径缺失时可能为空,过长时可能截断,当前没有单独的截断标记.
- 用户态按整条记录数检查批次和数组上限,尚未单独检查尾部残余字节.时间转换失败时跳过该条的时间输出.
- 读取失败后若控制台仍显示读取中,可先输入 '2' 再重新启动.取消或等待异常时,最终的线程回收可能要等到在途请求完成.控制台提示可能与事件输出交错.
- 测试覆盖短时事件突发和反复启停.尚未验证长时间连续运行,所有错误分支或其他构建配置.
