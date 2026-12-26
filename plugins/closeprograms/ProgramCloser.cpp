// SPDX-License-Identifier: GPL-2.0-or-later

#include <array>

#include <QFileInfo>
#include <QHash>
#include <QTimer>

#include "ProgramCloser.h"
#include "VeyonCore.h"

#ifdef Q_OS_WIN
#include <winsock2.h>
#include <windows.h>
#include <dwmapi.h>
#endif

#ifdef Q_OS_WIN
namespace {

struct ProgramWindow
{
	HWND window;
	DWORD processId;
	QString program;
};

QString programName(DWORD processId)
{
	QString name;
	const auto process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
	if (process)
	{
		std::array<wchar_t, 1024> path{};
		auto size = DWORD(path.size());
		if (QueryFullProcessImageNameW(process, 0, path.data(), &size))
		{
			name = QFileInfo(QString::fromWCharArray(path.data(), int(size))).fileName().toLower();
		}
		CloseHandle(process);
	}
	return name;
}



// parts of Windows which look like programs
bool isSystemProgram(const QString& program)
{
	static const QStringList programs{
		QStringLiteral("applicationframehost.exe"), QStringLiteral("csrss.exe"), QStringLiteral("ctfmon.exe"), QStringLiteral("dwm.exe"),
		QStringLiteral("explorer.exe"), QStringLiteral("lockapp.exe"), QStringLiteral("logonui.exe"), QStringLiteral("runtimebroker.exe"),
		QStringLiteral("searchapp.exe"), QStringLiteral("searchhost.exe"), QStringLiteral("shellexperiencehost.exe"), QStringLiteral("shellhost.exe"),
		QStringLiteral("sihost.exe"), QStringLiteral("startmenuexperiencehost.exe"), QStringLiteral("svchost.exe"), QStringLiteral("systemsettings.exe"),
		QStringLiteral("taskhostw.exe"), QStringLiteral("textinputhost.exe"), QStringLiteral("widgets.exe"), QStringLiteral("winlogon.exe")
	};
	return programs.contains(program);
}



bool isShellWindow(HWND window)
{
	std::array<wchar_t, 256> name{};
	GetClassNameW(window, name.data(), int(name.size()));
	const auto className = QString::fromWCharArray(name.data());
	return className == QLatin1String("Progman") || className == QLatin1String("WorkerW") ||
		className == QLatin1String("Shell_TrayWnd") || className == QLatin1String("Shell_SecondaryTrayWnd");
}



QList<ProgramWindow> programWindows()
{
	QList<HWND> windows;
	EnumWindows([](HWND window, LPARAM param) -> BOOL {
		reinterpret_cast<QList<HWND>*>(param)->append(window);
		return TRUE;
	}, reinterpret_cast<LPARAM>(&windows));

	QHash<DWORD, QString> programs;
	QList<ProgramWindow> result;

	for (const auto window : std::as_const(windows))
	{
		// apps of the store keep invisible windows which are cloaked
		DWORD cloaked = 0;
		DwmGetWindowAttribute(window, DWMWA_CLOAKED, &cloaked, sizeof(cloaked));

		const auto style = GetWindowLongPtrW(window, GWL_EXSTYLE);
		if (IsWindowVisible(window) == FALSE || cloaked || GetWindow(window, GW_OWNER) != nullptr ||
			((style & WS_EX_TOOLWINDOW) && (style & WS_EX_APPWINDOW) == 0) || isShellWindow(window))
		{
			continue;
		}

		DWORD processId = 0;
		GetWindowThreadProcessId(window, &processId);
		if (processId == 0)
		{
			continue;
		}

		if (programs.contains(processId) == false)
		{
			programs[processId] = programName(processId);
		}

		const auto program = programs.value(processId);
		if (program.isEmpty() || program.startsWith(QLatin1String("veyon")))
		{
			continue;
		}

		// only windows of folders and frames of store apps belong to the user
		if (isSystemProgram(program) && program != QLatin1String("explorer.exe") && program != QLatin1String("applicationframehost.exe"))
		{
			continue;
		}

		result.append({window, processId, program});
	}

	return result;
}



void terminate(DWORD processId)
{
	const auto process = OpenProcess(PROCESS_TERMINATE, FALSE, processId);
	if (process)
	{
		TerminateProcess(process, 1);
		CloseHandle(process);
	}
}

}
#endif


ProgramCloser::ProgramCloser(QObject* parent) :
	QObject(parent)
{
}



void ProgramCloser::closeAll(bool force)
{
#ifdef Q_OS_WIN
	const auto windows = programWindows();
	for (const auto& window : windows)
	{
		vDebug() << "closing" << window.program << window.processId;
		PostMessageW(window.window, WM_CLOSE, 0, 0);
	}

	if (force)
	{
		// programs which ask to save something or do not respond
		QTimer::singleShot(ForceDelay, this, [windows]() {
			const auto openWindows = programWindows();
			for (const auto& openWindow : openWindows)
			{
				const auto wasOpen = std::any_of(windows.begin(), windows.end(), [&openWindow](const ProgramWindow& window) {
					return window.processId == openWindow.processId && window.program == openWindow.program;
				});
				if (wasOpen && isSystemProgram(openWindow.program) == false)
				{
					vDebug() << "terminating" << openWindow.program << openWindow.processId;
					terminate(openWindow.processId);
				}
			}
		});
	}
#else
	Q_UNUSED(force)
	vWarning() << "closing programs is only supported on Windows";
#endif
}
