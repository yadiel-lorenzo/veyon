include(BuildVeyonPlugin)

build_veyon_plugin(studentregister
	NAME StudentRegister
	SOURCES
	RegisterDialog.cpp
	RegisterDialog.h
	StudentRegisterFeaturePlugin.cpp
	StudentRegisterFeaturePlugin.h)
