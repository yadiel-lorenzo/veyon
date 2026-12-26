// SPDX-License-Identifier: GPL-2.0-or-later

#include <array>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>

#include "PlatformCoreFunctions.h"
#include "PlatformUserFunctions.h"
#include "VeyonCore.h"
#include "WebsiteGuard.h"

#ifdef Q_OS_WIN
#include <winsock2.h>
#include <windows.h>
#include <uiautomation.h>
#endif

namespace {

QString directory()
{
	return QStringLiteral("C:/ProgramData/VeyonPages");
}

QString listFile()
{
	return directory() + QStringLiteral("/approved-websites.html");
}

#ifdef Q_OS_WIN
template<class T>
class ComPointer
{
public:
	ComPointer() = default;
	ComPointer(const ComPointer& other) : m_pointer(other.m_pointer)
	{
		if (m_pointer)
		{
			m_pointer->AddRef();
		}
	}
	ComPointer& operator=(const ComPointer& other)
	{
		ComPointer copy(other);
		std::swap(m_pointer, copy.m_pointer);
		return *this;
	}
	~ComPointer()
	{
		if (m_pointer)
		{
			m_pointer->Release();
		}
	}
	T* operator->() const { return m_pointer; }
	T* get() const { return m_pointer; }
	T** out() { return &m_pointer; }
	explicit operator bool() const { return m_pointer != nullptr; }

private:
	T* m_pointer{nullptr};
};

struct BrowserWindow
{
	ComPointer<IUIAutomationElement> addressBar;
	QString program;
	QString address;
	QHash<QString, qint64> listShown;
	bool opened{false};
	int reloads{0};
	qint64 lastReload{0};
	qint64 lastSearch{0};
};

QHash<HWND, QString> browserWindows()
{
	QHash<HWND, QString> windows;
	EnumWindows([](HWND window, LPARAM param) -> BOOL {
		std::array<wchar_t, 64> className{};
		if (IsWindowVisible(window) == FALSE || GetWindowTextLengthW(window) == 0 ||
			GetClassNameW(window, className.data(), int(className.size())) == 0 ||
			QString::fromWCharArray(className.data()) != QStringLiteral("Chrome_WidgetWin_1"))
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
				if (program.endsWith(QStringLiteral("\\msedge.exe"), Qt::CaseInsensitive) ||
					program.endsWith(QStringLiteral("\\chrome.exe"), Qt::CaseInsensitive))
				{
					reinterpret_cast<QHash<HWND, QString>*>(param)->insert(window, program);
				}
			}
			CloseHandle(process);
		}
		return TRUE;
	}, reinterpret_cast<LPARAM>(&windows));
	return windows;
}

ComPointer<IUIAutomationElement> findAddressBar(IUIAutomation* automation, HWND window)
{
	ComPointer<IUIAutomationElement> addressBar;
	ComPointer<IUIAutomationElement> root;
	if (FAILED(automation->ElementFromHandle(window, root.out())) || !root)
	{
		return addressBar;
	}

	const auto find = [&](PROPERTYID property, const wchar_t* text) {
		VARIANT value;
		VariantInit(&value);
		value.vt = VT_BSTR;
		value.bstrVal = SysAllocString(text);
		ComPointer<IUIAutomationCondition> condition;
		if (SUCCEEDED(automation->CreatePropertyCondition(property, value, condition.out())) && condition)
		{
			root->FindFirst(TreeScope_Descendants, condition.get(), addressBar.out());
		}
		VariantClear(&value);
		return bool(addressBar);
	};

	if (find(UIA_ClassNamePropertyId, L"OmniboxViewViews") == false)
	{
		find(UIA_AccessKeyPropertyId, L"Ctrl+L");
	}

	return addressBar;
}

// returns false if the address bar does not exist any longer
bool readAddress(IUIAutomationElement* addressBar, QString& address, bool& typing)
{
	BOOL focused = FALSE;
	BOOL hidden = FALSE;
	if (FAILED(addressBar->get_CurrentHasKeyboardFocus(&focused)) || FAILED(addressBar->get_CurrentIsOffscreen(&hidden)))
	{
		return false;
	}
	typing = focused;

	// e.g. exams in full screen
	if (hidden)
	{
		return true;
	}

	VARIANT value;
	VariantInit(&value);
	if (FAILED(addressBar->GetCurrentPropertyValue(UIA_ValueValuePropertyId, &value)))
	{
		return false;
	}
	if (value.vt == VT_BSTR && value.bstrVal)
	{
		address = QString::fromWCharArray(value.bstrVal);
	}
	VariantClear(&value);
	return true;
}

QString windowTitle(HWND window)
{
	std::array<wchar_t, 512> title{};
	GetWindowTextW(window, title.data(), int(title.size()));
	return QString::fromWCharArray(title.data());
}

void reload(HWND window)
{
	if (GetForegroundWindow() == window)
	{
		std::array<INPUT, 2> input{};
		input[0].type = input[1].type = INPUT_KEYBOARD;
		input[0].ki.wVk = input[1].ki.wVk = VK_F5;
		input[1].ki.dwFlags = KEYEVENTF_KEYUP;
		SendInput(UINT(input.size()), input.data(), sizeof(INPUT));
	}
	else
	{
		PostMessageW(window, WM_KEYDOWN, VK_F5, 0x003F0001);
		PostMessageW(window, WM_KEYUP, VK_F5, LPARAM(0xC03F0001));
	}
}
#endif

}


WebsiteGuard::WebsiteGuard(QObject* parent) :
	QThread(parent)
{
}



WebsiteGuard::~WebsiteGuard()
{
	requestInterruption();
	wait(StopTimeout);
}



void WebsiteGuard::setRules(BrowserPolicy::Mode mode, const QStringList& websites)
{
	{
		QMutexLocker locker(&m_mutex);
		m_mode = mode;
		m_websites = websites;
	}

	if (writeList(mode, websites) == false)
	{
		vWarning() << "could not write" << listFile();
	}

	if (mode != BrowserPolicy::Unrestricted && isRunning() == false)
	{
		start();
	}
}



bool WebsiteGuard::writeList(BrowserPolicy::Mode mode, const QStringList& websites)
{
#ifdef Q_OS_WIN
	const auto write = [](const QString& fileName, const QByteArray& data) {
		QFile file(fileName);
		return file.open(QFile::WriteOnly | QFile::Truncate) && file.write(data) == data.size();
	};

	const auto stateFile = directory() + QStringLiteral("/approved-websites.js");
	if (mode != BrowserPolicy::ApprovedOnly)
	{
		// pages which are still open tell that all websites can be used again
		return QFile::exists(stateFile) == false || write(stateFile, QByteArrayLiteral("setWebsites(null);"));
	}

	QFile page(QStringLiteral(":/webcontrol/approved-websites.html"));

	return QDir().mkpath(directory()) && page.open(QFile::ReadOnly) && write(listFile(), page.readAll()) &&
		   write(stateFile, "setWebsites(" + QJsonDocument(QJsonArray::fromStringList(websites)).toJson(QJsonDocument::Compact) + ");");
#else
	Q_UNUSED(mode)
	Q_UNUSED(websites)
	return true;
#endif
}



// opens the page as a new tab in the browser which is used by the student already
void WebsiteGuard::showList(const QString& browser)
{
	QMetaObject::invokeMethod(VeyonCore::instance(), [browser]() {
		auto& platform = VeyonCore::platform();
		const auto user = platform.userFunctions().queryCurrentUserProperty(PlatformUserFunctions::UserProperty::LoginName);
		if (user.isEmpty() ||
			platform.coreFunctions().runProgramAsUser(browser, {QStringLiteral("file:///") + listFile()}, user,
													  platform.coreFunctions().activeDesktopName()) == false)
		{
			vWarning() << "could not show" << listFile() << "in" << browser;
		}
	}, Qt::QueuedConnection);
}



void WebsiteGuard::run()
{
#ifdef Q_OS_WIN
	const auto initialized = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));

	{
		ComPointer<IUIAutomation> automation;
		if (FAILED(CoCreateInstance(__uuidof(CUIAutomation), nullptr, CLSCTX_INPROC_SERVER,
									__uuidof(IUIAutomation), reinterpret_cast<void**>(automation.out()))) || !automation)
		{
			vWarning() << "could not access web browsers";
		}

		QHash<HWND, BrowserWindow> knownWindows;
		auto previousMode = BrowserPolicy::Unrestricted;
		qint64 lastList = 0;

		while (automation && isInterruptionRequested() == false)
		{
			m_mutex.lock();
			const auto mode = m_mode;
			const auto websites = m_websites;
			m_mutex.unlock();

			const auto windows = mode == BrowserPolicy::Unrestricted ? QHash<HWND, QString>{} : browserWindows();

			// do not disturb students whose browser has been open before
			const auto detectOpening = previousMode == BrowserPolicy::ApprovedOnly && mode == BrowserPolicy::ApprovedOnly;
			previousMode = mode;

			const auto known = knownWindows.keys();
			for (const auto window : known)
			{
				if (windows.contains(window) == false)
				{
					knownWindows.remove(window);
				}
			}

			for (auto it = windows.constBegin(); it != windows.constEnd(); ++it)
			{
				const auto window = it.key();
				if (knownWindows.contains(window) == false)
				{
					auto& newBrowser = knownWindows[window];
					newBrowser.program = it.value();
					newBrowser.opened = detectOpening;
				}

				if (IsIconic(window))
				{
					continue;
				}

				auto& browser = knownWindows[window];
				const auto now = QDateTime::currentMSecsSinceEpoch();

				if (!browser.addressBar)
				{
					// windows of apps do not have an address bar
					if (now - browser.lastSearch < ReloadInterval)
					{
						continue;
					}
					browser.lastSearch = now;
					browser.addressBar = findAddressBar(automation.get(), window);
					if (!browser.addressBar)
					{
						continue;
					}
				}

				QString address;
				auto typing = false;
				if (readAddress(browser.addressBar.get(), address, typing) == false)
				{
					browser.addressBar = {};
					browser.lastSearch = 0;
					continue;
				}

				const auto isList = address.contains(QStringLiteral("approved-websites.html"));
				if (browser.opened)
				{
					browser.opened = false;
					if (isList == false && now - lastList > ReloadInterval)
					{
						lastList = now;
						showList(browser.program);
						continue;
					}
				}

				if (typing)
				{
					continue;
				}

				if (address != browser.address)
				{
					browser.address = address;
					browser.reloads = 0;
					browser.lastReload = 0;
				}

				if (BrowserPolicy::isAllowed(address, mode, websites))
				{
					browser.reloads = 0;
					continue;
				}

				// the title of a blocked page is the name of the website
				if (browser.reloads > 0 && BrowserPolicy::isTitleOfBlockedPage(windowTitle(window), address))
				{
					if (mode == BrowserPolicy::ApprovedOnly && now - browser.listShown.value(address) > ListInterval &&
						now - lastList > ReloadInterval)
					{
						browser.listShown[address] = now;
						lastList = now;
						showList(browser.program);
					}
					continue;
				}

				if (browser.reloads < MaximumReloads && now - browser.lastReload >= ReloadInterval)
				{
					++browser.reloads;
					browser.lastReload = now;
					reload(window);
				}
			}

			msleep(CheckInterval);
		}
	}

	if (initialized)
	{
		CoUninitialize();
	}
#endif
}
