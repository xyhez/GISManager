#ifndef LOGIN_H
#define LOGIN_H

#include <QWidget>
#include <QPushButton>
#include <QMouseEvent>
#include <memory>
#include <QMessageBox>
#include <QPropertyAnimation>

// #include "register.h"
#include "doc.h"
#include "network.h"

namespace Ui {
class login;
}

class login : public QWidget
{
    Q_OBJECT

public:
    explicit login(std::shared_ptr<Network> network = nullptr,QWidget *parent = nullptr);
    ~login();

    // 创建信号槽
    void createConnect();

    // 设置图片资源
    void setPicRes();

    // 设置按钮、输入框控件样式
    void setBtStyle();

    // 设置超链接
    void setHyperLink();
    void onSoftwareDocClicked();
    void contactUsClicked();

    // 信息提示窗口
    void noticeWindow(QString message);

signals:
    void e_sendLoginSuccess();

    // 程序退出
    void e_close();

    /*****************网络信号***************/
    void e_checkLogin(QString, QString, QString, QString);

private slots:
    void on_pushButton_login_clicked();

    void on_pushButton_register_clicked();

    void on_pushButton_exit_clicked();
protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

    // 监控键盘事件
    void keyPressEvent(QKeyEvent *ev) override;
private:
    Ui::login *ui;

    // 网络
    std::shared_ptr<Network> m_net;

    // 用户名、密码、授权码
    QString m_username;     // 用户名
    QString m_passwd;       // 密码
    QString m_authcode;     // 授权码

    // 注册页面
    // Register* m_register;

    // 说明文档
    doc* m_doc;

    // 拖动
    bool m_dragging = false;
    QPointF m_dragPosition;



};

#endif // LOGIN_H
