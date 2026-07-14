#include "customwidge.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSpacerItem>

CustomWidge::CustomWidge(const QString &username,
                         const QString &auth_deadline,
                         const QString &remainingTime,
                         QWidget *parent)
    : QWidget(parent),
    username_txt(new QLabel("用户名:", this)),
    auth_deadline_txt(new QLabel("授权码到期时间:", this)),
    remainingTime_txt(new QLabel("剩余时间:", this)),
    username_label(new QLabel(username, this)),
    auth_deadline_label(new QLabel(auth_deadline, this)),

    bt_setting(new QPushButton("设置", this))
{
    // 根据到期时间判断是否已经过期
    //

    QString remaintime = calculateDays(auth_deadline);


    remainingTime_label = new QLabel(remaintime, this);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setSpacing(10); // 设置布局中的间隔

    username_txt->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    auth_deadline_txt->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    remainingTime_txt->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    username_label->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    auth_deadline_label->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    remainingTime_label->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    QSpacerItem *spacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

    // 创建水平布局并添加控件
    QHBoxLayout *H_username_layout = new QHBoxLayout();
    H_username_layout->addWidget(username_txt);
    H_username_layout->addWidget(username_label);

    QHBoxLayout *H_auth_deadline_layout = new QHBoxLayout();
    H_auth_deadline_layout->addWidget(auth_deadline_txt);
    H_auth_deadline_layout->addWidget(auth_deadline_label);

    QHBoxLayout *H_remainingTime_layout = new QHBoxLayout();
    H_remainingTime_layout->addWidget(remainingTime_txt);
    H_remainingTime_layout->addWidget(remainingTime_label);

    QHBoxLayout *H_bt_layout = new QHBoxLayout();
    H_bt_layout->addSpacerItem(spacer); // 添加间隔
    H_bt_layout->addWidget(bt_setting);

    connect(bt_setting,&QPushButton::clicked,this,[=](){
        emit e_settingUser(username,remaintime);
    });

    // 将水平布局添加到主垂直布局
    layout->addLayout(H_username_layout);
    layout->addLayout(H_auth_deadline_layout);
    layout->addLayout(H_remainingTime_layout);
    layout->addLayout(H_bt_layout);

    this->setLayout(layout); // 设置主布局
    layout->update(); // 更新布局

    setStyle();
}

// 设置控件样式
void CustomWidge::setStyle() {
    // 单元格样式
    this->setStyleSheet(
        "QWidget {"
        "background-color: #ced4da;" // 浅蓝色背景
        "border-radius: 10px;"      // 圆角半径为10像素
        // "border: 1px solid #000000;" // 可选：设置边框颜色和宽度
        "}"
        );
    // label样式
    QString labelStyle = "QLabel {"
                         "    background-color: #6b8cb0;"
                         "    color: white;"
                         "    padding: 8px 16px;"
                         "    border-radius: 10px;"
                         "    font-size: 17px;"
                         "    min-width: 100px;" // 设置最小宽度
                         "    min-height: 20px;" // 设置最小高度
                         "}";
    QString bt_style =  "QPushButton{"
                       "border-radius: 15px;"
                       "background-color: #6b8cb0;"
                       "color: white;"
                       "font-size: 14px;"
                       "}"
                       "QPushButton:hover{"        // 鼠标悬停伪状态
                       "background-color: #3a546f;"
                       "border: 2px solid #0D47A1;"
                       "}";

    // 应用样式
    username_txt->setStyleSheet(labelStyle);
    auth_deadline_txt->setStyleSheet(labelStyle);
    remainingTime_txt->setStyleSheet(labelStyle);
    username_label->setStyleSheet(labelStyle);
    auth_deadline_label->setStyleSheet(labelStyle);
    if(remainingTime_label->text().contains("过期")) {
        QString label = "QLabel {"
                             "    background-color: rgba(74, 85, 104, 180);"
                             "    color: #aa0000;"
                             "    padding: 8px 16px;"
                             "    border-radius: 10px;"
                             "    font-size: 17px;"
                             "    min-width: 100px;" // 设置最小宽度
                             "    min-height: 20px;" // 设置最小高度
                             "}";
        remainingTime_label->setStyleSheet(label);
    } else {
        QString label = "QLabel {"
                        "    background-color: rgba(74, 85, 104, 180);"
                        "    color: #005500;"
                        "    padding: 8px 16px;"
                        "    border-radius: 10px;"
                        "    font-size: 17px;"
                        "    min-width: 100px;" // 设置最小宽度
                        "    min-height: 20px;" // 设置最小高度
                        "}";
        remainingTime_label->setStyleSheet(label);
    }

    bt_setting->setStyleSheet(bt_style);
    bt_setting->setMinimumSize(100,30);
}


