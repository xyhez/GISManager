#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QTimer>

#include <QFile>
#include <QTextStream>
#include <QWebEngineView>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebChannel>
#include <QUrl>
#include <QDebug>
#include <QIODevice>
#include <QWebEngineView>
#include <QWebEngineSettings>
#include <QWebChannel>
#include <QVBoxLayout>
#include <QThread>
#include <QDate>

#include "bridge.h"
#include "network.h"
#include "login.h"
#include "detaileduserinfo.h"
#include "customwidge.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    // 初始化
    void init();

    //注册信号槽
    void creatConnect();

    // 设置背景样式
    void setStyle();

    // 设置所有按钮的未选中样式
    void setBtnStyle();

    // 设置当前按钮被选中的样式
    void setCurrBtnStyle(QPushButton* btn);

    // 初始化主页面折线图
    void initChart1();

    // 障碍物页面折线图
    void initChart2();

    // 向User数组中插入用户信息
    void insertUserInfo(struct st_user);

    // 向Point数组中插入数据
    void insertPointInfo(struct st_point);

    // 向Rect数组中插入数据
    void insertRectInfo(struct st_rect);

    // 更新用户信息表中的数据
    void addUserInfo();

    //将point数据添加到表中（更新表）
    void addPoint();

    //将数据添加到表中（更新表）
    void addRect();

    // 显示地图
    void showMap();
protected:
    // 重写事件
    void closeEvent(QCloseEvent *event) override;

    // 授权码列表初始化
    void initListWidget();

    // 点击管理该用户不再弹出窗口，直接跳转到授权码管理页面进行展示，以下是接口函数
    void initUserInfo(st_user user);

    // 信息提示窗口
    void noticeWindow(QString message);

    // 截止日期校验
    bool checkDateTimeFormat(const QString& input) {
        // 定义日期时间格式
        QString format = "yyyy-MM-dd HH:mm:ss";
        // 使用QDateTime::fromString将输入字符串按照指定格式解析
        QDateTime dateTime = QDateTime::fromString(input, format);
        // 如果解析后的日期时间有效，并且输入字符串与解析后的日期时间重新转换为字符串后一致，则说明格式合法
        return dateTime.isValid() && dateTime.toString(format) == input;
    }

    // 状态栏初始化
    void initstatusBar();


private slots:
    void on_pushButton_clicked();

    void on_pushButton_2_clicked();

    void on_pushButton_4_clicked();

    void on_pushButton_3_clicked();

    void on_checkbtn_clicked();


    void on_flashbtn_clicked();

    void on_checkauthbtn_clicked();
    void on_pushButton_restore_9_clicked();

    void on_pushButton_save_clicked();

    void on_pushButton_deleteUseer_5_clicked();

signals:
    void e_getLatestData();

    // 将报文转交到net线程发送，避免跨线程
    void e_sendJsonMessage(const QJsonObject &json);

    // 发送要展示的用户信息
    void e_showUserInfo(struct st_user);

    // 删除指定用户
    void e_deleteUser(struct st_user);

    // 修改用户信息
    void e_alterUserInfo(st_user oldUser,st_user newUser);



private:
    Ui::MainWindow *ui;
    QLabel *userLabel = new QLabel("未登录");
    QLabel *companyLabel = new QLabel("XXX科技有限公司");
    QLabel *supportLabel = new QLabel("技术支持电话：137XXXX7881");
    QLabel *startupLabel = new QLabel("设备开机时间：0天0小时1分钟17秒");
    QLabel *systemTimeLabel = new QLabel("系统时间：2025-12-10 14:52:24");

    // 网络模块
    std::shared_ptr<Network> m_network;

    // 登录页面
    login* m_login = nullptr;

    Bridge* bridge = nullptr;

    detailedUserInfo* m_detailUser = nullptr;

    // 网络线程
    QThread* m_netThread = nullptr;

    // 用户数据
    QVector<struct st_user> userVec;
    // Point数据
    QVector<struct st_point> pointVec;
    // Rect数据
    QVector<struct st_rect> rectVec;

    int signle;

    //折线图X,Y轴
    qreal maxX1 = 0;
    qreal maxY1 = 10;

    // 障碍物数据
    uint pointCount = 0;
    uint rectCount = 0;


    // 用户数据折线图
    QChart *userChart = nullptr;

    QChartView *userChartView = nullptr;

    QLineSeries *userEeries = nullptr;

    // 障碍物饼图
    QPieSeries* obstacleSeries = nullptr;
    QChart *obstacleChart = nullptr;
    QChartView *obstacleChartView = nullptr;
    QPieSlice *pointSlice = nullptr;
    QPieSlice *rectSlice = nullptr;

    // 地图
    QWebEngineView *webView = nullptr;
    QWebEngineSettings *settings = nullptr;

    QWebChannel* chan = new QWebChannel(this);

    // 数据刷新定时器
    QTimer* refreshData = nullptr;
    const int REFRESH_MS = 60000; // 60s

    // 授权码页面当前用户信息
    struct st_user currentUser;

    // 一秒的定时器更新当前的时间
    QTimer* m_systime = nullptr;
    const int UPDATESYSTIME_MS = 200;



/************************QSS样式**********************/
    QString messagebox_style = "QMessageBox { "
                               "font-size: 18px; "
                               "font-weight: 500; "
                               "color: #666666; "
                               "background-color: #f5f5f5; " // 设置背景颜色为浅灰色
                               "border: 2px solid #ddd; "    // 设置边框颜色和宽度
                               "border-radius: 10px; "       // 设置边框圆角
                               "padding: 20px; "             // 设置内边距
                               "}"
                               "QPushButton { "
                               "font-size: 16px; "
                               "font-weight: 400; "
                               "color: #333333; "
                               "background-color: #e0e0e0; " // 设置按钮背景颜色
                               "border: 1px solid #ccc; "    // 设置按钮边框颜色和宽度
                               "border-radius: 5px; "        // 设置按钮边框圆角
                               "padding: 5px 10px; "         // 设置按钮内边距
                               "margin: 5px; "               // 设置按钮外边距
                               "}"
                               "QPushButton:hover { "
                               "background-color: #d0d0d0; " // 设置按钮悬停时的背景颜色
                               "}";
    QString frame_style = "border-radius: 20px;"
                          "background: #F8F9FA;";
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

    QString tableStyle = R"(
                            QTableWidget {
                                gridline-color: #e0e0e0;
                                selection-background-color: #bde0fe;
                                selection-color: #000000;
                                alternate-background-color: #f8f9fa;
                            }

                            QHeaderView::section {
                                background-color: #3a546f;
                                color: white;
                                padding: 4px;
                                border: 1px solid #6b7280;
                                font-weight: bold;
                            }

                            QTableWidget::item {
                                padding: 6px;
                                border: 1px solid #e0e0e0;
                                font-size: 12px;
                            }
    )";
    QString label = "font-size: 18px;"
                    "font-weight: 500;"
                    "color: #666666;";
    QString lineEdit = "QLineEdit {"
                       "    border: 2px solid #dcdcdc;"
                       "    border-radius: 15px;"
                       "    padding: 12px 15px;"
                       "    font-size: 18px;"
                       "    background-color: white;"
                       "    lineedit-password-character: 9679;"  // 圆点字符
                       "}"
                       "QLineEdit:focus {"
                       "    border: 2px solid #8ab8ff;"
                       "    background-color: #f8fdff;"
                       "}";
    QString groupBoxStyle = "QGroupBox {"
                            "    border: 2px solid #6b8cb0;"      // 蓝色边框
                            "    border-radius: 6px;"
                            "    margin-top: 1ex;"
                            "    padding: 10px 15px;"
                            "    background-color: #e9ecef;"      // 浅蓝背景
                            "}"
                            "QGroupBox::title {"
                            "    subcontrol-origin: margin;"
                            "    subcontrol-position: top left;"
                            "    left: 10px;"
                            "    padding: 0 8px;"
                            "    background-color: #6b8cb0;"      // 标题背景
                            "    color: white;"                   // 标题文字颜色
                            "    border-radius: 3px;"
                            "    font-weight: bold;"
                            "}";
    QString CalendarWidgetStyle = R"(/* 整个日历部件 */
        QCalendarWidget QWidget {
            background-color: #f9f9f9;
            color: #333333;
            font-family: "Segoe UI", "Microsoft YaHei";
            font-size: 13px;
        }

        /* 导航栏 */
        QCalendarWidget QToolButton {
            background-color: #e0e0e0;
            color: #333333;
            border: none;
            border-radius: 4px;
            margin: 3px;
            padding: 5px 8px;
        }

        QCalendarWidget QToolButton:hover {
            background-color: #d0d0d0;
        }

        QCalendarWidget QToolButton:pressed {
            background-color: #c0c0c0;
        }

        /* 星期标题 */
        QCalendarWidget QHeaderView::section {
            background-color: #f0f0f0;
            color: #2a9d8f;
            font-weight: bold;
            padding: 3px;
            border: none;
        }

        /* 日期单元格 */
        QCalendarWidget QAbstractItemView {
            selection-background-color: #2a9d8f;
            selection-color: #ffffff;
            background-color: #f9f9f9;
            border: none;
        }

        /* 今天 */
        #qt_calendar_calendarview::item:!selected:#qt_calendar_currentday {
            background-color: #e9c46a;
            color: #333333;
            font-weight: bold;
            border-radius: 4px;
        }

        /* 其他月份 */
        #qt_calendar_calendarview::item:!selected:#qt_calendar_othermonth {
            color: #b0b0b0;
        }

        /* 悬停 */
        #qt_calendar_calendarview::item:!selected:hover {
            background-color: #e0e0e0;
            border-radius: 4px;
    })";
};
#endif // MAINWINDOW_H
