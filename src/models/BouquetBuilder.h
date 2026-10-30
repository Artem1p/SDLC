#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include "models/FlowerListModel.h"

// Модель конструктора букета: шаги, упаковка и итоговая сумма (REQ-FUNC-005 – REQ-FUNC-007).
// Интерфейс на QML только показывает её состояние и вызывает методы.
class BouquetBuilder : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(FlowerListModel* flowers READ flowers CONSTANT)
    Q_PROPERTY(int stems READ stems NOTIFY changed)
    Q_PROPERTY(int total READ total NOTIFY changed)
    Q_PROPERTY(QStringList steps READ steps NOTIFY changed)
    Q_PROPERTY(int step READ step NOTIFY changed)
    Q_PROPERTY(QString stepName READ stepName NOTIFY changed)
    Q_PROPERTY(bool canGoNext READ canGoNext NOTIFY changed)

    Q_PROPERTY(QString arrangement READ arrangement WRITE setArrangement NOTIFY changed)

    Q_PROPERTY(QString pack READ pack WRITE setPack NOTIFY changed)
    Q_PROPERTY(int sheets READ sheets WRITE setSheets NOTIFY changed)
    Q_PROPERTY(int minSheets READ minSheets NOTIFY changed)
    Q_PROPERTY(QVariantList boxes READ boxes NOTIFY changed)
    Q_PROPERTY(int boxIndex READ boxIndex WRITE setBoxIndex NOTIFY changed)
    Q_PROPERTY(QString basketSize READ basketSize NOTIFY changed)
    Q_PROPERTY(int basketPrice READ basketPrice NOTIFY changed)
    Q_PROPERTY(int colorIndex READ colorIndex WRITE setColorIndex NOTIFY changed)

public:
    explicit BouquetBuilder(QObject* parent = nullptr);

    FlowerListModel* flowers() { return &m_flowers; }
    int stems() const { return m_flowers.stems(); }
    int total() const;

    QStringList steps() const;
    int step() const { return m_step; }
    QString stepName() const { return steps().value(m_step); }
    bool canGoNext() const;

    QString arrangement() const { return m_arrangement; }
    void setArrangement(const QString& a);

    QString pack() const { return m_pack; }
    void setPack(const QString& p);
    int sheets() const { return m_sheets; }
    void setSheets(int n);
    int minSheets() const;
    QVariantList boxes() const;
    int boxIndex() const { return m_boxIndex; }
    void setBoxIndex(int i);
    QString basketSize() const;
    int basketPrice() const;
    int colorIndex() const { return m_colorIndex; }
    void setColorIndex(int i);

    Q_INVOKABLE void next();
    Q_INVOKABLE void back();
    Q_INVOKABLE void reset();

signals:
    void changed();

private:
    void onCountsChanged();
    int packPrice() const;

    FlowerListModel m_flowers;
    int m_step = 0;
    QString m_arrangement = QStringLiteral("mix");
    QString m_pack = QStringLiteral("paper");
    int m_sheets = 0;
    bool m_sheetsTouched = false;
    int m_boxIndex = -1;
    int m_colorIndex = 0;
};
