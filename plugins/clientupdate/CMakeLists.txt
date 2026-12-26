include(BuildVeyonPlugin)

build_veyon_plugin(clientupdate
	NAME ClientUpdate
	SOURCES
	ClientUpdateFeaturePlugin.cpp
	ClientUpdateFeaturePlugin.h
	ClientUpdateDialog.cpp
	ClientUpdateDialog.h)
