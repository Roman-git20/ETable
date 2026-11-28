#include "toastNotification.h"

#include <QLabel>
#include <QHBoxLayout>
#include <QPropertyAnimation>
#include <QTimer>
#include <QAbstractAnimation>
#include <QEasingCurve>


ToastNotification::ToastNotification(
        const QString& message,
        QWidget* parent
    ) : QFrame(parent) {

    setObjectName("toast");
    setStyleSheet(R"(
        QFrame#toast {
            background-color: #30343B;
            border-radius: 10px;
        }

        QLabel {
            color: white;
            font-size: 14px;
        }
    )");

    QHBoxLayout* layout = new QHBoxLayout(this);

    label_ = new QLabel(message, this);
    label_->setWordWrap(true);

    layout->addWidget(label_);

    setFixedSize(280, 65);
}

void ToastNotification::showToast(){
    if (!parentWidget()) return;

    QWidget* parent = parentWidget();

    int x = parent->width() - width() - 20;
    int y = parent->height() - height() - 20;

    // Начальное положение — за правой границей
    move(parent->width(), y);

    show();
    raise();

    // Анимация появления
    auto* showAnimation = new QPropertyAnimation(this, "pos");

    showAnimation->setDuration(350);
    showAnimation->setStartValue(QPoint(parent->width(), y));
    showAnimation->setEndValue(QPoint(x, y));

    showAnimation->setEasingCurve(QEasingCurve::OutCubic);

    showAnimation->start(
        QAbstractAnimation::DeleteWhenStopped
    );

    // Через 3 секунды запускаем исчезновение
    QTimer::singleShot(3000, this, [this, parent, y]() {
        auto* hideAnimation =
            new QPropertyAnimation(this, "pos");

        hideAnimation->setDuration(350);
        hideAnimation->setStartValue(pos());
        hideAnimation->setEndValue(
            QPoint(parent->width(), y)
        );

        hideAnimation->setEasingCurve(QEasingCurve::InCubic);

        connect(
            hideAnimation,
            &QPropertyAnimation::finished,
            this,
            &QObject::deleteLater
        );

        hideAnimation->start(
            QAbstractAnimation::DeleteWhenStopped
        );
    });
}