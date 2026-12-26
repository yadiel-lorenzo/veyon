include(BuildVeyonPlugin)

build_veyon_plugin(closeprograms
	NAME ClosePrograms
	SOURCES
	CloseProgramsFeaturePlugin.cpp
	CloseProgramsFeaturePlugin.h
	ProgramCloser.cpp
	ProgramCloser.h)

if(VEYON_BUILD_WINDOWS)
	target_link_libraries(closeprograms PRIVATE -ldwmapi)
endif()
