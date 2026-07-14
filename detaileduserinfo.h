#ifndef DETAILEDUSERINFO_H
#define DETAILEDUSERINFO_H

#include <QWidget>

#include "network.h"

namespace Ui {
class detailedUserInfo;
}

class detailedUserInfo : public QWidget
{
    Q_OBJECT

public:
    explicit detailedUserInfo(std::shared_ptr<Network> network = nullptr, QWidget *parent = nullptr);
    ~detailedUserInfo();

    // 创建信号槽
    void createConnect();

    // 设置页面样式
    void setStyle();

    // 初始化要展示的用户信息
    void initUserInfo(st_user);

private slots:
    void on_pushButton_submit_clicked();

    void on_pushButton_cancel_clicked();

signals:
    // 关闭窗口
    void e_closeWindow();

private:
    Ui::detailedUserInfo *ui;

    std::shared_ptr<Network> m_net;

    struct st_user m_user;
};

#endif // DETAILEDUSERINFO_H
