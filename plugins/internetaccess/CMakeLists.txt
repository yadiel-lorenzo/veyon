include(BuildVeyonPlugin)

build_veyon_plugin(internetaccess
	NAME InternetAccess
	SOURCES
	CameraControl.cpp
	CameraControl.h
	InternetAccessFeaturePlugin.cpp
	InternetAccessFeaturePlugin.h)

if(VEYON_BUILD_WINDOWS)
	target_link_libraries(internetaccess PRIVATE -lsetupapi -lcfgmgr32)
endif()
