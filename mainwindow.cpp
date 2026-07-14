#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_network(Network::createInstance())
    , m_login(new login(m_network))
    , bridge(new Bridge(m_network))
    , m_detailUser(new detailedUserInfo(m_network))
    , m_netThread(new QThread)
    , refreshData(new QTimer(this))
    , m_systime(new QTimer(this))
{
    ui->setupUi(this);

    creatConnect();

    // 设置全局样式
    setStyle();

    // 开启网络线程
    m_network->moveToThread(m_netThread);
    m_netThread->start();

    m_login->showNormal();

    ui->stackedWidget->setCurrentWidget(ui->page_2);
    setBtnStyle();
    setCurrBtnStyle(ui->pushButton_2);

    showMap();

    // 绘制用户活动折线图
    initChart1();
    // 绘制障碍物饼图
    initChart2();

    // 初始化
    init();
}

MainWindow::~MainWindow()
{
    delete ui;
    // if(chan!=nullptr)
    // {
    //     delete chan;
    // }
    // if(webView!=nullptr)
    // {
    //     delete webView;
    // }
    // if(settings!=nullptr)
    // {
    //     delete settings;
    // }
    // if(m_login!=nullptr)
    // {
    //     delete m_login;
    // }
    // if(bridge!=nullptr)
    // {
    //     delete bridge;
    // }
    // if(m_detailUser!=nullptr)
    // {
    //     delete m_detailUser;
    // }
    // // if(m_netThread !=nullptr)
    // {
    //     delete m_netThread;
    // }
    // if(refreshData != nullptr) {
    //     delete refreshData;
    // }
}

// 初始化
void MainWindow::init() {
    refreshData->setInterval(REFRESH_MS);
    refreshData->start();

    m_systime->setInterval(UPDATESYSTIME_MS);
    m_systime->start();

    {
        QPixmap pixmap1(":/logoimage/image/userstatus-1.png");
        QPixmap scaledPixmap1 = pixmap1.scaled(
            ui->label_status_icon_30->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            );
        ui->label_status_icon_30->setPixmap(scaledPixmap1);
    }

    {
        QPixmap pixmap1(":/logoimage/image/userstatus-1.png");
        QPixmap scaledPixmap1 = pixmap1.scaled(
            ui->label_auth_icon_18->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            );
        ui->label_auth_icon_18->setPixmap(scaledPixmap1);
    }
}

// 重写关闭窗口事件
void MainWindow::closeEvent(QCloseEvent *event) {
    refreshData->stop();
    m_systime->stop();
    qDebug()<<"客户端退出";
    QJsonObject json;
    json["type"] = "userExit";
    json["username"] = m_network->Username();
    emit e_sendJsonMessage(json);
    event->accept();
}

// 注册信号槽
void MainWindow::creatConnect()
{
    // 日历active(双击)
    connect(ui->calendarWidget,&QCalendarWidget::activated,[this](const QDate date){
        QString Date = date.toString("yyyy-MM-dd 00:00:00");
        QString remaintime = CustomWidge::calculateDays(Date);
        if(remaintime.contains("过期")) {
            QPixmap pixmap1(":/logoimage/image/userstate0.png");
            QPixmap scaledPixmap1 = pixmap1.scaled(
                ui->label_auth_icon_18->size(),
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation
                );
            ui->label_auth_icon_18->setPixmap(scaledPixmap1);
            QString label = "font-size: 18px;"
                            "font-weight: 500;"
                            "color: #ff6557;";
            ui->label_remaintime_17->setStyleSheet(label);
        } else {
            QPixmap pixmap1(":/logoimage/image/userstate1.png");
            QPixmap scaledPixmap1 = pixmap1.scaled(
                ui->label_auth_icon_18->size(),
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation
                );
            ui->label_auth_icon_18->setPixmap(scaledPixmap1);
            QString label = "font-size: 18px;"
                            "font-weight: 500;"
                            "color: #43ba3a;";
            ui->label_remaintime_17->setStyleSheet(label);
        }
        ui->lineEdit_deadline_2->setText(Date);
        ui->label_remaintime_17->setText(remaintime);

    });

    // 定时刷新器
    connect(refreshData,&QTimer::timeout,this,&MainWindow::on_flashbtn_clicked);
    connect(m_systime,&QTimer::timeout,this,[this](){
        QDateTime currentdate = QDateTime::currentDateTime();
        systemTimeLabel->setText(currentdate.toString("yyyy-MM-dd hh:mm:ss"));
    });

    // 网络已连接
    connect(m_network.get(),&Network::net_connect,this,[this](){
        // initListWidget();
        this->setWindowTitle("数据管理总站-v1.0 已连接到服务器√");
    });

    // 网络断开
    connect(m_network.get(),&Network::net_disconnect,this,[this](){
        this->setWindowTitle("数据管理总站-v1.0 服务器连接已断开X");
    });

    connect(ui->checkline,&QLineEdit::textChanged,this,&MainWindow::on_checkbtn_clicked);

    // 启动网络通讯线程
    connect(m_netThread,&QThread::started, m_network.get(), &Network::start);

    // 登录
    connect(m_login,&login::e_sendLoginSuccess,this,[this](){
        this->show();
        m_login->hide();
        // 状态栏初始化
        initstatusBar();
    });

    // 修改用户信息
    connect(this,&MainWindow::e_alterUserInfo,m_network.get(),&Network::alterUserInfo);

    // 删除指定User
    connect(this,&MainWindow::e_deleteUser,m_network.get(),&Network::deleteUser);

    // 处理User回传数据
    connect(m_network.get(),&Network::e_uploadUserSucc,this,&MainWindow::insertUserInfo);
    connect(m_network.get(),&Network::e_uploadUserSucc,this,&MainWindow::initListWidget);

    // 处理Point回传数据
    connect(m_network.get(),&Network::e_uploadPointSucc,this,&MainWindow::insertPointInfo);

    // 处理Rect回传数据
    connect(m_network.get(),&Network::e_uploadRectSucc,this,&MainWindow::insertRectInfo);

    // 处理修改用户信息结果
    connect(m_network.get(),&Network::e_alterUserInfoResult,this,[this](AddDataResult result){
        if(result == AddDataResult::OK) {
            noticeWindow("修改成功~");
            currentUser.username = ui->lineEdit_username_3->text();
            currentUser.pw = ui->lineEdit_pw_4->text();
            currentUser.phonenum = ui->lineEdit_ph->text();
            currentUser.company = ui->lineEdit_company_5->text();
            currentUser.email = ui->lineEdit_email_6->text();
            currentUser.position = ui->lineEdit_position_7->text();
            currentUser.authcode = ui->lineEdit_authcode->text();
            currentUser.authcode_deadline = ui->lineEdit_deadline_2->text();
            on_flashbtn_clicked(); // 刷新列表
        } else {
            noticeWindow("修改失败~原因不明~请再尝试一下吧~");
        }
    });

    // 处理删除用户结果
    connect(m_network.get(),&Network::e_deleteUserResult,this,[this](AddDataResult result){
        if(result == AddDataResult::OK) {
            noticeWindow("删除用户成功~");
            on_flashbtn_clicked(); // 刷新列表
            ui->lineEdit_username_3->clear();
            ui->lineEdit_pw_4->clear();
            ui->lineEdit_ph->clear();
            ui->lineEdit_company_5->clear();
            ui->lineEdit_email_6->clear();
            ui->lineEdit_position_7->clear();
            ui->lineEdit_authcode->clear();
            ui->lineEdit_deadline_2->clear();
            ui->label_remaintime_17->setText("天数");
        } else {
            noticeWindow("删除用户失败~原因不明~请再尝试一下吧~");
        }
    });

    // 更新列表
    connect(m_network.get(),&Network::refreshList,this,[this](){
        addUserInfo();
        addPoint();
        addRect();
        initChart2();
        initListWidget();
    });

    // 拉取最新数据
    connect(this,&MainWindow::e_getLatestData,m_network.get(),&Network::getLatestData);

    // 强制退出
    connect(m_network.get(),&Network::e_forceClose,this,[this](){
        QMessageBox::warning(this, "warning",  "该用户已在别处登录，此程序即将退出!");
        this->close();
    });

    // 将报文转交到net线程发送，避免跨线程
    connect(this,&MainWindow::e_sendJsonMessage,m_network.get(),&Network::sendJsonMessage);

    // 关闭detailUser窗口
    connect(m_detailUser,&detailedUserInfo::e_closeWindow,this,[this](){
        m_detailUser->hide();
    });

    // 初始化detailUser的用户信息
    connect(this,&MainWindow::e_showUserInfo,m_detailUser,&detailedUserInfo::initUserInfo);
    connect(this,&MainWindow::e_showUserInfo,this,&MainWindow::initUserInfo);

}


// 初始化按钮样式
void MainWindow::setBtnStyle()
{
    ui->pushButton->setStyleSheet(
        "border-radius: 15px;"
        "background-color: #6b8cb0;"
        "color: black;"
        "font-size: 20px;"
        );
    ui->pushButton_2->setStyleSheet(
        "border-radius: 15px;"
        "background-color: #6b8cb0;"
        "color: black;"
        "font-size: 20px;"
        );
    ui->pushButton_3->setStyleSheet(
        "border-radius: 15px;"
        "background-color: #6b8cb0;"
        "color: black;"
        "font-size: 20px;"
        );
    ui->pushButton_4->setStyleSheet(
        "border-radius: 15px;"
        "background-color: #6b8cb0;"
        "color: black;"
        "font-size: 20px;"

        );
}

// 设置被选中按钮的样式表
void MainWindow::setCurrBtnStyle(QPushButton* btn)
{
    btn->setStyleSheet(
        "border-radius: 15px;"
        "background-color: #3a546f;"
        "color: white;"
        "font-size: 20px;"
        );
}

// 初始化用户信息折线图userChart
void MainWindow::initChart1()
{
    userEeries = new QLineSeries(this);
    *userEeries << QPointF(0, 6) << QPointF(2, 4) << QPointF(3, 8)
            << QPointF(7, 4) << QPointF(10, 5) << QPointF(11, 1)
            << QPointF(13, 3) << QPointF(17, 6) << QPointF(18, 3)
            << QPointF(20, 2);

    // 2. 创建图表并添加系列
    userChart = new QChart();
    userChart->addSeries(userEeries);
    QString charttitle = QString("用户活动数据\n共%1人").arg(userVec.count());
    QFont titleFont = userChart->titleFont();  // 获取当前字体
    titleFont.setPointSize(12);            // 设置字号为16
    userChart->setTitleFont(titleFont);        // 应用新字体
    userChart->setTitle(charttitle);
    userChart->legend()->hide(); // 隐藏图例，避免遮挡
    userChart->setMinimumSize(400, 300); // 设置最小尺寸，确保可见

    // 3. 创建坐标轴并设置属性
    QValueAxis *axisX = new QValueAxis();
    axisX->setLabelFormat("%i");
    QFont fontX = axisX->labelsFont();
    fontX.setPointSize(12);
    axisX->setLabelsFont(fontX);
    axisX->setRange(0, 24); // 显式设置X轴范围
    userChart->addAxis(axisX, Qt::AlignBottom);
    userEeries->attachAxis(axisX);

    QValueAxis *axisY = new QValueAxis();
    axisY->setLabelFormat("%i");
    QFont fontY = axisX->labelsFont();
    fontY.setPointSize(12);
    axisY->setLabelsFont(fontY);

    axisY->setRange(0, maxY1);
    userChart->addAxis(axisY, Qt::AlignLeft);
    userEeries->attachAxis(axisY);

    // 4. 创建图表视图
    userChartView = new QChartView(userChart,this);
    userChartView->setRenderHint(QPainter::Antialiasing);
    userChart->setParent(userChartView);

    QLayout *existingLayout = ui->frame->layout();
    if (existingLayout) {
        delete existingLayout;
    }

    // 创建新布局并添加图表视图
    QVBoxLayout *layout = new QVBoxLayout(ui->frame);
    layout->setContentsMargins(0, 0, 0, 0); // 设置边距为0
    layout->setSpacing(0); // 设置间距为0
    layout->addWidget(userChartView);

    // 可选：设置chartwidget的背景色，便于调试
    ui->frame->setStyleSheet("background-color: lightgray;");
}

// 初始化障碍物饼图
void MainWindow::initChart2()
{
    pointCount = pointVec.size();
    rectCount = rectVec.size();
    // 1. 创建饼图数据（QPieSeries 代替 QLineSeries）
    obstacleSeries = new QPieSeries(this);
    rectSlice  = obstacleSeries->append("矩形障碍物", rectCount);
    pointSlice = obstacleSeries->append("单点障碍物", pointCount);
    obstacleSeries->setLabelsVisible(true);
    rectSlice->setLabel(QString("矩形: %1").arg(rectSlice ->value()));
    pointSlice->setLabel(QString("单点: %1").arg(pointSlice->value()));

    // 2. 创建图表
    obstacleChart = new QChart();
    obstacleChart->addSeries(obstacleSeries);
    QString charttitle = "障碍物分布数据";
    QFont titleFont = obstacleChart->titleFont();
    titleFont.setPointSize(12);
    obstacleChart->setTitleFont(titleFont);
    obstacleChart->setTitle(charttitle);
    // obstacleChart->legend()->setAlignment(Qt::AlignRight);  // 显示图例放右侧

    // 4. 创建图表视图（保持不变）
    obstacleChartView = new QChartView(obstacleChart,this);
    obstacleChartView->setRenderHint(QPainter::Antialiasing);
    obstacleChart->setParent(obstacleChartView);

    // 5. 布局部分保持不变
    QLayout *existingLayout = ui->obstacle_frame->layout();
    if (existingLayout) {
        delete existingLayout;
    }
    QVBoxLayout *layout = new QVBoxLayout(ui->obstacle_frame);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(obstacleChartView);
    ui->obstacle_frame->setStyleSheet("background-color: lightgray;");
}

// 显示障碍物地图
void MainWindow::showMap()
{
    QLayout *existingLayout = ui->gis_frame->layout();
    if (existingLayout) {
        delete existingLayout;
    }
    QVBoxLayout *layout = new QVBoxLayout(ui->gis_frame);
    layout->setContentsMargins(0, 0, 0, 0);


    // 创建WebEngineView并添加到布局
    webView = new QWebEngineView(ui->gis_frame);
    layout->addWidget(webView);
    webView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding); // 自动拉伸

    // 配置WebEngine设置
    settings = webView->settings();

    settings->setAttribute(QWebEngineSettings::LocalContentCanAccessRemoteUrls, true); // 允许本地文件访问远程资源

    webView->load(QUrl("qrc:/BDMAP/baidumapclient.html"));
    webView->show();
    // 连接加载完成信号（可选）
    connect(webView, &QWebEngineView::loadFinished, [=](bool success) {
        if (success) {
            qDebug() << "地图加载成功！当前URL：" << webView->url();
        } else {
            qWarning() << "地图加载失败！当前URL：" << webView->url();
        }
    });
    ui->gis_frame->setStyleSheet("background-color: lightgray;");

    chan->registerObject("bridge", bridge);   // 名字就是 JS 使用的对象名
    webView->page()->setWebChannel(chan);
}

// 设置背景样式和按钮样式
void MainWindow::setStyle()
{
    this->setStyleSheet(
        "background-color: #e9ecef;"  // 设置为白色和图标背景一样
        "border-radius: 8px;"
        );
    QPixmap pixmap2(":/logoimage/image/userstatus-1.png"); // 资源路径
    QPixmap scaledPixmap2 = pixmap2.scaled(
        ui->label_15->size(),       // 目标大小
        Qt::KeepAspectRatio,      // 保持纵横比
        Qt::SmoothTransformation  // 平滑缩放（高质量）
        );
    ui->label_15->setPixmap(scaledPixmap2);


    QPixmap pixmap3(":/logoimage/image/userstatus-1.png"); // 资源路径
    QPixmap scaledPixmap3 = pixmap3.scaled(
        ui->label_26->size(),       // 目标大小
        Qt::KeepAspectRatio,      // 保持纵横比
        Qt::SmoothTransformation  // 平滑缩放（高质量）
        );
    ui->label_26->setPixmap(scaledPixmap3);

    // ui->widget->setStyleSheet(
    //     "border-radius: 20px;"
    //     "background: wite;"
    // );

    // 有名框架
    ui->frame_2->setStyleSheet(frame_style);
    ui->frame_3->setStyleSheet(frame_style);
    ui->frame_4->setStyleSheet(frame_style);
    ui->frame_5->setStyleSheet(frame_style);
    ui->frame_6->setStyleSheet(frame_style);

    // 管理授权码按钮
    ui->checkauthbtn->setStyleSheet(bt_style);
    // 搜索按钮
    ui->checkbtn->setStyleSheet(bt_style);
    // 刷新按钮
    ui->flashbtn->setStyleSheet(bt_style);
    ui->pushButton_deleteUseer_5->setStyleSheet(bt_style);
    ui->pushButton_restore_9->setStyleSheet(bt_style);
    ui->pushButton_30day_8->setStyleSheet(bt_style);
    ui->pushButton_60day_7->setStyleSheet(bt_style);
    ui->pushButton_90day_6->setStyleSheet(bt_style);
    ui->pushButton_save->setStyleSheet(bt_style);

    // 设置用户表样式
    ui->tableWidget_user->setStyleSheet(tableStyle);
    // 启用交替行颜色
    ui->tableWidget_user->setAlternatingRowColors(true);
    ui->tableWidget_user->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    // 隐藏水平滚动条
    // ui->tableWidget_user->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // 设置表格为只读模式
    ui->tableWidget_user->setEditTriggers(QAbstractItemView::NoEditTriggers);


    // 设置point表样式
    ui->tableWidget_point->setStyleSheet(tableStyle);
    // 启用交替行颜色
    ui->tableWidget_point->setAlternatingRowColors(true);
    ui->tableWidget_point->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    // 隐藏水平滚动条
    ui->tableWidget_point->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // 设置表格为只读模式
    ui->tableWidget_point->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // 设置Rect表样式
    ui->tableWidget_rect->setStyleSheet(tableStyle);
    // 启用交替行颜色
    ui->tableWidget_rect->setAlternatingRowColors(true);
    ui->tableWidget_rect->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    // 隐藏水平滚动条
    ui->tableWidget_rect->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // 设置表格为只读模式
    ui->tableWidget_rect->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // label样式
    ui->label_username_20->setStyleSheet(label);
    ui->label_pw_22->setStyleSheet(label);
    ui->label_company_24->setStyleSheet(label);
    ui->label_email_27->setStyleSheet(label);
    ui->label_position_28->setStyleSheet(label);
    ui->label_status_29->setStyleSheet(label);
    ui->label_authcode_6->setStyleSheet(label);
    ui->label_auth_status_10->setStyleSheet(label);
    ui->label_deadline_12->setStyleSheet(label);
    ui->label_remaintime_14->setStyleSheet(label);
    ui->label_remaintime_17->setStyleSheet(label);
    ui->label_ph_12->setStyleSheet(label);
    ui->label_usernum_6->setStyleSheet(label);

    // lineEdit样式
    ui->lineEdit_username_3->setStyleSheet(lineEdit);
    ui->lineEdit_pw_4->setStyleSheet(lineEdit);
    ui->lineEdit_company_5->setStyleSheet(lineEdit);
    ui->lineEdit_email_6->setStyleSheet(lineEdit);
    ui->lineEdit_position_7->setStyleSheet(lineEdit);
    ui->lineEdit_authcode->setStyleSheet(lineEdit);
    ui->lineEdit_deadline_2->setStyleSheet(lineEdit);
    ui->lineEdit_ph->setStyleSheet(lineEdit);
    ui->checkline->setStyleSheet(lineEdit);

    // groupBox样式
    ui->groupBox->setStyleSheet(groupBoxStyle);
    ui->groupBox_2->setStyleSheet(groupBoxStyle);
    ui->groupBox_3->setStyleSheet(groupBoxStyle);
    ui->groupBox_4->setStyleSheet(groupBoxStyle);
    ui->groupBox_5->setStyleSheet(groupBoxStyle);
    ui->groupBox_6->setStyleSheet(groupBoxStyle);
    ui->groupBox_7->setStyleSheet(groupBoxStyle);

    // calenderWidget样式
    ui->calendarWidget->setStyleSheet(CalendarWidgetStyle);
}

// 插入User
void MainWindow::insertUserInfo(struct st_user user) {
    userVec.append(user);
}

// 插入point
void MainWindow::insertPointInfo(struct st_point point) {
    pointVec.append(point);
}

// 插入rect
void MainWindow::insertRectInfo(struct st_rect rect) {
    rectVec.append(rect);
}

// 在表中添加用户信息
void MainWindow::addUserInfo()
{
    ui->tableWidget_user->setHorizontalHeaderLabels({
        "用户名", "密码", "手机号", "公司", "邮箱", "在线状态", "当前位置", "授权码", "授权状态", "授权码剩余时间","详情"
    });

    // 禁用排序
    ui->tableWidget_user->setSortingEnabled(false);

    // 添加新行
    for(struct st_user &userinfo:userVec)
    {
        int row = ui->tableWidget_user->rowCount();
        ui->tableWidget_user->insertRow(row);

        // 设置表格项
        QTableWidgetItem *items[10] = {
            new QTableWidgetItem(userinfo.username),
            new QTableWidgetItem(userinfo.pw),
            new QTableWidgetItem(userinfo.phonenum),
            new QTableWidgetItem(userinfo.company),
            new QTableWidgetItem(userinfo.email),
            new QTableWidgetItem(userinfo.status),
            new QTableWidgetItem(userinfo.position),
            new QTableWidgetItem(userinfo.authcode),
            new QTableWidgetItem(userinfo.authstatus),
            new QTableWidgetItem(userinfo.authcode_deadline)
        };
        // 设置单元格样式
        for (int i = 0; i < 10; ++i) {
            items[i]->setFlags(items[i]->flags() & ~Qt::ItemIsEditable);
            ui->tableWidget_user->setItem(row, i, items[i]);
        }
        QPushButton *button = new QPushButton("查看", ui->tableWidget_user);
        button->setMinimumSize(50, 20);
        button->setStyleSheet(bt_style);
        ui->tableWidget_user->setCellWidget(row, 10, button);
        connect(button,&QPushButton::clicked,this,[row,this]()
                {
                    for (int c = 0; c < ui->tableWidget_user->columnCount(); ++c) {
                        if (c == 10) continue; // 跳过当前列
                        QTableWidgetItem *item = ui->tableWidget_user->item(row, c);
                        if (item) {
                            // qDebug() << "第" << row << "行第" << c << "列数据:" << item->text();
                            if(c==0)
                                ui->namelabel->setText(item->text());
                            if(c==1)
                                ui->pwlabel->setText(item->text());
                            if(c==2)
                                continue;
                            if(c==3)
                                ui->companylabel->setText(item->text());
                            if(c==4)
                                ui->label_5->setText(item->text());
                            if(c==5)
                            {
                                ui->userstatelabel->setText(item->text());
                                if(item->text()=="ACTIVE")
                                {
                                    QPixmap pixmap2(":/logoimage/image/userstate1.png"); // 资源路径
                                    QPixmap scaledPixmap2 = pixmap2.scaled(
                                        ui->label_15->size(),       // 目标大小
                                        Qt::KeepAspectRatio,      // 保持纵横比
                                        Qt::SmoothTransformation  // 平滑缩放（高质量）
                                        );
                                    ui->label_15->setPixmap(scaledPixmap2);
                                }
                                else if(item->text()=="DEAD")
                                {
                                    QPixmap pixmap2(":/logoimage/image/userstate0.png"); // 资源路径
                                    QPixmap scaledPixmap2 = pixmap2.scaled(
                                        ui->label_15->size(),       // 目标大小
                                        Qt::KeepAspectRatio,      // 保持纵横比
                                        Qt::SmoothTransformation  // 平滑缩放（高质量）
                                        );
                                    ui->label_15->setPixmap(scaledPixmap2);
                                }
                            }
                            if(c==6)
                                ui->positionlabel->setText(item->text());
                            if(c==7)
                                ui->authcodelabel->setText(item->text());
                            if(c==8){

                            }
                            if(c==9){
                                ui->timelabel->setText(item->text());
                                if(CustomWidge::calculateDays(item->text()).contains("过期")) {
                                    QPixmap pixmap1(":/logoimage/image/userstate0.png");
                                    QPixmap scaledPixmap1 = pixmap1.scaled(
                                        ui->label_26->size(),
                                        Qt::KeepAspectRatio,
                                        Qt::SmoothTransformation
                                        );
                                    ui->label_26->setPixmap(scaledPixmap1);
                                } else {
                                    QPixmap pixmap1(":/logoimage/image/userstate1.png");
                                    QPixmap scaledPixmap1 = pixmap1.scaled(
                                        ui->label_26->size(),
                                        Qt::KeepAspectRatio,
                                        Qt::SmoothTransformation
                                        );
                                    ui->label_26->setPixmap(scaledPixmap1);
                                }
                            }

                        }
                    }
                });

    }
    // 启用排序
    ui->tableWidget_user->setSortingEnabled(true);
}

// 更新Point表中的数据
void MainWindow::addPoint() {

    ui->tableWidget_point->verticalHeader()->setVisible(false);

    ui->tableWidget_point->setHorizontalHeaderLabels({
        "编号", "经度", "纬度", "坐标系", "所属用户", "时间", "地点", "备注", "详情"
    });


    ui->tableWidget_point->setSortingEnabled(false);


    for(struct st_point &point:pointVec)
    {
        int row = ui->tableWidget_point->rowCount();
        ui->tableWidget_point->insertRow(row);

        // 设置表格项
        QTableWidgetItem *items[8] = {
            new QTableWidgetItem(QString::number(point.id)),
            new QTableWidgetItem(QString::number(point.lng)),
            new QTableWidgetItem(QString::number(point.lat)),
            new QTableWidgetItem(point.coordinateSystem),
            new QTableWidgetItem(point.username),
            new QTableWidgetItem(point.date),
            new QTableWidgetItem(point.location),
            new QTableWidgetItem(point.remark),

        };
        for (int i = 0; i < 8; ++i) {
            items[i]->setFlags(items[i]->flags() & ~Qt::ItemIsEditable);
            ui->tableWidget_point->setItem(row, i, items[i]);
        }
        QPushButton *button = new QPushButton("查看", ui->tableWidget_point);
        button->setMinimumSize(50, 20);
        button->setStyleSheet(bt_style);
        QString details =
            "id:"+QString::number(point.id)
            +"\n经度:"+QString::number(point.lng)
            +"\n纬度:"+QString::number(point.lat)
            +"\n海拔:"+QString::number(point.altitude)
            +"\n创建时间:"+point.date
            +"\n坐标系:"+point.coordinateSystem
            +"\n坐在地:"+point.location
            +"\n备注:"+point.remark;
        button->setToolTip(details);
        ui->tableWidget_point->setCellWidget(row, 8, button);

        connect(button,&QPushButton::clicked,this,[this,point](){
            qDebug()<<"查看按钮被点击";
            bridge->movetocentor(point.lng,point.lat);
        });
    }
    // 启用排序
    ui->tableWidget_point->setSortingEnabled(true);
}

// 更新Rect表中的数据
void MainWindow::addRect() {

    ui->tableWidget_rect->verticalHeader()->setVisible(false);

    ui->tableWidget_rect->setSortingEnabled(false);


    for(struct st_rect &rect:rectVec)
    {
        int row = ui->tableWidget_rect->rowCount();
        ui->tableWidget_rect->insertRow(row);

        // 设置表格项
        QTableWidgetItem *items[10] = {
            new QTableWidgetItem(QString::number(rect.id)),
            new QTableWidgetItem(QString::number(rect.swlng)),
            new QTableWidgetItem(QString::number(rect.swlat)),
            new QTableWidgetItem(QString::number(rect.nelng)),
            new QTableWidgetItem(QString::number(rect.nelat)),
            new QTableWidgetItem(rect.coordinateSystem),
            new QTableWidgetItem(rect.username),
            new QTableWidgetItem(rect.date),
            new QTableWidgetItem(rect.location),
            new QTableWidgetItem(rect.remark),

        };
        for (int i = 0; i < 10; ++i) {
            items[i]->setFlags(items[i]->flags() & ~Qt::ItemIsEditable);
            ui->tableWidget_rect->setItem(row, i, items[i]);
        }
        QPushButton *button = new QPushButton("查看", ui->tableWidget_rect);
        button->setMinimumSize(50, 20);
        button->setStyleSheet(bt_style);
        QString details =
            "id:"+QString::number(rect.id)
            +"\n西北点经纬度:"+QString::number(rect.swlng)+"、"+QString::number(rect.swlat)
            +"\n东南点经纬度:"+QString::number(rect.nelat)+"、"+QString::number(rect.nelat)
            +"\n海拔:"+QString::number(rect.altitude)
            +"\n创建时间:"+rect.date
            +"\n坐标系:"+rect.coordinateSystem
            +"\n备注:"+rect.remark;
        button->setToolTip(details);
        ui->tableWidget_rect->setCellWidget(row, 10, button);

        connect(button,&QPushButton::clicked,this,[this,rect](){
            qDebug()<<"查看按钮被点击";
            bridge->movetocentor((rect.swlng+rect.nelng)/2,(rect.swlat+rect.nelat)/2);
        });
    }
    // 启用排序
    ui->tableWidget_rect->setSortingEnabled(true);
}

// 障碍物信息集合按钮
void MainWindow::on_pushButton_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->page_3);
    setBtnStyle();
    setCurrBtnStyle(ui->pushButton);
}

// 用户信息集合按钮
void MainWindow::on_pushButton_2_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->page_2);
    setBtnStyle();
    setCurrBtnStyle(ui->pushButton_2);
}

// 设置按钮
void MainWindow::on_pushButton_3_clicked()
{
    setBtnStyle();
    setCurrBtnStyle(ui->pushButton_3);
    ui->stackedWidget->setCurrentWidget(ui->page_4);
}

// 授权码管理按钮
void MainWindow::on_pushButton_4_clicked()
{
    ui->stackedWidget->setCurrentWidget(ui->page);
    setBtnStyle();
    setCurrBtnStyle(ui->pushButton_4);
}

// 查询用户信息并展示在tablewidget中
void MainWindow::on_checkbtn_clicked()
{
    QString username = ui->checkline->text();
    if(username.isEmpty())
    {
        on_flashbtn_clicked();
        return;
    }
    ui->tableWidget_user->clear();
    ui->tableWidget_user->setRowCount(0);
    ui->tableWidget_user->setHorizontalHeaderLabels({
        "用户名", "密码", "手机号", "公司", "邮箱", "在线状态", "当前位置", "授权码", "授权状态", "授权码剩余时间","详情"
    });
    for(struct st_user userinfo:userVec)
    {
        if(userinfo.username.contains(username))
        {
            int row = ui->tableWidget_user->rowCount();
            ui->tableWidget_user->insertRow(row);
            // 设置表格项
            QTableWidgetItem *items[10] = {
                new QTableWidgetItem(userinfo.username),
                new QTableWidgetItem(userinfo.pw),
                new QTableWidgetItem(userinfo.phonenum),
                new QTableWidgetItem(userinfo.company),
                new QTableWidgetItem(userinfo.email),
                new QTableWidgetItem(userinfo.status),
                new QTableWidgetItem(userinfo.position),
                new QTableWidgetItem(userinfo.authcode),
                new QTableWidgetItem(userinfo.authstatus),
                new QTableWidgetItem(userinfo.authcode_deadline)
            };
            // 设置单元格样式
            for (int i = 0; i < 10; ++i) {
                items[i]->setFlags(items[i]->flags() & ~Qt::ItemIsEditable);
                ui->tableWidget_user->setItem(row, i, items[i]);
            }
            QPushButton *button = new QPushButton("查看", ui->tableWidget_user);
            button->setMinimumSize(50, 20);
            button->setStyleSheet(bt_style);
            ui->tableWidget_user->setCellWidget(row, 10, button);
            connect(button,&QPushButton::clicked,this,[row,this]()
                    {
                        for (int c = 0; c < ui->tableWidget_user->columnCount(); ++c) {
                            if (c == 9) continue; // 跳过当前列
                            QTableWidgetItem *item = ui->tableWidget_user->item(row, c);
                            if (item) {
                                // qDebug() << "第" << row << "行第" << c << "列数据:" << item->text();
                                if(c==0)
                                    ui->namelabel->setText(item->text());
                                if(c==1)
                                    ui->pwlabel->setText(item->text());
                                if(c==2)
                                    continue;
                                if(c==3)
                                    ui->companylabel->setText(item->text());
                                if(c==4)
                                    ui->emaillabel->setText(item->text());
                                if(c==5)
                                {
                                    ui->userstatelabel->setText(item->text());
                                    if(item->text()=="在线")
                                    {
                                        QPixmap pixmap2(":/logoimage/image/userstate1.png"); // 资源路径
                                        QPixmap scaledPixmap2 = pixmap2.scaled(
                                            ui->label_15->size(),       // 目标大小
                                            Qt::KeepAspectRatio,      // 保持纵横比
                                            Qt::SmoothTransformation  // 平滑缩放（高质量）
                                            );
                                        ui->label_15->setPixmap(scaledPixmap2);
                                    }
                                    else if(item->text()=="离线")
                                    {
                                        QPixmap pixmap2(":/logoimage/image/userstate0.png"); // 资源路径
                                        QPixmap scaledPixmap2 = pixmap2.scaled(
                                            ui->label_15->size(),       // 目标大小
                                            Qt::KeepAspectRatio,      // 保持纵横比
                                            Qt::SmoothTransformation  // 平滑缩放（高质量）
                                            );
                                        ui->label_15->setPixmap(scaledPixmap2);
                                    }
                                }
                                if(c==6)
                                    ui->positionlabel->setText(item->text());
                                if(c==7)
                                    ui->authcodelabel->setText(item->text());
                                if(c==8)
                                {
                                    ui->authstatelabel->setText(item->text());
                                    if(item->text()=="已激活")
                                    {
                                        QPixmap pixmap2(":/logoimage/image/userstate1.png"); // 资源路径
                                        QPixmap scaledPixmap2 = pixmap2.scaled(
                                            ui->label_26->size(),       // 目标大小
                                            Qt::KeepAspectRatio,      // 保持纵横比
                                            Qt::SmoothTransformation  // 平滑缩放（高质量）
                                            );
                                        ui->label_26->setPixmap(scaledPixmap2);
                                    }
                                    else if(item->text()=="已过期")
                                    {
                                        QPixmap pixmap2(":/logoimage/image/userstate0.png"); // 资源路径
                                        QPixmap scaledPixmap2 = pixmap2.scaled(
                                            ui->label_26->size(),       // 目标大小
                                            Qt::KeepAspectRatio,      // 保持纵横比
                                            Qt::SmoothTransformation  // 平滑缩放（高质量）
                                            );
                                        ui->label_26->setPixmap(scaledPixmap2);
                                    }
                                }
                                if(c==9)
                                    ui->timelabel->setText(item->text());
                            }
                        }
                    });
        }
    }
}

// 刷新按钮
void MainWindow::on_flashbtn_clicked()
{
    // ui->tableWidget_user->setRowCount(0);
    // ui->tableWidget_point->setRowCount(0);
    // ui->tableWidget_point->setRowCount(0);
    userVec.clear();
    pointVec.clear();
    rectVec.clear();
    ui->checkline->clear();
    ui->tableWidget_user->setRowCount(0);
    ui->tableWidget_point->setRowCount(0);
    ui->tableWidget_rect->setRowCount(0);

    emit e_getLatestData();
}

// 管理指定用户授权码
void MainWindow::on_checkauthbtn_clicked()
{
    // m_detailUser->show();
    // // 打开模态页面
    struct st_user user;
    for(auto u:userVec) {
        if(u.username==ui->namelabel->text()) {
            user = u;
            emit e_showUserInfo(user);
        }
    }

}

void MainWindow::initListWidget() {
    ui->listWidget_user->clear();
    int expireUserCount = 0;

    for(auto user:userVec) {
        QListWidgetItem* item =new QListWidgetItem();
        item->setSizeHint(QSize(100,200));
        CustomWidge* customWidget = new CustomWidge(user.username,user.authcode_deadline,"-1天");
        if(CustomWidge::calculateDays(user.authcode_deadline).contains("过期")) {
            expireUserCount++;
        }
        connect(customWidget,&CustomWidge::e_settingUser,this,[this,user](QString username,QString remaintime){
            currentUser = user;
            qDebug()<<"username="<<username;
            qDebug()<<"auth_code="<<user.authcode;
            ui->lineEdit_username_3->setText(user.username);
            ui->lineEdit_pw_4->setText(user.pw);
            ui->lineEdit_company_5->setText(user.company);
            ui->lineEdit_email_6->setText(user.email);
            ui->lineEdit_position_7->setText(user.position);
            ui->lineEdit_authcode->setText(user.authcode);
            ui->lineEdit_deadline_2->setText(user.authcode_deadline);
            ui->label_remaintime_17->setText(remaintime);
            ui->lineEdit_ph->setText(user.phonenum);
            ui->calendarWidget->setSelectedDate(QDate::fromString(user.authcode_deadline.left(10),"yyyy-MM-dd"));
            if(remaintime.contains("过期")) {
                QPixmap pixmap1(":/logoimage/image/userstate0.png");
                QPixmap scaledPixmap1 = pixmap1.scaled(
                    ui->label_auth_icon_18->size(),
                    Qt::KeepAspectRatio,
                    Qt::SmoothTransformation
                    );
                ui->label_auth_icon_18->setPixmap(scaledPixmap1);
                QString label = "font-size: 18px;"
                                "font-weight: 500;"
                                "color: #ff6557;";
                ui->label_remaintime_17->setStyleSheet(label);
            } else {
                QPixmap pixmap1(":/logoimage/image/userstate1.png");
                QPixmap scaledPixmap1 = pixmap1.scaled(
                    ui->label_auth_icon_18->size(),
                    Qt::KeepAspectRatio,
                    Qt::SmoothTransformation
                    );
                ui->label_auth_icon_18->setPixmap(scaledPixmap1);
                QString label = "font-size: 18px;"
                                "font-weight: 500;"
                                "color: #43ba3a;";
                ui->label_remaintime_17->setStyleSheet(label);
            }
            if(user.status == "ACTIVE") {
                QPixmap pixmap1(":/logoimage/image/userstate1.png");
                QPixmap scaledPixmap1 = pixmap1.scaled(
                    ui->label_status_icon_30->size(),
                    Qt::KeepAspectRatio,
                    Qt::SmoothTransformation
                    );
                ui->label_status_icon_30->setPixmap(scaledPixmap1);
            } else {
                QPixmap pixmap1(":/logoimage/image/userstate0.png");
                QPixmap scaledPixmap1 = pixmap1.scaled(
                    ui->label_status_icon_30->size(),
                    Qt::KeepAspectRatio,
                    Qt::SmoothTransformation
                    );
                ui->label_status_icon_30->setPixmap(scaledPixmap1);
            }
        });
        ui->listWidget_user->addItem(item);
        ui->listWidget_user->setItemWidget(item, customWidget);
    }
    ui->label_usernum_6->setText(QString("共") + QString::number(userVec.size()) + QString("个账户|已有") + QString::number(expireUserCount) + QString("个账户到期"));
}

void MainWindow::initUserInfo(st_user user) {
    currentUser = user;
    qDebug()<<"username="<<user.username;
    qDebug()<<"auth_code="<<user.authcode;
    ui->lineEdit_username_3->setText(user.username);
    ui->lineEdit_pw_4->setText(user.pw);
    ui->lineEdit_company_5->setText(user.company);
    ui->lineEdit_email_6->setText(user.email);
    ui->lineEdit_position_7->setText(user.position);
    ui->lineEdit_authcode->setText(user.authcode);
    ui->lineEdit_deadline_2->setText(user.authcode_deadline);
    QString remaintime = CustomWidge::calculateDays(user.authcode_deadline);
    ui->label_remaintime_17->setText(remaintime);
    ui->lineEdit_ph->setText(user.phonenum);
    ui->calendarWidget->setSelectedDate(QDate::fromString(user.authcode_deadline.left(10),"yyyy-MM-dd"));
    if(remaintime.contains("过期")) {
        QPixmap pixmap1(":/logoimage/image/userstate0.png");
        QPixmap scaledPixmap1 = pixmap1.scaled(
            ui->label_auth_icon_18->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            );
        ui->label_auth_icon_18->setPixmap(scaledPixmap1);
        QString label = "font-size: 18px;"
                        "font-weight: 500;"
                        "color: #ff6557;";
        ui->label_remaintime_17->setStyleSheet(label);
    } else {
        QPixmap pixmap1(":/logoimage/image/userstate1.png");
        QPixmap scaledPixmap1 = pixmap1.scaled(
            ui->label_auth_icon_18->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            );
        ui->label_auth_icon_18->setPixmap(scaledPixmap1);
        QString label = "font-size: 18px;"
                        "font-weight: 500;"
                        "color: #43ba3a;";
        ui->label_remaintime_17->setStyleSheet(label);
    }
    if(user.status == "ACTIVE") {
        QPixmap pixmap1(":/logoimage/image/userstate1.png");
        QPixmap scaledPixmap1 = pixmap1.scaled(
            ui->label_status_icon_30->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            );
        ui->label_status_icon_30->setPixmap(scaledPixmap1);
    } else {
        QPixmap pixmap1(":/logoimage/image/userstate0.png");
        QPixmap scaledPixmap1 = pixmap1.scaled(
            ui->label_status_icon_30->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            );
        ui->label_status_icon_30->setPixmap(scaledPixmap1);
    }

    on_pushButton_4_clicked();
}

// 还原之前的User信息
void MainWindow::on_pushButton_restore_9_clicked()
{
    ui->lineEdit_username_3->setText(currentUser.username);
    ui->lineEdit_pw_4->setText(currentUser.pw);
    ui->lineEdit_company_5->setText(currentUser.company);
    ui->lineEdit_email_6->setText(currentUser.email);
    ui->lineEdit_position_7->setText(currentUser.position);
    ui->lineEdit_authcode->setText(currentUser.authcode);
    ui->lineEdit_deadline_2->setText(currentUser.authcode_deadline);
    if(CustomWidge::calculateDays(currentUser.authcode_deadline).contains("过期")) {
        QPixmap pixmap1(":/logoimage/image/userstate0.png");
        QPixmap scaledPixmap1 = pixmap1.scaled(
            ui->label_auth_icon_18->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            );
        ui->label_auth_icon_18->setPixmap(scaledPixmap1);
        QString label = "font-size: 18px;"
                        "font-weight: 500;"
                        "color: #ff6557;";
        ui->label_remaintime_17->setStyleSheet(label);
    } else {
        QPixmap pixmap1(":/logoimage/image/userstate1.png");
        QPixmap scaledPixmap1 = pixmap1.scaled(
            ui->label_auth_icon_18->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            );
        ui->label_auth_icon_18->setPixmap(scaledPixmap1);
        QString label = "font-size: 18px;"
                        "font-weight: 500;"
                        "color: #43ba3a;";
        ui->label_remaintime_17->setStyleSheet(label);
    }
    ui->label_remaintime_17->setText(CustomWidge::calculateDays(currentUser.authcode_deadline));
    noticeWindow("还原成功~");
}

// 保存当前用户信息
void MainWindow::on_pushButton_save_clicked()
{
    // 查看该用户名是否存在
    for(auto u:userVec) {
        if(u.username == ui->lineEdit_username_3->text() &&
            ui->lineEdit_username_3->text()!=currentUser.username) {
            noticeWindow("该用户名已存在~");
            return;
        }
    }
    if(ui->lineEdit_username_3->text().isEmpty()||
        ui->lineEdit_pw_4->text().isEmpty()||
        ui->lineEdit_ph->text().isEmpty()||
        ui->lineEdit_email_6->text().isEmpty()||
        ui->lineEdit_position_7->text().isEmpty()||
        ui->lineEdit_position_7->text().isEmpty()||
        ui->lineEdit_authcode->text().isEmpty()||
        ui->lineEdit_deadline_2->text().isEmpty()) {
        noticeWindow("请填写完整信息，输入框不可为空~");
        return;
    }

    if(!checkDateTimeFormat(ui->lineEdit_deadline_2->text())) {
        noticeWindow("到期时间格式有误！请调整格式为:yyyy-mm-dd hh:mm:ss");
        return;
    }

    QMessageBox msgBox;
    msgBox.setText("\n\t确定要修改用户名为：" + currentUser.username + " 的个人信息吗?\t");
    msgBox.setWindowTitle("修改用户信息");
    msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::Cancel);
    msgBox.setDefaultButton(QMessageBox::Cancel);
    msgBox.setStyleSheet(messagebox_style);

    int ret = msgBox.exec();

    if(ret == QMessageBox::Yes)
    {
        // nothing
    }
    else if(ret == QMessageBox::Cancel)
    {
        return;
    }

    st_user newUser;
    newUser.username = ui->lineEdit_username_3->text();
    newUser.pw = ui->lineEdit_pw_4->text();
    newUser.phonenum = ui->lineEdit_ph->text();
    newUser.company = ui->lineEdit_company_5->text();
    newUser.email = ui->lineEdit_email_6->text();
    newUser.position = ui->lineEdit_position_7->text();
    newUser.authcode = ui->lineEdit_authcode->text();
    newUser.authcode_deadline = ui->lineEdit_deadline_2->text();

    emit e_alterUserInfo(currentUser, newUser);

    ui->label_remaintime_17->setText(CustomWidge::calculateDays(newUser.authcode_deadline));

}

// 删除指定用户
void MainWindow::on_pushButton_deleteUseer_5_clicked()
{
    if(ui->lineEdit_username_3->text().isEmpty()||
        ui->lineEdit_pw_4->text().isEmpty()||
        ui->lineEdit_ph->text().isEmpty()||
        ui->lineEdit_email_6->text().isEmpty()||
        ui->lineEdit_position_7->text().isEmpty()||
        ui->lineEdit_position_7->text().isEmpty()||
        ui->lineEdit_authcode->text().isEmpty()||
        ui->lineEdit_deadline_2->text().isEmpty()) {
        noticeWindow("请选择要删除的用户~");
        return;
    }

    QMessageBox msgBox;
    msgBox.setText("\n\t确定要删除用户名为：" + currentUser.username + " 的用户吗?\t\n\n\t同时也会删除该用户建立的所有数据\t");
    msgBox.setWindowTitle("删除用户");
    msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::Cancel);
    msgBox.setDefaultButton(QMessageBox::Cancel);

    msgBox.setStyleSheet(messagebox_style);

    int ret = msgBox.exec();
    if(ret == QMessageBox::Yes)
    {
        emit e_deleteUser(currentUser);
    }
    else if(ret == QMessageBox::Cancel)
    {
        // nothing
    }
}

// 信息提示窗口
void MainWindow::noticeWindow(QString message)
{
    QLabel *toast = new QLabel(this);
    toast->setText(message);
    toast->setStyleSheet(
        "QLabel {"
        "    background-color: rgba(0, 0, 0, 180);"
        "    color: white;"
        "    padding: 8px 16px;"
        "    border-radius: 4px;"
        "    font-size: 14px;"
        "}"
        );
    toast->setAlignment(Qt::AlignCenter);
    toast->adjustSize();

    // 居中显示
    int x = (this->width() - toast->width()) / 2;
    int y = this->height() / 3;
    toast->move(x, y);

    toast->show();

    // 淡入淡出动画
    QPropertyAnimation *animation = new QPropertyAnimation(toast, "windowOpacity");
    animation->setDuration(500);
    animation->setStartValue(0);
    animation->setEndValue(1);
    animation->start();

    // 定时关闭
    QTimer::singleShot(2000, [toast, animation]() {
        QPropertyAnimation *fadeOut = new QPropertyAnimation(toast, "windowOpacity");
        fadeOut->setDuration(500);
        fadeOut->setStartValue(1);
        fadeOut->setEndValue(0);
        fadeOut->start();

        QObject::connect(fadeOut, &QPropertyAnimation::finished, [toast, animation]() {
            toast->deleteLater();
            animation->deleteLater();
        });
    });
}

// 状态栏初始化
void MainWindow::initstatusBar() {
    // 添加状态信息
    QString label = "font-size: 18px;"
                    "font-weight: 500;"
                    "text-align: center;"
                    "color: #666666;";
    QString Username = "当前用户：" + m_network.get()->Username();
    userLabel->setText(Username);
    userLabel->setStyleSheet(label);
    companyLabel->setStyleSheet(label);
    supportLabel->setStyleSheet(label);
    startupLabel->setStyleSheet(label);
    systemTimeLabel->setStyleSheet(label);

    // 将标签添加到状态栏
    ui->statusBar->addWidget(userLabel);
    ui->statusBar->addWidget(companyLabel); // 占据两个单元格
    ui->statusBar->addWidget(supportLabel);
    ui->statusBar->addWidget(startupLabel);
    ui->statusBar->addWidget(systemTimeLabel);
}

