#pragma once

#include <QDialog>

class QLabel;
class QLineEdit;
class QPushButton;

class LoginDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LoginDialog(QWidget *parent = nullptr);

protected:
    void accept() override;

private:
    QLineEdit *m_user;
    QLineEdit *m_pass;
    QLabel *m_error;
    QPushButton *m_signIn;
    int m_failures = 0;
};

class ChangePasswordDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ChangePasswordDialog(QWidget *parent = nullptr);

protected:
    void accept() override;

private:
    QLineEdit *m_current;
    QLineEdit *m_new;
    QLineEdit *m_confirm;
    QLabel *m_error;
};
