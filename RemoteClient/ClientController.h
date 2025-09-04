#pragma once  // 防止头文件被多次包含
#include "ClientSocket.h"  // 包含客户端套接字类头文件
#include "CWatchDialog.h"  // 包含监控对话框类头文件
#include "RemoteClientDlg.h"  // 包含远程客户端对话框类头文件
#include "StatusDlg.h"  // 包含状态对话框类头文件
#include <map>  // 包含map容器头文件
#include "resource.h"  // 包含资源定义头文件
#include "EdoyunTool.h"  // 包含自定义工具类头文件


//#define WM_SEND_DATA (WM_USER+2) //发送数据
#define WM_SHOW_STATUS (WM_USER+3) //展示状态  // 自定义展示状态消息
#define WM_SHOW_WATCH (WM_USER+4) //远程监控  // 自定义远程监控消息
#define WM_SEND_MESSAGE (WM_USER+0x1000) //自定义消息处理  // 自定义消息处理消息

//业务逻辑和流程，是随时可能发生改变的！！！！！
//业务逻辑和流程，是随时可能发生改变的！！！！！
//业务逻辑和流程，是随时可能发生改变的！！！！！

class CClientController  // 客户端控制器类，用于管理客户端业务逻辑
{
public:
	//获取全局唯一对象  // 单例模式，获取类的唯一实例
	static CClientController* getInstance();
	//初始化操作  // 控制器初始化函数
	int InitController();
	//启动  // 启动控制器，参数为主窗口指针引用
	int Invoke(CWnd*& pMainWnd);
	//更新网络服务器的地址  // 更新服务器IP和端口的成员函数
	void UpdateAddress(int nIP, int nPort) {
		CClientSocket::getInstance()->UpdateAddress(nIP, nPort);
	}
	int DealCommand() {  // 处理命令的函数，调用客户端套接字的对应方法
		return CClientSocket::getInstance()->DealCommand();
	}
	void CloseSocket() {  // 关闭套接字的函数，调用客户端套接字的对应方法
		CClientSocket::getInstance()->CloseSocket();
	}

	//1 查看磁盘分区
	//2 查看指定目录下的文件
	//3 打开文件
	//4 下载文件
	//9 删除文件
	//5 鼠标操作
	//6 发送屏幕内容
	//7 锁机
	//8 解锁
	//1981 测试连接
	//返回值：是状态，true是成功 false是失败
	bool SendCommandPacket(  // 发送命令数据包的函数
		HWND hWnd,//数据包受到后，需要应答的窗口  // 接收应答的窗口句柄
		int nCmd,  // 命令编号
		bool bAutoClose = true,  // 是否自动关闭标志
		BYTE* pData = NULL,  // 数据指针
		size_t nLength = 0,  // 数据长度
		WPARAM wParam = 0);  // 附加参数

	int GetImage(CImage& image) {  // 获取图像的函数，将字节数据转换为图像
		CClientSocket* pClient = CClientSocket::getInstance();
		return CEdoyunTool::Bytes2Image(image, pClient->GetPacket().strData);
	}
	void DownloadEnd();  // 下载结束的处理函数
	int DownFile(CString strPath);  // 下载文件的函数，参数为文件路径

	void StartWatchScreen();  // 开始监控屏幕的函数
protected:
	void threadWatchScreen();  // 监控屏幕的线程函数
	static void threadWatchScreen(void* arg);  // 监控屏幕的静态线程函数，用于线程入口
	CClientController() :  // 构造函数，初始化成员变量
		m_statusDlg(&m_remoteDlg),  // 初始化状态对话框，关联远程对话框
		m_watchDlg(&m_remoteDlg)  // 初始化监控对话框，关联远程对话框
	{
		m_isClosed = true;  // 初始化关闭状态为true
		m_hThreadWatch = INVALID_HANDLE_VALUE;  // 初始化监控线程句柄为无效
		m_hThread = INVALID_HANDLE_VALUE;  // 初始化线程句柄为无效
		m_nThreadID = -1;  // 初始化线程ID为-1
	}
	~CClientController() {  // 析构函数
		WaitForSingleObject(m_hThread, 100);  // 等待线程结束，超时100毫秒
	}
	void threadFunc();  // 线程功能函数
	static unsigned __stdcall threadEntry(void* arg);  // 静态线程入口函数
	static void releaseInstance() {  // 释放单例实例的静态函数
		TRACE("CClientSocket has been called!\r\n");  // 调试输出
		if (m_instance != NULL) {  // 如果实例存在
			delete m_instance;  // 删除实例
			m_instance = NULL;  // 置空指针
			TRACE("CClientController has released!\r\n");  // 调试输出
		}
	}

	LRESULT OnShowStatus(UINT nMsg, WPARAM wParam, LPARAM lParam);  // 处理展示状态消息的函数
	LRESULT OnShowWatcher(UINT nMsg, WPARAM wParam, LPARAM lParam);  // 处理展示监控消息的函数
private:
	typedef struct MsgInfo {  // 消息信息结构体定义
		MSG msg;  // 消息结构体
		LRESULT result;  // 消息处理结果
		MsgInfo(MSG m) {  // 构造函数，初始化消息
			result = 0;  // 初始化结果为0
			memcpy(&msg, &m, sizeof(MSG));  // 复制消息内容
		}
		MsgInfo(const MsgInfo& m) {  // 拷贝构造函数
			result = m.result;  // 复制结果
			memcpy(&msg, &m.msg, sizeof(MSG));  // 复制消息内容
		}
		MsgInfo& operator=(const MsgInfo& m) {  // 赋值运算符重载
			if (this != &m) {  // 避免自赋值
				result = m.result;  // 复制结果
				memcpy(&msg, &m.msg, sizeof(MSG));  // 复制消息内容
			}
			return *this;  // 返回自身引用
		}
	} MSGINFO;
	typedef LRESULT(CClientController::* MSGFUNC)(UINT nMsg, WPARAM wParam, LPARAM lParam);  // 消息处理函数指针类型定义
	static std::map<UINT, MSGFUNC> m_mapFunc;  // 消息ID与消息处理函数的映射表
	CWatchDialog m_watchDlg;//消息包，在对话框关闭之后，可能导致内存泄漏  // 监控对话框对象
	CRemoteClientDlg m_remoteDlg;  // 远程客户端对话框对象
	CStatusDlg m_statusDlg;  // 状态对话框对象
	HANDLE m_hThread;  // 线程句柄
	HANDLE m_hThreadWatch;  // 监控线程句柄
	bool m_isClosed;//监视是否关闭  // 监控是否关闭的标志
	//下载文件的远程路径
	CString m_strRemote;  // 下载文件的远程路径
	//下载文件的本地保存路径
	CString m_strLocal;  // 下载文件的本地保存路径
	unsigned m_nThreadID;  // 线程ID
	static CClientController* m_instance;  // 单例实例指针
	class CHelper {  // 辅助类，用于管理单例的生命周期
	public:
		CHelper() {  // 构造函数
			//CClientController::getInstance();  // 注释：获取单例实例
		}
		~CHelper() {  // 析构函数
			CClientController::releaseInstance();  // 释放单例实例
		}
	};
	static CHelper m_helper;  // 辅助类对象，用于自动释放单例
};