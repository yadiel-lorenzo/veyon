// SPDX-License-Identifier: GPL-2.0-or-later

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QVBoxLayout>

#include "NetworkObject.h"
#include "ObjectManager.h"
#include "PlatformUserFunctions.h"
#include "RoomSetupDialog.h"
#include "VeyonConfiguration.h"

namespace {

// the same as in the BuiltinDirectory plugin
const auto networkObjectsKey = QStringLiteral("NetworkObjects");
const auto networkObjectsGroup = QStringLiteral("BuiltinDirectory");

// used by the ClassChat plugin until the teacher changes the name there
const auto teacherNameKey = QStringLiteral("TeacherName");
const auto teacherNameGroup = QStringLiteral("Master");

QJsonArray networkObjects()
{
	return VeyonCore::config().value(networkObjectsKey, networkObjectsGroup, QJsonArray{}).toJsonArray();
}

}


RoomSetupDialog::RoomSetupDialog(QWidget* parent) :
	QDialog(parent),
	m_teacher(new QLineEdit(this)),
	m_room(new QLineEdit(this)),
	m_count(new QSpinBox(this)),
	m_prefix(new QLineEdit(this)),
	m_preview(new QLabel(this))
{
	setWindowTitle(tr("Set up my room"));
	resize(540, 0);

	auto introduction = new QLabel(tr("Tell Veyon about you and your room. All computers of the students are added to the list for you."), this);
	introduction->setWordWrap(true);

	auto name = teacherName();
	if (name.isEmpty())
	{
		name = VeyonCore::platform().userFunctions().queryCurrentUserProperty(PlatformUserFunctions::UserProperty::FullName);
	}
	m_teacher->setText(name);
	m_teacher->setMaxLength(60);
	m_teacher->setPlaceholderText(tr("Students see this name in the chat"));

	m_room->setMaxLength(60);
	m_room->setPlaceholderText(tr("For example: Room 101"));

	m_count->setRange(1, MaximumComputers);
	m_count->setValue(DefaultComputers);

	m_prefix->setMaxLength(MaximumPrefixLength);
	m_prefix->setPlaceholderText(tr("For example: 101-"));

	m_preview->setWordWrap(true);
	m_preview->setMinimumHeight(m_preview->fontMetrics().height() * 5);
	m_preview->setAlignment(Qt::AlignTop);

	auto form = new QFormLayout;
	form->addRow(tr("Your name:"), m_teacher);
	form->addRow(tr("Name of the room:"), m_room);
	form->addRow(tr("Computers of the students:"), m_count);
	form->addRow(tr("Their names start with:"), m_prefix);

	auto buttonBox = new QDialogButtonBox(QDialogButtonBox::Cancel, this);
	m_addButton = buttonBox->addButton(tr("Add room"), QDialogButtonBox::AcceptRole);
	connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);

	auto layout = new QVBoxLayout(this);
	layout->setSpacing(14);
	layout->addWidget(introduction);
	layout->addLayout(form);
	layout->addWidget(m_preview);
	layout->addWidget(buttonBox);

	connect(m_room, &QLineEdit::textChanged, this, &RoomSetupDialog::suggestPrefix);
	connect(m_prefix, &QLineEdit::textEdited, this, [this]() { m_prefixEdited = m_prefix->text().isEmpty() == false; });
	connect(m_prefix, &QLineEdit::textChanged, this, &RoomSetupDialog::validate);
	connect(m_count, &QSpinBox::valueChanged, this, &RoomSetupDialog::validate);

	validate();
	m_room->setFocus();
}



bool RoomSetupDialog::hasRooms()
{
	return networkObjects().isEmpty() == false;
}



QString RoomSetupDialog::teacherName()
{
	return VeyonCore::config().value(teacherNameKey, teacherNameGroup, QString{}).toString();
}



void RoomSetupDialog::setTeacherName(const QString& name)
{
	VeyonCore::config().setValue(teacherNameKey, name.simplified(), teacherNameGroup);
}



void RoomSetupDialog::apply() const
{
	setTeacherName(m_teacher->text());

	const auto roomName = m_room->text().simplified();

	ObjectManager<NetworkObject> objectManager(networkObjects());

	// more computers can be added to a room which exists already
	NetworkObject room;
	QStringList existingNames;
	const auto objects = objectManager.objects();
	for (const auto& value : objects)
	{
		const NetworkObject object(value.toObject());
		if (object.type() == NetworkObject::Type::Location && object.name().compare(roomName, Qt::CaseInsensitive) == 0)
		{
			room = object;
		}
		else if (object.type() == NetworkObject::Type::Host)
		{
			existingNames.append(object.name().toLower());
		}
	}
	if (room.isValid() == false)
	{
		room = NetworkObject(NetworkObject::Type::Location, roomName);
		objectManager.add(room);
	}

	const auto names = computerNames();
	for (const auto& name : names)
	{
		if (existingNames.contains(name.toLower()) == false)
		{
			objectManager.add(NetworkObject(NetworkObject::Type::Host, name, name, {}, {}, {}, room.uid()));
		}
	}

	VeyonCore::config().setValue(networkObjectsKey, objectManager.objects(), networkObjectsGroup);
}



// "Room 237" becomes "237-", "Business Lab" becomes "BUSINESSLA-"
void RoomSetupDialog::suggestPrefix()
{
	if (m_prefixEdited == false)
	{
		static const QRegularExpression numberRX{QStringLiteral("[A-Za-z]?[0-9]+[A-Za-z]?\\b")};
		static const QRegularExpression invalidRX{QStringLiteral("[^A-Za-z0-9]")};

		const auto room = m_room->text();
		const auto match = numberRX.match(room);
		auto prefix = (match.hasMatch() ? match.captured() : room.normalized(QString::NormalizationForm_D)).toUpper();
		prefix.remove(invalidRX);
		prefix.truncate(MaximumPrefixLength - 1);
		m_prefix->setText(prefix.isEmpty() ? QString{} : prefix + QLatin1Char('-'));
	}

	validate();
}



QStringList RoomSetupDialog::computerNames() const
{
	const auto digits = m_count->value() > 99 ? 3 : 2;

	QStringList names;
	names.reserve(m_count->value());
	for (int i = 1; i <= m_count->value(); ++i)
	{
		names.append(m_prefix->text().trimmed() + QStringLiteral("%1").arg(i, digits, 10, QLatin1Char('0')));
	}
	return names;
}



void RoomSetupDialog::validate()
{
	static const QRegularExpression nameRX{QStringLiteral("^(?![0-9]+$)[A-Za-z0-9][A-Za-z0-9-]*[A-Za-z0-9]$")};

	const auto names = computerNames();
	const auto isPrefixValid = nameRX.match(names.last()).hasMatch() && names.last().size() <= MaximumNameLength;

	if (m_prefix->text().trimmed().isEmpty())
	{
		m_preview->clear();
	}
	else if (isPrefixValid)
	{
		m_preview->setText(tr("Names: <b>%1</b><br><br>Every computer of a student needs one of these names in Windows. "
							  "You can change it with Veyon Configurator on that computer.")
							   .arg(names.size() > 3 ? names[0] + QStringLiteral(", ") + names[1] + QStringLiteral(" ... ") + names.last() :
													   names.join(QStringLiteral(", "))));
	}
	else
	{
		m_preview->setText(tr("Windows does not accept these names. Use letters, numbers and - only. A name needs at least one letter or -."));
	}

	m_addButton->setEnabled(isPrefixValid && m_prefix->text().trimmed().isEmpty() == false && m_room->text().simplified().isEmpty() == false);
}
