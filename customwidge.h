#ifndef CUSTOMWIDGE_H
#define CUSTOMWIDGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QSpacerItem>
#include <QDate>

class CustomWidge:public QWidget
{
    Q_OBJECT
public:
    CustomWidge(const QString &username,
                const QString &auth_deadline,
                const QString &remainingTime,
                QWidget *parent = nullptr);

    void setStyle();

    // 计算deadline距今的时间
    static QString calculateDays(const QString &dateTimeString) {
        // 将字符串转换为QDateTime对象
        QDateTime givenDateTime = QDateTime::fromString(dateTimeString, "yyyy-MM-dd HH:mm:ss");

        // 获取当前日期和时间
        QDateTime currentDateTime = QDateTime::currentDateTime();

        // 计算两个日期时间之间的天数差
        qint64 msecsDiff = givenDateTime.msecsTo(currentDateTime);

        // 将毫秒差转换为天数差
        int days = msecsDiff / (1000 * 60 * 60 * 24);

        // 根据天数差判断是过去还是将来
        if (msecsDiff > 0) {
            // 已经过去的天数
            return QString("已过期%1天").arg(days);
        } else if (msecsDiff < 0) {
            // 距离今天的天数
            return QString("%1天").arg(-(days-1));
        } else {
            // 正好是今天
            return "1天";
        }
    }
signals:
    void e_settingUser(QString username,QString remaintime);
private:
    QLabel *username_txt;
    QLabel *auth_deadline_txt;
    QLabel *remainingTime_txt;
    QLabel *username_label;
    QLabel *auth_deadline_label;
    QLabel *remainingTime_label;
    QPushButton *bt_setting;

};

#endif // CUSTOMWIDGE_H
