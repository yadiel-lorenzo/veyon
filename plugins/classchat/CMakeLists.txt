include(BuildVeyonPlugin)

build_veyon_plugin(classchat
	NAME ClassChat
	SOURCES
	ChatMasterWindow.cpp
	ChatMasterWindow.h
	ChatStudentWindow.cpp
	ChatStudentWindow.h
	ClassChatFeaturePlugin.cpp
	ClassChatFeaturePlugin.h)
