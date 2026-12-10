#ifndef TOAST_NOTIFICATION_H
#define TOAST_NOTIFICATION_H

#include <QFrame>

class QLabel;

class ToastNotification : public QFrame {
public:
    explicit ToastNotification(
        const QString& message,
        QWidget* parent = nullptr
    );

    void showToast();

private:
    QLabel* label_;
};

#endif