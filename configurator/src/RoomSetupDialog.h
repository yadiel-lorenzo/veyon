// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDialog>

class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;

// Asks for the name of the teacher and adds a room with all of its computers
class RoomSetupDialog : public QDialog
{
	Q_OBJECT
public:
	explicit RoomSetupDialog(QWidget* parent);

	// saves everything in the configuration
	void apply() const;

	static bool hasRooms();

	static QString teacherName();
	static void setTeacherName(const QString& name);

private:
	void suggestPrefix();
	void validate();
	QStringList computerNames() const;

	static constexpr int MaximumComputers = 200;
	static constexpr int DefaultComputers = 30;
	static constexpr int MaximumNameLength = 15;
	static constexpr int MaximumPrefixLength = 11;

	QLineEdit* m_teacher;
	QLineEdit* m_room;
	QSpinBox* m_count;
	QLineEdit* m_prefix;
	QLabel* m_preview;
	QPushButton* m_addButton;
	bool m_prefixEdited{false};
};
