include(BuildVeyonPlugin)

build_veyon_plugin(helprequest
	NAME HelpRequest
	SOURCES
	HelpRequestFeaturePlugin.cpp
	HelpRequestFeaturePlugin.h
	HelpSound.cpp
	HelpSound.h)

if(WIN32)
	target_link_libraries(helprequest PRIVATE -lwinmm)
endif()
