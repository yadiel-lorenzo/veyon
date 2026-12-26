// SPDX-License-Identifier: GPL-2.0-or-later

#include <array>

#include <QCoreApplication>
#include <QHash>
#include <QProcess>
#include <QSettings>

#include "ExamLockdown.h"
#include "VeyonCore.h"

#ifdef Q_OS_WIN
#include <winsock2.h>
#include <windows.h>
#include <sddl.h>
#include <tlhelp32.h>
#include <wtsapi32.h>

namespace {

HHOOK s_keyboardHook = nullptr;

bool isKeyDown(int key)
{
	return (GetAsyncKeyState(key) & 0x8000) != 0;
}

bool isBlockedKey(DWORD key, bool alt)
{
	switch (key)
	{
	case VK_LWIN:
	case VK_RWIN:
	case VK_APPS:
	case VK_SLEEP:
	case VK_SNAPSHOT:
	case VK_F1:
	case VK_F11:
	case VK_F12:
		return true;
	default:
		break;
	}

	// keys which open the home page, the search, e-mails or programs
	if (key >= VK_BROWSER_SEARCH && key <= VK_BROWSER_HOME)
	{
		return true;
	}
	if (key >= VK_LAUNCH_MAIL && key <= VK_LAUNCH_APP2)
	{
		return true;
	}

	if (alt && (key == VK_TAB || key == VK_ESCAPE || key == VK_F4 || key == VK_SPACE))
	{
		return true;
	}

	if (key == VK_ESCAPE && (isKeyDown(VK_CONTROL) || isKeyDown(VK_SHIFT)))
	{
		return true;
	}

	// new windows and tabs, history, downloads, files, source code and developer tools
	if (isKeyDown(VK_CONTROL) && alt == false)
	{
		return key == 'N' || key == 'T' || key == 'W' || key == 'O' || key == 'H' || key == 'J' || key == 'U' ||
			   (isKeyDown(VK_SHIFT) && (key == 'I' || key == 'C'));
	}

	return false;
}

LRESULT CALLBACK handleKey(int code, WPARAM wParam, LPARAM lParam)
{
	if (code == HC_ACTION && (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN))
	{
		const auto event = reinterpret_cast<const KBDLLHOOKSTRUCT*>(lParam);
		// the teacher can still use all keys with the remote control
		if ((event->flags & LLKHF_INJECTED) == 0 && isBlockedKey(event->vkCode, (event->flags & LLKHF_ALTDOWN) != 0))
		{
			return 1;
		}
	}
	return CallNextHookEx(nullptr, code, wParam, lParam);
}

// names of all programs
QHash<DWORD, QString> processes()
{
	QHash<DWORD, QString> result;
	const auto snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (snapshot != INVALID_HANDLE_VALUE)
	{
		PROCESSENTRY32W entry{};
		entry.dwSize = sizeof(entry);
		for (auto valid = Process32FirstW(snapshot, &entry); valid; valid = Process32NextW(snapshot, &entry))
		{
			result.insert(entry.th32ProcessID, QString::fromWCharArray(entry.szExeFile).toLower());
		}
		CloseHandle(snapshot);
	}
	return result;
}

QList<HWND> visibleWindows()
{
	QList<HWND> windows;
	EnumWindows([](HWND window, LPARAM param) -> BOOL {
		if (IsWindowVisible(window))
		{
			reinterpret_cast<QList<HWND>*>(param)->append(window);
		}
		return TRUE;
	}, reinterpret_cast<LPARAM>(&windows));
	return windows;
}

quint64 toNumber(const FILETIME& time)
{
	return (quint64(time.dwHighDateTime) << 32) | time.dwLowDateTime;
}

quint64 startTimeOfProcess(DWORD processId)
{
	quint64 startTime = 0;
	const auto process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
	if (process)
	{
		FILETIME creation{};
		FILETIME other{};
		if (GetProcessTimes(process, &creation, &other, &other, &other))
		{
			startTime = toNumber(creation);
		}
		CloseHandle(process);
	}
	return startTime;
}

QString className(HWND window)
{
	std::array<wchar_t, 128> name{};
	GetClassNameW(window, name.data(), int(name.size()));
	return QString::fromWCharArray(name.data());
}

QString currentUserSid()
{
	DWORD sessionId = 0;
	HANDLE token = nullptr;
	if (ProcessIdToSessionId(GetCurrentProcessId(), &sessionId) == FALSE || WTSQueryUserToken(sessionId, &token) == FALSE)
	{
		return {};
	}

	QString sid;
	DWORD size = 0;
	GetTokenInformation(token, TokenUser, nullptr, 0, &size);
	QByteArray buffer(qsizetype(size), 0);
	wchar_t* text = nullptr;
	if (size > 0 && GetTokenInformation(token, TokenUser, buffer.data(), size, &size) &&
		ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(buffer.data())->User.Sid, &text))
	{
		sid = QString::fromWCharArray(text);
		LocalFree(text);
	}
	CloseHandle(token);
	return sid;
}

QString policyKey(const QString& sid)
{
	return QStringLiteral("HKEY_USERS\\%1\\Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\System").arg(sid);
}

QString changedPoliciesKey()
{
	return QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\Veyon Solutions\\VeyonExamPolicies");
}

}
#endif


ExamLockdown::ExamLockdown(QObject* parent) :
	QObject(parent)
{
	connect(&m_timer, &QTimer::timeout, this, &ExamLockdown::check);
}



ExamLockdown::~ExamLockdown()
{
	stop();
}



void ExamLockdown::start()
{
	if (m_active)
	{
		return;
	}

	m_active = true;
	m_firstCheck = true;
	m_closeShellDelay = 0;

#ifdef Q_OS_WIN
	FILETIME now{};
	GetSystemTimeAsFileTime(&now);
	m_startTime = toNumber(now);

	s_keyboardHook = SetWindowsHookExW(WH_KEYBOARD_LL, handleKey, GetModuleHandleW(nullptr), 0);
	if (s_keyboardHook == nullptr)
	{
		vWarning() << "could not block keyboard shortcuts" << GetLastError();
	}
#endif

	check();
	m_timer.start(CheckInterval);
}



void ExamLockdown::stop()
{
	if (m_active == false)
	{
		return;
	}

	m_active = false;
	m_timer.stop();

#ifdef Q_OS_WIN
	if (s_keyboardHook)
	{
		UnhookWindowsHookEx(s_keyboardHook);
		s_keyboardHook = nullptr;
	}

	if (FindWindowW(L"Shell_TrayWnd", nullptr))
	{
		ShowWindow(FindWindowW(L"Shell_TrayWnd", nullptr), SW_SHOW);
		for (auto window = FindWindowExW(nullptr, nullptr, L"Shell_SecondaryTrayWnd", nullptr); window;
			 window = FindWindowExW(nullptr, window, L"Shell_SecondaryTrayWnd", nullptr))
		{
			ShowWindow(window, SW_SHOW);
		}
	}
	else
	{
		QProcess::startDetached(qEnvironmentVariable("SystemRoot", QStringLiteral("C:\\Windows")) + QStringLiteral("\\explorer.exe"), {});
	}

	for (const auto handle : std::as_const(m_minimizedWindows))
	{
		const auto window = reinterpret_cast<HWND>(handle);
		if (IsWindow(window) && IsIconic(window))
		{
			ShowWindowAsync(window, SW_SHOWNOACTIVATE);
		}
	}
	m_minimizedWindows.clear();
#endif
}



void ExamLockdown::check()
{
#ifdef Q_OS_WIN
	closeShell();

	const auto allProcesses = processes();
	// the browser may start itself again with another process
	const auto isExam = [&](DWORD processId) {
		return allProcesses.value(processId) == QStringLiteral("msedge.exe") && startTimeOfProcess(processId) >= m_startTime;
	};
	const auto isAllowed = [&](DWORD processId) {
		const auto process = allProcesses.value(processId);
		return isExam(processId) || process.startsWith(QStringLiteral("veyon-")) ||
			   // keyboards of touch screens and the lock screen
			   process == QStringLiteral("textinputhost.exe") || process == QStringLiteral("tabtip.exe") ||
			   process == QStringLiteral("lockapp.exe") || process == QStringLiteral("logonui.exe");
	};

	HWND browserWindow = nullptr;
	for (const auto window : visibleWindows())
	{
		DWORD processId = 0;
		GetWindowThreadProcessId(window, &processId);

		if (browserWindow == nullptr && isExam(processId) && GetWindow(window, GW_OWNER) == nullptr &&
			className(window) == QStringLiteral("Chrome_WidgetWin_1"))
		{
			browserWindow = window;
		}

		RECT rect{};
		if (isAllowed(processId) || IsIconic(window) || GetWindowRect(window, &rect) == FALSE ||
			rect.right - rect.left < 2 || rect.bottom - rect.top < 2)
		{
			continue;
		}

		const auto name = className(window);
		if (name == QStringLiteral("Progman") || name == QStringLiteral("WorkerW") || name == QStringLiteral("Static") ||
			(GetWindowLongPtrW(window, GWL_EXSTYLE) & WS_EX_TRANSPARENT))
		{
			continue;
		}

		if (name == QStringLiteral("Shell_TrayWnd") || name == QStringLiteral("Shell_SecondaryTrayWnd"))
		{
			ShowWindow(window, SW_HIDE);
			continue;
		}

		if (m_firstCheck && GetWindowTextLengthW(window) > 0)
		{
			m_minimizedWindows.append(reinterpret_cast<quintptr>(window));
		}
		ShowWindowAsync(window, SW_SHOWMINNOACTIVE);
	}
	m_firstCheck = false;

	if (browserWindow)
	{
		DWORD processId = 0;
		const auto foreground = GetForegroundWindow();
		GetWindowThreadProcessId(foreground, &processId);
		if (IsIconic(browserWindow))
		{
			ShowWindowAsync(browserWindow, SW_RESTORE);
		}
		if (foreground == nullptr || isAllowed(processId) == false)
		{
			SwitchToThisWindow(browserWindow, TRUE);
		}
	}
#endif
}



// Asks Windows Explorer to quit like its own hidden menu does, it is not started again by Windows then.
// The taskbar, the start menu and gestures for switching between programs do not exist without it.
void ExamLockdown::closeShell()
{
#ifdef Q_OS_WIN
	static constexpr UINT QuitMessage = WM_USER + 436;

	m_closeShellDelay -= CheckInterval;
	const auto taskbar = FindWindowW(L"Shell_TrayWnd", nullptr);
	if (taskbar && m_closeShellDelay <= 0)
	{
		m_closeShellDelay = CloseShellInterval;
		PostMessageW(taskbar, QuitMessage, 0, 0);
	}
#endif
}



void ExamLockdown::disableTaskManager()
{
#ifdef Q_OS_WIN
	const auto sid = currentUserSid();
	if (sid.isEmpty())
	{
		return;
	}

	QSettings policies(policyKey(sid), QSettings::NativeFormat);
	QSettings changedPolicies(changedPoliciesKey(), QSettings::NativeFormat);
	auto changed = changedPolicies.value(sid).toStringList();
	for (const auto& name : {QStringLiteral("DisableTaskMgr"), QStringLiteral("DisableChangePassword")})
	{
		if (policies.value(name).toInt() == 0)
		{
			policies.setValue(name, 1);
			if (changed.contains(name) == false)
			{
				changed.append(name);
			}
		}
	}
	changedPolicies.setValue(sid, changed);
#endif
}



bool ExamLockdown::restoreTaskManager()
{
#ifdef Q_OS_WIN
	const auto sid = currentUserSid();
	QSettings changedPolicies(changedPoliciesKey(), QSettings::NativeFormat);
	if (sid.isEmpty() || changedPolicies.contains(sid) == false)
	{
		return false;
	}

	QSettings policies(policyKey(sid), QSettings::NativeFormat);
	const auto names = changedPolicies.value(sid).toStringList();
	for (const auto& name : names)
	{
		if (name.isEmpty() == false)
		{
			policies.remove(name);
		}
	}
	policies.sync();
	if (policies.status() == QSettings::NoError)
	{
		changedPolicies.remove(sid);
	}
	return true;
#else
	return false;
#endif
}



bool ExamLockdown::isShellRunning()
{
#ifdef Q_OS_WIN
	DWORD ownSession = 0;
	ProcessIdToSessionId(GetCurrentProcessId(), &ownSession);

	const auto allProcesses = processes();
	for (auto it = allProcesses.constBegin(); it != allProcesses.constEnd(); ++it)
	{
		DWORD session = 0;
		if (it.value() == QStringLiteral("explorer.exe") && ProcessIdToSessionId(it.key(), &session) && session == ownSession)
		{
			return true;
		}
	}
	return false;
#else
	return true;
#endif
}
