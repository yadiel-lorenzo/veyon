include(BuildVeyonPlugin)

build_veyon_plugin(handin
	NAME HandIn
	SOURCES
	HandInFeaturePlugin.cpp
	HandInFeaturePlugin.h
	HandInReceiver.cpp
	HandInReceiver.h
	HandInStudentWindow.cpp
	HandInStudentWindow.h
	ReceivedFilesWindow.cpp
	ReceivedFilesWindow.h)
