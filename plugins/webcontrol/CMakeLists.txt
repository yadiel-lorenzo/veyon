include(BuildVeyonPlugin)

build_veyon_plugin(webcontrol
	NAME WebControl
	SOURCES
	BrowserPolicy.cpp
	BrowserPolicy.h
	WebControlFeaturePlugin.cpp
	WebControlFeaturePlugin.h
	WebsiteListDialog.cpp
	WebsiteListDialog.h)

if(VEYON_BUILD_WINDOWS)
	target_link_libraries(webcontrol PRIVATE -luserenv)
endif()
