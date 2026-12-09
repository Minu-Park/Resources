#include "Widgets/StatusMetrics.h"

#include <QLabel>
#include <QtTest>

class StatusMetricsTests : public QObject {
    Q_OBJECT
private slots:
    void omitsByPriorityAndRetainsLastDot()
    {
        StatusMetrics metrics;
        metrics.setItems({{QStringLiteral("12345"), StatusMetrics::Tone::Success, true, 1, false},
                          {QStringLiteral("67"), StatusMetrics::Tone::Warning, true, 0, false},
                          {QStringLiteral("89"), StatusMetrics::Tone::Error, true, 2, true}});
        metrics.resize(metrics.sizeHint());
        metrics.show();
        QList<QLabel*> dots;
        QList<QLabel*> values;
        for (auto* label : metrics.findChildren<QLabel*>()) {
            if (label->property("statusMetricTone").isValid()) dots << label;
            if (label->property("statusRole") == QStringLiteral("metricValue")) values << label;
        }
        QCOMPARE(dots.size(), 3);
        QCOMPARE(values.size(), 3);
        QVERIFY(dots[0]->isVisible() && dots[1]->isVisible() && dots[2]->isVisible());
        metrics.resize(metrics.sizeHint().width() - 1, metrics.height());
        QVERIFY(dots[0]->isVisible());
        QVERIFY(dots[1]->isHidden());
        QVERIFY(dots[2]->isVisible());
        metrics.resize(6, metrics.height());
        QVERIFY(dots[0]->isHidden());
        QVERIFY(dots[1]->isHidden());
        QVERIFY(dots[2]->isVisible());
        QVERIFY(values[2]->isHidden());
        metrics.resize(5, metrics.height());
        QVERIFY(dots[2]->isHidden());
        metrics.setWidthBudget(12);
        QCOMPARE(metrics.sizeHint().width(), 12);
    }

    void reservesTrailingInset()
    {
        StatusMetrics metrics;
        QCOMPARE(metrics.trailingInset(), 0);
        metrics.setTrailingInset(8);
        QCOMPARE(metrics.trailingInset(), 8);
        QCOMPARE(metrics.sizeHint().width(), 0);

        {
            StatusMetrics hidden;
            hidden.setTrailingInset(8);
            hidden.setItems({{QStringLiteral("12345"), StatusMetrics::Tone::Success, false, 1, false}});
            QCOMPARE(hidden.sizeHint().width(), 0);
        }

        metrics.setItems({{QStringLiteral("12345"), StatusMetrics::Tone::Success, true, 1, false},
                          {QStringLiteral("67"), StatusMetrics::Tone::Warning, true, 0, false},
                          {QStringLiteral("89"), StatusMetrics::Tone::Error, true, 2, true}});
        metrics.setTrailingInset(0);
        const int widthWithoutInset = metrics.sizeHint().width();
        metrics.setTrailingInset(8);
        QCOMPARE(metrics.trailingInset(), 8);
        QCOMPARE(metrics.sizeHint().width(), widthWithoutInset + 8);

        metrics.show();
        metrics.resize(metrics.sizeHint());
        QList<QLabel*> dots;
        QList<QLabel*> values;
        for (auto* label : metrics.findChildren<QLabel*>()) {
            if (label->property("statusMetricTone").isValid()) dots << label;
            if (label->property("statusRole") == QStringLiteral("metricValue")) values << label;
        }
        QCOMPARE(dots.size(), 3);
        QCOMPARE(values.size(), 3);
        QVERIFY(values[2]->isVisible());
        QCOMPARE(values[2]->geometry().right(), metrics.width() - 1 - 8);

        metrics.resize(metrics.sizeHint().width() - 1, metrics.height());
        QVERIFY(dots[1]->isHidden());
        QVERIFY(dots[0]->isVisible() && dots[2]->isVisible());
        QVERIFY(values[2]->isVisible());
        QCOMPARE(values[2]->geometry().right(), metrics.width() - 1 - 8);

        metrics.setTrailingInset(-4);
        QCOMPARE(metrics.trailingInset(), 0);
    }
};
QTEST_MAIN(StatusMetricsTests)
#include "StatusMetricsTests.moc"
