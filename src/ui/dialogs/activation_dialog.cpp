#include "activation_dialog.h"

#include <QApplication>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

ActivationDialog::ActivationDialog(QWidget *parent)
	: QDialog(parent)
{
	setWindowTitle(tr("MediaMuster"));
	setWindowFlag(Qt::WindowContextHelpButtonHint, false);
	setMinimumWidth(420);

	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(24, 24, 24, 20);
	layout->setSpacing(8);
	layout->setSizeConstraint(QLayout::SetFixedSize);

	auto *header = new QHBoxLayout;
	header->setSpacing(14);
	auto *icon = new QLabel(this);
	icon->setPixmap(QApplication::windowIcon().pixmap(QSize(64, 64), devicePixelRatioF()));
	header->addWidget(icon, 0, Qt::AlignTop);

	auto *instructions = new QLabel(tr("Enter your licence key to activate the software on this computer. An Internet connection is required for a one-time check."), this);
	instructions->setWordWrap(true);
	instructions->setAlignment(Qt::AlignLeading | Qt::AlignTop);
	header->addWidget(instructions, 1);
	layout->addLayout(header);
	layout->addSpacing(8);

	auto *code = new QLineEdit(this);
	auto *label = new QLabel(tr("Licence key"), this);
	label->setBuddy(code);
	code->setAccessibleName(label->text());
	layout->addWidget(label);
	layout->addWidget(code);
	m_message = new QLabel(this);
	m_message->setWordWrap(true);
	m_message->setTextFormat(Qt::PlainText);
	m_message->hide();
	layout->addWidget(m_message);
	layout->addSpacing(8);

	auto *actions = new QHBoxLayout;
	auto *buy = new QPushButton(tr("Buy licence"), this);
	buy->setAutoDefault(false);
	actions->addWidget(buy);
	actions->addStretch();
	auto *buttons = new QDialogButtonBox(this);
	auto *quit = buttons->addButton(tr("Quit"), QDialogButtonBox::RejectRole);
	quit->setAutoDefault(false);
	auto *activate = buttons->addButton(tr("Activate"), QDialogButtonBox::AcceptRole);
	activate->setDefault(true);
	activate->setEnabled(false);
	actions->addWidget(buttons);
	layout->addLayout(actions);

	connect(buy, &QPushButton::clicked, this, [this]
			{
		if (!QDesktopServices::openUrl(QUrl(QStringLiteral("https://mediamuster.lemonsqueezy.com"))))
			showMessage(tr("Open mediamuster.lemonsqueezy.com in your browser to buy a licence.")); });
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	connect(code, &QLineEdit::textChanged, this, [this, activate](const QString &text)
			{
		activate->setEnabled(!text.trimmed().isEmpty());
		m_message->hide(); });
	connect(activate, &QPushButton::clicked, this, [this, code]
			{ emit activationRequested(code->text().trimmed()); });
	code->setFocus();
}

void ActivationDialog::showMessage(const QString &message)
{
	m_message->setText(message);
	m_message->setVisible(!message.isEmpty());
}

void ActivationDialog::setBusy(bool busy)
{
	m_busy = busy;
	setEnabled(!busy);
}

void ActivationDialog::reject()
{
	if (!m_busy)
		QDialog::reject();
}
