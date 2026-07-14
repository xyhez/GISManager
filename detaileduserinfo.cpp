#include "detaileduserinfo.h"
#include "ui_detaileduserinfo.h"

detailedUserInfo::detailedUserInfo(std::shared_ptr<Network> network,QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::detailedUserInfo)
    , m_net(network)
{
    ui->setupUi(this);

    this->setWindowTitle("用户信息设置");
    setStyle();
}

detailedUserInfo::~detailedUserInfo()
{
    delete ui;
}

// 创建信号槽
void detailedUserInfo::createConnect() {

}

// 设置页面样式
void detailedUserInfo::setStyle() {
    // label样式
    QString labelStyle = "font-size: 14px;"
                         "font-weight: 500;"
                         "color: #666666;"
                         "background-color: #f8fdff;";
    ui->label_username->setStyleSheet(labelStyle);
    ui->label_pw->setStyleSheet(labelStyle);
    ui->label_phonenum->setStyleSheet(labelStyle);
    ui->label_authcode->setStyleSheet(labelStyle);
    ui->label_location->setStyleSheet(labelStyle);
    ui->label_email->setStyleSheet(labelStyle);
    ui->label_company->setStyleSheet(labelStyle);
    ui->label_authcode_deadline->setStyleSheet(labelStyle);
    ui->label_authcode_status->setStyleSheet(labelStyle);
    ui->label_authcode_status_2->setStyleSheet(labelStyle);
}

// 提交
void detailedUserInfo::on_pushButton_submit_clicked()
{

}

// 取消
void detailedUserInfo::on_pushButton_cancel_clicked()
{
    emit e_closeWindow();
}

// 初始化要展示的用户信息
void detailedUserInfo::initUserInfo(st_user user) {
    ui->lineEdi_username->setText(user.username);
    ui->lineEdit_pw->setText(user.pw);
    ui->lineEdit_phonenum->setText(user.phonenum);
    ui->lineEdit_company->setText(user.company);
    ui->lineEdit_email->setText(user.email);
    ui->lineEdit_location->setText("NAN");
    ui->lineEdit_authcode->setText(user.authcode);
    ui->lineEdit_authcode_deadline->setText(user.authcode_deadline);

    m_user = user;
}

