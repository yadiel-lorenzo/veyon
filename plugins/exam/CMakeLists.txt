include(BuildVeyonPlugin)

build_veyon_plugin(exam
	NAME Exam
	SOURCES
	ExamFeaturePlugin.cpp
	ExamFeaturePlugin.h
	ExamSession.cpp
	ExamSession.h
	StartExamDialog.cpp
	StartExamDialog.h)
