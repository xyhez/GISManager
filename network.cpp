#include "network.h"

Network::Network()
{

}
Network::~Network()
{
    if(m_socket != nullptr) {
        delete m_socket;
    }
    // if(m_reconnectTimer != nullptr) {
    //     delete m_reconnectTimer;
    // }
    // if(keepLiverTimer != nullptr) {
    //     delete keepLiverTimer;
    // }
}

void Network::start() {
    m_socket = new QTcpSocket(this);
    m_reconnectTimer = new QTimer(this);
    keepLiverTimer = new QTimer(this);

    // 构造函数
    m_reconnectTimer->setInterval(RECONNECT_MS);
    m_reconnectTimer->setSingleShot(false);
    keepLiverTimer->setInterval(KEEPLIVE_MS);

    createConnect();

    connectToNet("8.141.113.19", 5533);
}


void Network::doReconnect()
{
    if (m_userClosed) return;
    if (m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->close();
    connectToNet("8.141.113.19", 5533);
}

// 返回实例对象
std::shared_ptr<Network> Network::createInstance()
{
    return std::make_shared<Network>();
}


void Network::createConnect()
{
    connect(m_socket, &QTcpSocket::connected, this, [this](){
        qDebug() << "已连接服务器";
        emit net_connect();
        m_reconnectTimer->stop();
        keepLiverTimer->start();
    });
    connect(m_socket, &QTcpSocket::disconnected, this, [this](){
        qDebug() << "服务器连接断开";
        emit net_disconnect();
        if (!m_userClosed){
            m_reconnectTimer->start();
            keepLiverTimer->stop();
        }
    });

    connect(m_reconnectTimer, &QTimer::timeout,
            this, &Network::doReconnect);

    connect(keepLiverTimer,&QTimer::timeout,
            this,&Network::keepaLive);

    // 检测服务器是否回复了数据
    connect(m_socket, &QTcpSocket::readyRead, this, [this]()
            {
                /* 1. 追加到缓存 */
                m_recvBuf.append(m_socket->readAll());

                /* 2. 按 '\n' 切包 */
                int idx;
                while ((idx = m_recvBuf.indexOf('\n')) != -1)
                {
                    QByteArray one = m_recvBuf.left(idx);
                    m_recvBuf.remove(0, idx + 1);   // 从缓存摘掉已处理数据

                    if (one.isEmpty()) continue;    // 跳过空行

                    qDebug() << "ReadData:" << one;
                    parseMessage(one);              // 逐条解析
                }
            });
}

// 连接服务器
void Network::connectToNet(QString ip,uint port)
{
    m_socket->connectToHost(QHostAddress(ip),port);
}
// 长连接
void Network::keepaLive() {
    QJsonObject json;
    json["type"] = "keepalive";
    sendJsonMessage(json);
}

// 解析报文
void Network::parseMessage(QString jsonString)
{
    QJsonDocument doc = QJsonDocument::fromJson(jsonString.toUtf8());
    if (doc.isNull()) {
        qWarning() << "parseMessage: not valid JSON";
        return;
    }

    QJsonObject jsonObj = doc.object();
    QString type = jsonObj.value("type").toString();   // 约定字段
    if (type.isEmpty()) {
        qWarning() << "parseMessage: missing 'type' field";
        return;
    }

    auto it = m_strategies.find(type);
    if (it != m_strategies.end()) {
        it->second(jsonObj);          // 执行对应策略
    } else {
        qWarning() << "parseMessage: unknown type" << type;
    }
}

// 发送Json数据
void Network::sendJsonMessage(const QJsonObject &json)
{
    QJsonDocument doc(json);
    QByteArray json_array = doc.toJson(QJsonDocument::Compact);
    json_array.append('\n');    // 添加分隔符
    m_socket->write(json_array);
}

// 登录结果
void Network::handle_LoginResult(const QJsonObject &jsonObj)
{
    if(jsonObj["type"] == "LoginResult") {
        if (jsonObj["CheckResult"] == 0) {
            getUserInfo(jsonObj["username"].toString(),
                        jsonObj["pw"].toString(),
                        jsonObj["phnum"].toString(),
                        jsonObj["company"].toString(),
                        jsonObj["email"].toString(),
                        jsonObj["authcode"].toString(),
                        jsonObj["authcode_deadline"].toString());
            emit LoginResult(CheckResult::OK);
            getHistoryData();
        } else if(jsonObj["CheckResult"] == 1) {
            emit LoginResult(CheckResult::USERNAME_ERROR);
        } else if(jsonObj["CheckResult"] == 2) {
            emit LoginResult(CheckResult::PASSWD_ERROR);
        } else if(jsonObj["CheckResult"] == 3){
            emit LoginResult(CheckResult::USER_LANDED);  // 用户已经登录
        } if (jsonObj["CheckResult"] == 4) {
            emit LoginResult(CheckResult::AUTHCODE_ERROR);
        } else if (jsonObj["CheckResult"] == 5) {
            emit LoginResult(CheckResult::AUTHCODE_TIMEOUT);
        } else if (jsonObj["CheckResult"] == 6) {
            emit LoginResult(CheckResult::AUTHCODE_PASSWD_ERROR);
        } else if (jsonObj["CheckResult"] == 7) {
            emit LoginResult(CheckResult::NOTHING);
        } else if (jsonObj["CheckResult"] == 6) {
            emit LoginResult(CheckResult::LOGIN_ERROR);
        }
    }
}
// 处理注册结果
void Network::handle_RegisterResult(const QJsonObject &jsonObj) {
    if(jsonObj["type"] == "RegisterResult") {
        if (jsonObj["RegisterResult"] == 0) {
            emit e_RegisterResult(RegisterResult::OK);
        } else if(jsonObj["RegisterResult"] == 1) {
            emit e_RegisterResult(RegisterResult::USERNAME_EXISTED);
        } else if(jsonObj["RegisterResult"] == 2) {
            emit e_RegisterResult(RegisterResult::REGISTER_ERROR);
        }
    }
}

// 处理Point上传结果
void Network::handle_addPointResult(const QJsonObject &jsonObj) {
    if(jsonObj["type"] == "addPointResult") {
        if(jsonObj["addPointResult"] == 0) {
            st_point point;
            point.id = jsonObj["id"].toString().toInt();
            point.lng = jsonObj["lon"].toDouble();
            point.lat = jsonObj["lat"].toDouble();
            point.remark = jsonObj["remark"].toString();
            // 发送信号交给客户端回显和网页绘制
            emit e_uploadPointSucc(point);
            qDebug()<<"上传点数据成功";

        }else {
            qDebug()<<"上传点数据失败";
        }
    }
}

// 处理Rect上传结果
void Network::handle_addRectResult(const QJsonObject &jsonObj) {
    if(jsonObj["type"] == "addRectResult") {
        if(jsonObj["addRectResult"] == 0) {
            st_rect rect;
            rect.id = jsonObj["id"].toString().toInt();
            rect.swlng = jsonObj["swlon"].toDouble();
            rect.swlat = jsonObj["swlat"].toDouble();
            rect.nelng = jsonObj["nelon"].toDouble();
            rect.nelat = jsonObj["nelat"].toDouble();
            rect.remark = jsonObj["remark"].toString();
            emit e_uploadRectSucc(rect);
            qDebug()<<"上传矩形成功";
        } else {
            qDebug()<<"上传矩形失败";
        }
    }
}

// 处理Point删除结果
void Network::handle_removePointResult(const QJsonObject &jsonObj) {
    if(jsonObj["type"] == "removePointResult") {
        if(jsonObj["removePointResult"] == 0) {
            st_point point;
            point.id = jsonObj["id"].toString().toInt();
            emit e_removePointSucc(point);
            qDebug()<<"删除点数据成功";
        }else {
            qDebug()<<"删除点数据失败";
        }
    }
}

// 处理Rect删除结果
void Network::handle_removeRectResult(const QJsonObject &jsonObj) {
    if(jsonObj["type"] == "removeRectResult") {
        if(jsonObj["removeRectResult"] == 0) {
            st_rect rect;
            rect.id = jsonObj["id"].toString().toInt();
            emit e_removeRectSucc(rect);
            qDebug()<<"删除矩形成功";
        } else {
            qDebug()<<"删除矩形失败";
        }
    }
}


// 接收历史数据
void Network::handle_getHistoryData(const QJsonObject &jsonObj)
{
    if (jsonObj["historyData"].toInt() != 0) {
        qDebug() << "获取历史数据失败";
        return;
    }
    qDebug() << "获取历史数据成功";
    emit e_clearAll();

    /* 1. 解析 User 数组（新增）------------------------------------------ */
    QJsonArray users = jsonObj["users"].toArray();
    struct st_user u;
    for (const QJsonValue &v : users) {
        QJsonObject o = v.toObject();
        u.username          = o["username"].toString();
        u.pw                = o["password"].toString();
        u.phonenum          = o["phone"].toString();
        u.company           = o["company"].toString();
        u.email             = o["email"].toString();
        u.status            = o["status"].toString();
        u.position          = o["current_location"].toString();
        u.authcode          = o["authcode"].toString();
        u.authstatus        = o["grantstatus"].toString();
        u.authcode_deadline = o["authcode_deadline"].toString();
        emit e_uploadUserSucc(u);
    }

    QJsonArray pts = jsonObj["points"].toArray();
    st_point p;
    for (const QJsonValue &v : pts) {
        QJsonObject o = v.toObject();
        p.id     = o["id"].toString().toInt();
        p.lng    = o["lon"].toString().toDouble();
        p.lat    = o["lat"].toString().toDouble();
        p.remark = o["remark"].toString();
        p.username = o["username"].toString();
        p.coordinateSystem = o["coordinateSystem"].toString();
        p.date = o["date"].toString();
        p.location = o["location"].toString();
        emit e_uploadPointSucc(p);
    }

    QJsonArray rects = jsonObj["rects"].toArray();
    st_rect r;
    for (const QJsonValue &v : rects) {
        QJsonObject o = v.toObject();

        r.id    = o["id"].toString().toInt();
        r.swlng = o["swlon"].toString().toDouble();
        r.swlat = o["swlat"].toString().toDouble();
        r.nelng = o["nelon"].toString().toDouble();
        r.nelat = o["nelat"].toString().toDouble();
        r.remark= o["remark"].toString();
        r.username = o["username"].toString();
        r.coordinateSystem = o["coordinateSystem"].toString();
        r.date = o["date"].toString();
        r.location = o["location"].toString();
        emit e_uploadRectSucc(r);           // 逐条发，保持原逻辑
    }

    emit refreshList();  // 更新三表
}

// 强制退出
void Network::handle_pleaseExit(const QJsonObject &jsonObj) {
    emit e_forceClose();
}

// 处理回复的心跳包
void Network::handle_keepalive(const QJsonObject &) {
    qDebug()<<"已收到回复的心跳包";
}

// 处理修改用户信息结果
void Network::handle_alterUserInfo(const QJsonObject &jsonObj) {
    if(jsonObj["type"] == "alterUserInfoResult") {
        if(jsonObj["alterUserInfoResult"] == 0) {
            qDebug()<<"修改用户信息成功";
            emit e_alterUserInfoResult(AddDataResult::OK);
        } else {
            qDebug()<<"修改用户信息失败";
            emit e_alterUserInfoResult(AddDataResult::ERROR);
        }
    }
}

// 接收删除指定用户的结果
void Network::handle_deleteUser(const QJsonObject &jsonObj) {
    if(jsonObj["type"] == "deleteUserResult") {
        if(jsonObj["deleteUserResult"] == 0) {
            qDebug()<<"修改用户信息成功";
            emit e_deleteUserResult(AddDataResult::OK);
        } else {
            qDebug()<<"修改用户信息失败";
            emit e_deleteUserResult(AddDataResult::ERROR);
        }
    }
}

// 发送校验登录
void Network::checkLogin(QString username,QString pw,QString authcode, QString compulsory)
{
    // 向服务器发起校验登录请求
    QJsonObject json;
    json["type"] = "checkLogin";
    json["username"] = username;
    json["pw"] = pw;
    json["authcode"] = authcode;
    json["compulsory"] = compulsory;    // 是否强制登录
    sendJsonMessage(json);
}

// 发送校验注册
void Network::checkRegister(QString username,QString pw,QString phnum,QString company,QString email)
{
    // 向服务器发起检验请求
    QJsonObject json;
    json["type"] = "checkRegister";
    json["username"] = username;
    json["pw"] = pw;
    json["phnum"] = phnum;
    json["company"] = company;
    json["email"] = email;
    sendJsonMessage(json);
}

// 发送获取历史数据请求
void Network::getHistoryData()
{
    QJsonObject json;
    json["type"] = "HistoryData";
    sendJsonMessage(json);
}

// 拉取最新数据
void Network::getLatestData() {
    QJsonObject json;
    json["type"] = "LatestData";
    sendJsonMessage(json);
}

// 向服务器上传Point数据
void Network::uploadPointData(st_point point) {
    QJsonObject json;
    json["type"] = "addPoint";
    json["username"] = point.username;
    json["lon"] = point.lng;
    json["lat"] = point.lat;
    json["remark"] = point.remark;
    sendJsonMessage(json);
}

// 向服务器上传Rect数据
void Network::uploadRectData(st_rect rect) {
    QJsonObject json;
    json["type"] = "addRect";
    json["username"] = rect.username;
    json["swlon"] = rect.swlng;
    json["swlat"] = rect.swlat;
    json["nelon"] = rect.nelng;
    json["nelat"] = rect.nelat;
    json["remark"] = rect.remark;
    sendJsonMessage(json);
}

// 向服务器发送要删除的Point数据
void Network::removePointData(st_point point) {
    QJsonObject json;
    json["type"] = "removePoint";
    json["username"] = point.username;
    json["id"] = point.id;
    json["lon"] = point.lng;
    json["lat"] = point.lat;
    json["remark"] = point.remark;
    sendJsonMessage(json);
}

// 向服务器发送要删除的Rect数据
void Network::removeRectData(st_rect rect) {
    QJsonObject json;
    json["type"] = "removeRect";
    json["username"] = rect.username;
    json["id"] = rect.id;
    json["swlon"] = rect.swlng;
    json["swlat"] = rect.swlat;
    json["nelon"] = rect.nelng;
    json["nelat"] = rect.nelat;
    json["remark"] = rect.remark;
    sendJsonMessage(json);
}

//修改用户信息
void Network::alterUserInfo(st_user oldUser, st_user newUser) {
    QJsonObject json;
    json["type"] = "alterUserInfo";
    json["_username"] = oldUser.username;
    json["_pw"] = oldUser.pw;
    json["_ph"] = oldUser.phonenum;
    json["_company"] = oldUser.company;
    json["_email"] = oldUser.email;
    json["_position"] = oldUser.position;
    json["_authcode"] = oldUser.authcode;
    json["_authcode_deadline"] = oldUser.authcode_deadline;

    json["username_"] = newUser.username;
    json["pw_"] = newUser.pw;
    json["ph_"] = newUser.phonenum;
    json["company_"] = newUser.company;
    json["email_"] = newUser.email;
    json["position_"] = newUser.position;
    json["authcode_"] = newUser.authcode;
    json["authcode_deadline_"] = newUser.authcode_deadline;

    sendJsonMessage(json);
}

// 删除指定用户
void Network::deleteUser(st_user user) {
    QJsonObject json;
    json["type"] = "deleteUser";
    json["username"] = user.username;
    sendJsonMessage(json);
}


// 获取用户名
QString Network::Username() {
    return m_username;
}

// 获取密码
QString Network::Pw() {
    return m_pw;
}

// 获取手机号
QString Network::Phonenum() {
    return m_phonenum;
}

// 获取公司
QString Network::Company() {
    return m_company;
}

// 获取email
QString Network::Email() {
    return m_email;
}

// 获取授权码
QString Network::Authcode() {
    return m_authcode;
}

// 获取授权码到期时间
QString Network::Authcode_deadline() {
    return m_authcode_deadline;
}

// 用户信息初始化
void Network::getUserInfo(QString username,QString pw, QString phnum, QString company, QString email, QString authcode,QString authcode_deadlint) {
    m_username = username;
    qDebug()<<"m_username="<<username;
    m_pw = pw;
    m_phonenum = phnum;
    m_company = company;
    m_email = email;
    m_authcode = authcode;
    m_authcode_deadline = authcode_deadlint;


}


// 修改用户信息
void Network::updataUserData(QString newusername,QString newpw,QString newphonenum,QString newcompany,QString newemail) {
    // 准备报文
    QJsonObject json;
    json["type"] = "updataUserData";
    json["oldusername"] = Username();
    json["newusername"] = newusername;
    json["newpw"] = newpw;
    json["newphonenum"] = newphonenum;
    json["newcompany"] = newcompany;
    json["newemail"] = newemail;
    sendJsonMessage(json);
}









