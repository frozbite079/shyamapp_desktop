#include "logindialog.h"

#include "auth.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QPixmap>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Sign in"));
    setFixedWidth(380);

    auto *brand = new QLabel;
    brand->setAlignment(Qt::AlignCenter);
    brand->setStyleSheet("background: #ffffff; border: 1px solid #e6eaf2; border-radius: 18px; padding: 6px;");
    brand->setPixmap(QPixmap(QStringLiteral(":/logo_full.jpeg")).scaledToWidth(240, Qt::SmoothTransformation));
    auto *sub = new QLabel(tr("Shyam Agencies Dabhoi – sign in to continue"));
    sub->setAlignment(Qt::AlignCenter);
    sub->setObjectName("pageSub");

    m_user = new QLineEdit(QString::fromLatin1(Auth::kUsername));
    m_user->setPlaceholderText(tr("Username"));
    m_pass = new QLineEdit;
    m_pass->setPlaceholderText(tr("Password"));
    m_pass->setEchoMode(QLineEdit::Password);
    connect(m_pass, &QLineEdit::returnPressed, this, &LoginDialog::accept);

    m_error = new QLabel;
    m_error->setStyleSheet("color: #d32f2f;");
    m_error->setWordWrap(true);
    m_error->hide();

    m_signIn = new QPushButton(tr("Sign in"));
    m_signIn->setDefault(true);
    m_signIn->setMinimumHeight(38);
    connect(m_signIn, &QPushButton::clicked, this, &LoginDialog::accept);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(32, 30, 32, 26);
    layout->setSpacing(10);
    layout->addWidget(brand);
    layout->addWidget(sub);
    layout->addSpacing(12);
    layout->addWidget(new QLabel(tr("Username")));
    layout->addWidget(m_user);
    layout->addWidget(new QLabel(tr("Password")));
    layout->addWidget(m_pass);
    layout->addWidget(m_error);
    layout->addSpacing(6);
    layout->addWidget(m_signIn);
    if (Auth::usingDefaultPassword()) {
        auto *hint = new QLabel(tr("Default login: <b>%1</b> / <b>%2</b><br>Change it under Settings → Change password.")
                                    .arg(QString::fromLatin1(Auth::kUsername),
                                         QString::fromLatin1(Auth::kDefaultPassword)));
        hint->setObjectName("pageSub");
        hint->setWordWrap(true);
        layout->addSpacing(4);
        layout->addWidget(hint);
    }
    m_pass->setFocus();
}

void LoginDialog::accept()
{
    if (!m_signIn->isEnabled())
        return;
    if (Auth::verify(m_user->text(), m_pass->text())) {
        QDialog::accept();
        return;
    }
    ++m_failures;
    m_error->setText(tr("Incorrect username or password."));
    m_error->show();
    m_pass->clear();
    m_pass->setFocus();
    if (m_failures >= 3) {
        // Slow down repeated guessing.
        m_signIn->setEnabled(false);
        QTimer::singleShot(3000, this, [this]() { m_signIn->setEnabled(true); });
    }
}

ChangePasswordDialog::ChangePasswordDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Change password"));
    setMinimumWidth(380);

    auto makeEdit = [] {
        auto *e = new QLineEdit;
        e->setEchoMode(QLineEdit::Password);
        return e;
    };
    m_current = makeEdit();
    m_new = makeEdit();
    m_confirm = makeEdit();
    m_error = new QLabel;
    m_error->setStyleSheet("color: #d32f2f;");
    m_error->setWordWrap(true);
    m_error->hide();

    auto *form = new QFormLayout;
    form->addRow(tr("Current password"), m_current);
    form->addRow(tr("New password"), m_new);
    form->addRow(tr("Confirm new password"), m_confirm);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &ChangePasswordDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(m_error);
    layout->addWidget(buttons);
}

void ChangePasswordDialog::accept()
{
    QString error;
    if (m_new->text() != m_confirm->text())
        error = tr("The new passwords do not match.");
    else
        error = Auth::changePassword(m_current->text(), m_new->text());
    if (!error.isEmpty()) {
        m_error->setText(error);
        m_error->show();
        return;
    }
    QMessageBox::information(this, tr("Change password"), tr("Password updated."));
    QDialog::accept();
}
