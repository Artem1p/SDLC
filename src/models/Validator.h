#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include "core/Validation.h"

// Правила проверки ввода (fb::check) для QML: Validator.phone(text) → текст ошибки или ""
class Validator : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    Q_INVOKABLE QString name(const QString& s) const { return fb::check::name(s); }
    Q_INVOKABLE QString phone(const QString& s) const { return fb::check::phone(s); }
    Q_INVOKABLE QString normalizedPhone(const QString& s) const { return fb::check::normalizedPhone(s); }
    Q_INVOKABLE QString password(const QString& s) const { return fb::check::password(s); }
    Q_INVOKABLE QString passwordRepeat(const QString& p, const QString& r) const { return fb::check::passwordRepeat(p, r); }
    Q_INVOKABLE QString email(const QString& s) const { return fb::check::email(s); }
    Q_INVOKABLE QString birthday(const QString& s) const { return fb::check::birthday(s); }
    Q_INVOKABLE QString address(const QString& s) const { return fb::check::address(s); }
    Q_INVOKABLE QString title(const QString& s, int max = 30) const { return fb::check::title(s, max); }
    Q_INVOKABLE QString optional(const QString& s, int max) const { return fb::check::optional(s, max); }
    Q_INVOKABLE QString dayOfMonth(const QString& d, int month) const { return fb::check::dayOfMonth(d, month); }
    Q_INVOKABLE QString review(const QString& s) const { return fb::check::review(s); }
    Q_INVOKABLE QString promo(const QString& s) const { return fb::check::promo(s); }
    Q_INVOKABLE QString serverUrl(const QString& s) const { return fb::check::serverUrl(s); }
    Q_INVOKABLE QString price(const QString& s, int min = 1, int max = 9999) const { return fb::check::price(s, min, max); }
    Q_INVOKABLE QString code(const QString& s) const { return fb::check::code(s); }
};
