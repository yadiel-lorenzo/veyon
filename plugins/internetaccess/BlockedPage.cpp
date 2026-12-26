// SPDX-License-Identifier: GPL-2.0-or-later

#include <array>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSettings>

#include "BlockedPage.h"
#include "PlatformCoreFunctions.h"
#include "PlatformUserFunctions.h"
#include "VeyonCore.h"

#ifdef Q_OS_WIN
#include <winsock2.h>
#include <windows.h>
#endif

namespace {

struct BrowserWindow
{
	quintptr id;
	QString program;
};

QString directory()
{
	return QStringLiteral("C:/ProgramData/VeyonPages");
}

QString pageFile()
{
	return directory() + QStringLiteral("/internet-blocked.html");
}

#ifdef Q_OS_WIN
QList<BrowserWindow> browserWindows()
{
	QList<BrowserWindow> windows;
	EnumWindows([](HWND window, LPARAM param) -> BOOL {
		if (IsWindowVisible(window) == FALSE || GetWindowTextLengthW(window) == 0 || GetWindow(window, GW_OWNER) != nullptr)
		{
			return TRUE;
		}

		DWORD processId = 0;
		GetWindowThreadProcessId(window, &processId);
		const auto process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
		if (process)
		{
			std::array<wchar_t, 1024> path{};
			auto size = DWORD(path.size());
			if (QueryFullProcessImageNameW(process, 0, path.data(), &size))
			{
				const auto program = QString::fromWCharArray(path.data(), int(size));
				for (const auto& name : {QStringLiteral("\\msedge.exe"), QStringLiteral("\\chrome.exe"), QStringLiteral("\\firefox.exe")})
				{
					if (program.endsWith(name, Qt::CaseInsensitive))
					{
						reinterpret_cast<QList<BrowserWindow>*>(param)->append({reinterpret_cast<quintptr>(window), program});
					}
				}
			}
			CloseHandle(process);
		}
		return TRUE;
	}, reinterpret_cast<LPARAM>(&windows));
	return windows;
}

QString installedBrowser()
{
	for (const auto& name : {QStringLiteral("msedge.exe"), QStringLiteral("chrome.exe"), QStringLiteral("firefox.exe")})
	{
		const auto program = QSettings(QStringLiteral("HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\App Paths\\") + name,
									   QSettings::NativeFormat).value(QStringLiteral(".")).toString().remove(QLatin1Char('"'));
		if (program.isEmpty() == false && QFile::exists(program))
		{
			return QDir::toNativeSeparators(program);
		}
	}
	return {};
}
#else
QList<BrowserWindow> browserWindows()
{
	return {};
}

QString installedBrowser()
{
	return {};
}
#endif

}


BlockedPage::BlockedPage(QObject* parent) :
	QObject(parent)
{
	connect(&m_timer, &QTimer::timeout, this, &BlockedPage::checkWindows);
}



void BlockedPage::setBlocked(bool blocked, bool showNow)
{
#ifdef Q_OS_WIN
	if (blocked == false)
	{
		m_timer.stop();
		// pages which are still open tell that the Internet can be used again
		if (QFile::exists(pageFile()))
		{
			writeFiles(false);
		}
		return;
	}

	if (writeFiles(true) == false)
	{
		vWarning() << "could not write" << pageFile();
		return;
	}

	m_knownWindows.clear();
	if (showNow)
	{
		const auto windows = browserWindows();
		show(windows.isEmpty() ? installedBrowser() : windows.constFirst().program);
	}
	m_timer.start(CheckInterval);
#else
	Q_UNUSED(blocked)
	Q_UNUSED(showNow)
#endif
}



bool BlockedPage::writeFiles(bool blocked)
{
	const auto write = [](const QString& fileName, const QByteArray& data) {
		QFile file(fileName);
		return file.open(QFile::WriteOnly | QFile::Truncate) && file.write(data) == data.size();
	};

	QFile page(QStringLiteral(":/internetaccess/internet-blocked.html"));

	return QDir().mkpath(directory()) && page.open(QFile::ReadOnly) && write(pageFile(), page.readAll()) &&
		   write(directory() + QStringLiteral("/internet-state.js"),
				 blocked ? QByteArrayLiteral("setInternetBlocked(true);") : QByteArrayLiteral("setInternetBlocked(false);"));
}



void BlockedPage::checkWindows()
{
	const auto settling = QDateTime::currentMSecsSinceEpoch() - m_lastShown < SettleTime;

	QList<quintptr> windows;
	QString newWindowProgram;

	for (const auto& window : browserWindows())
	{
		windows.append(window.id);
		if (m_knownWindows.contains(window.id) == false)
		{
			newWindowProgram = window.program;
		}
	}

	m_knownWindows = windows;

	if (settling == false && newWindowProgram.isEmpty() == false)
	{
		show(newWindowProgram);
	}
}



void BlockedPage::show(const QString& browser)
{
	m_lastShown = QDateTime::currentMSecsSinceEpoch();

	auto& platform = VeyonCore::platform();
	const auto user = platform.userFunctions().queryCurrentUserProperty(PlatformUserFunctions::UserProperty::LoginName);
	if (browser.isEmpty() || user.isEmpty())
	{
		return;
	}

	if (platform.coreFunctions().runProgramAsUser(browser, {QStringLiteral("file:///") + pageFile()}, user,
												  platform.coreFunctions().activeDesktopName()) == false)
	{
		vWarning() << "could not show" << pageFile() << "in" << browser;
	}
}
