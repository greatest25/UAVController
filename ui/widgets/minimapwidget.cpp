#include "minimapwidget.h"
#include <QMouseEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QtMath>
#include <QDebug>

/*
小地图组件
主要功能：
展示无人机和障碍物
提供鼠标点击事件
提供缩放功能
提供中心点设置功能
提供障碍物添加功能
提供障碍物清除功能
提供障碍物清除功能
成员变量
m_selectedDrone:选中无人机
m_zoomLevel:缩放级别
m_droneSize:无人机大小
m_gridSpacing:网格间距
m_margin:边距
*/
MinimapWidget::MinimapWidget(QWidget *parent)
    : QWidget(parent)
    , m_selectedDrone("B1")
    , m_zoomLevel(1.0)
    , m_droneSize(4)
    , m_gridSpacing(50)
    , m_margin(10)
{
    setMinimumSize(120, 120);
    
    // 设置默认地图范围为1280*800像素
    m_mapBounds = QRect(0, 0, 1280, 800);
    
    // 颜色主题
    m_backgroundColor = QColor(30, 34, 42);//背景色，深灰色
    m_gridColor = QColor(60, 64, 72);//网格线颜色，深灰色
    m_borderColor = QColor(70, 130, 180);//边框颜色，蓝色
    m_blueTeamColor = QColor(0, 191, 255);//蓝队颜色，蓝色
    m_redTeamColor = QColor(255, 0, 0);//红队颜色，红色
    m_selectedColor = QColor(255,165,102);//选中无人机颜色，橙色
    m_offlineColor = QColor(128, 128, 128);//离线无人机颜色，灰色
    
    // 障碍物颜色
    m_mountainColor = QColor(39, 255, 96);  // 绿色
    m_radarColor = QColor(255, 89, 252);    // 紫色
    m_cloudColor = QColor(255, 255, 15);    // 黄色
    
    // 字体
    m_labelFont = QFont("Arial", 8);
    m_centerOffset = QPointF(0, 0);
}

/*
@brief 更新无人机信息
@param droneId 无人机ID
@param pos 无人机位置
@param team 无人机队伍
@param hp 无人机血量
@param online 无人机是否在线
@param heading 无人机方向
*/
void MinimapWidget::updateDroneInfo(const QString &droneId, const QPoint &pos, const QString &team, int hp, bool online, double heading)
{
    DroneInfo info;
    info.position = pos;
    info.team = team;
    info.hp = hp;
    info.online = online;
    info.heading = heading;
    info.id = droneId;
    
    m_drones[droneId] = info;
    update();
}

//设置地图边界
void MinimapWidget::setMapBounds(const QRect &bounds)
{
    m_mapBounds = bounds;
    update();
}

//设置选中无人机
void MinimapWidget::setSelectedDrone(const QString &droneId)
{
    m_selectedDrone = droneId;
    update();
}

//清除所有无人机和障碍物
void MinimapWidget::clearAll()
{
    m_drones.clear();
    m_obstacles.clear();
    update();
}

//设置缩放级别
void MinimapWidget::setZoomLevel(double zoom)
{
    // 调整缩放范围，适应1280*800的地图
    m_zoomLevel = qBound(0.3, zoom, 2.0);
    update();
}

//设置中心点
void MinimapWidget::setCenter(const QPointF &center)
{
    m_centerOffset = center;
    update();
}

//绘制事件
void MinimapWidget::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    drawBackground(painter);
    drawGrid(painter);
    drawObstacles(painter);
    drawDrones(painter);    
}

//鼠标按下事件
void MinimapWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        QString droneId = getDroneAtPosition(event->pos());
        if (!droneId.isEmpty()) {
            emit droneClicked(droneId);
        }
    }
}

//重置事件
void MinimapWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    update();
}

//绘制背景
void MinimapWidget::drawBackground(QPainter &painter)
{
    // 绘制背景
    painter.fillRect(rect(), m_backgroundColor);
    
    // 绘制边框
    painter.setPen(QPen(m_borderColor, 2));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 8, 8);
}

//绘制网格
void MinimapWidget::drawGrid(QPainter &painter)
{
    painter.setPen(QPen(m_gridColor, 1));
    
    QRect mapRect = rect().adjusted(m_margin, m_margin, -m_margin, -m_margin);
    
    // 绘制网格线
    int gridStep = m_gridSpacing * m_zoomLevel;
    if (gridStep < 10) gridStep = 10;
    
    // 垂直线
    for (int x = mapRect.left(); x <= mapRect.right(); x += gridStep) {
        painter.drawLine(x, mapRect.top(), x, mapRect.bottom());
    }
    
    // 水平线
    for (int y = mapRect.top(); y <= mapRect.bottom(); y += gridStep) {
        painter.drawLine(mapRect.left(), y, mapRect.right(), y);
    }
    
    // 绘制中心十字线
    painter.setPen(QPen(m_borderColor, 2));
    QPoint center = mapRect.center();
    painter.drawLine(center.x(), mapRect.top(), center.x(), mapRect.bottom());
    painter.drawLine(mapRect.left(), center.y(), mapRect.right(), center.y());
}

//绘制无人机
void MinimapWidget::drawDrones(QPainter &painter)
{
    QRect mapRect = rect().adjusted(m_margin, m_margin, -m_margin, -m_margin);
    
    for (auto it = m_drones.begin(); it != m_drones.end(); ++it) {
        const DroneInfo &drone = it.value();
        
        // 转换世界坐标到窗口坐标
        QPoint widgetPos = mapToWidget(drone.position);
        
        //// 添加调试输出
        // if (drone.id == m_selectedDrone) {
        //     qDebug() << "[Minimap] Selected Drone" << drone.id << "World Pos:" << drone.position << "Widget Pos:" << widgetPos;
        // }
        
        // // 调试血量为0的无人机
        // if (drone.hp <= 0) {
        //     qDebug() << "[Minimap] Dead Drone" << drone.id << "HP:" << drone.hp << "Color: White";
        // }

        // 检查是否在可见区域内
        if (!mapRect.contains(widgetPos)) continue;
        
        // 选择颜色，根据无人机状态选择颜色
        // 选中无人机颜色，橙色
        // 血量为0且在线：白色（被击毁）
        // 血量为0且离线：灰色（敌机未知）
        // 离线无人机颜色，灰色
        // 蓝队无人机颜色，蓝色
        // 红队无人机颜色，红色
        QColor droneColor;
        if (drone.id == m_selectedDrone) {
            droneColor = m_selectedColor;
        } else if (drone.hp <= 0) {
            if (drone.online) {
                // 血量为0且在线：白色（被击毁）
                droneColor = Qt::white;
            } else {
                // 血量为0且离线：灰色（敌机未知）
                droneColor = m_offlineColor;
            }
        } else if (!drone.online) {
            droneColor = m_offlineColor;
        } else if (drone.team == "B") {
            droneColor = m_blueTeamColor;
        } else {
            droneColor = m_redTeamColor;
        }
        
        // 绘制无人机
        painter.setPen(QPen(droneColor, 2));
        painter.setBrush(QBrush(droneColor));
        
        int size = m_droneSize * m_zoomLevel;
        if (size < 4) size = 4;
        
        // 绘制圆形
        painter.drawEllipse(widgetPos, size, size);
        
        // 绘制方向指示器
        if (drone.online && drone.heading != 0.0) {
            painter.setPen(QPen(Qt::white, 1));
            double angle = drone.heading * M_PI / 180.0;
            QPoint direction(
                widgetPos.x() + size * cos(angle),
                widgetPos.y() - size * sin(angle)
            );
            painter.drawLine(widgetPos, direction);
        }
        
        // 绘制ID标签
        painter.setFont(m_labelFont);
        painter.setPen(Qt::white);
        QRect labelRect(widgetPos.x() - 15, widgetPos.y() + size + 2, 30, 12);
        painter.drawText(labelRect, Qt::AlignCenter, drone.id);
    }
}

/*
@brief 将世界坐标转换为窗口坐标
@param worldPos 世界坐标
@note 将世界坐标转换为窗口坐标，世界坐标为无人机坐标，窗口坐标为无人机在窗口中的位置
*/
QPoint MinimapWidget::mapToWidget(const QPoint &worldPos) const
{
    // 计算地图矩形区域
    QRectF mapRect = rect().adjusted(m_margin, m_margin, -m_margin, -m_margin);
    
    // 计算缩放比例
    double scaleX = mapRect.width() / m_mapBounds.width();
    double scaleY = mapRect.height() / m_mapBounds.height();
    
    // 计算中心点
    QPointF widgetCenter = mapRect.center();
    
    // 1. 将世界坐标转换为无缩放的窗口坐标
    double initialX = mapRect.left() + worldPos.x() * scaleX;
    double initialY = mapRect.top() + worldPos.y() * scaleY;
    
    // 2. 计算该点相对于窗口中心点的偏移
    double offsetX = initialX - widgetCenter.x();
    double offsetY = initialY - widgetCenter.y();
    
    // 3. 应用缩放
    offsetX *= m_zoomLevel;
    offsetY *= m_zoomLevel;
    
    // 4. 将缩放后的偏移量加回到中心点，得到最终坐标
    return QPoint(qRound(widgetCenter.x() + offsetX), qRound(widgetCenter.y() + offsetY));
}

/*
@brief 将窗口坐标转换为世界坐标
@param widgetPos 窗口坐标
@note 将窗口坐标转换为世界坐标，窗口坐标为无人机在窗口中的位置，世界坐标为无人机坐标
*/
QPoint MinimapWidget::widgetToMap(const QPoint &widgetPos) const
{
    QRectF mapRect = rect().adjusted(m_margin, m_margin, -m_margin, -m_margin);

    // 计算缩放比例
    double scaleX = mapRect.width() / m_mapBounds.width();
    double scaleY = mapRect.height() / m_mapBounds.height();

    // 计算中心点
    QPointF widgetCenter = mapRect.center();

    // 1. 计算窗口坐标相对于中心点的偏移
    double offsetX = widgetPos.x() - widgetCenter.x();
    double offsetY = widgetPos.y() - widgetCenter.y();

    // 2. 应用逆缩放
    offsetX /= m_zoomLevel;
    offsetY /= m_zoomLevel;

    // 3. 将缩放后的偏移加回中心点，得到无缩放的窗口坐标
    double initialX = widgetCenter.x() + offsetX;
    double initialY = widgetCenter.y() + offsetY;

    // 4. 将无缩放的窗口坐标转换回世界坐标
    int worldX = qRound((initialX - mapRect.left()) / scaleX);
    int worldY = qRound((initialY - mapRect.top()) / scaleY);

    return QPoint(worldX, worldY);
}

/*
@brief 获取点击的无人机
@param widgetPos 窗口坐标
@note 获取点击的无人机
*/
QString MinimapWidget::getDroneAtPosition(const QPoint &widgetPos) const
{
    // 计算点击范围
    int clickRadius = m_droneSize * m_zoomLevel + 5;
    if (clickRadius < 8) clickRadius = 8;
    
    // 遍历所有无人机，检查是否在点击范围内
    for (auto it = m_drones.begin(); it != m_drones.end(); ++it) {
        const DroneInfo &drone = it.value();
        QPoint dronePos = mapToWidget(drone.position);
        // 检查是否在点击范围内
        if ((widgetPos - dronePos).manhattanLength() <= clickRadius) {
            return drone.id;
        }
    }
    
    return QString();
}

/*
@brief 添加障碍物
@param id 障碍物ID
@param x 障碍物x坐标
@param y 障碍物y坐标
@param radius 障碍物半径
@param type 障碍物类型
@note 添加障碍物，障碍物类型为山体、雷达、雷云
*/
void MinimapWidget::addObstacle(const QString &id, double x, double y, double radius, ObstacleType type)
{
    // 检查是否已存在相同ID的障碍物
    auto it = m_obstacles.find(id);
    if (it != m_obstacles.end()) {
        // 如果障碍物已存在，检查位置是否发生变化
        const ObstacleInfo &existing = it.value();
        if (existing.x == x && existing.y == y && existing.radius == radius) {
            // 位置和大小没有变化，只更新时间戳（对于动态障碍物）
            if (isDynamicObstacle(type)) {
                it.value().timestamp = QDateTime::currentDateTime();
            }
            return; // 不需要重新绘制
        }
    }
    
    // 创建新的障碍物信息
    ObstacleInfo info(id, type, x, y, radius);
    m_obstacles[id] = info;
    
    // // 添加调试输出
    // QString typeStr;
    // QString staticStr = isStaticObstacle(type) ? " (Static)" : " (Dynamic)";
    // switch (type) {
    //     case Mountain: typeStr = "Mountain"; break;
    //     case Radar: typeStr = "Radar"; break;
    //     case Cloud: typeStr = "Cloud"; break;
    //     default: typeStr = "Unknown"; break;
    // }
    // qDebug() << "[Minimap] Added obstacle:" << id << "at (" << x << "," << y << ") radius" << radius 
    //          << "type" << typeStr << staticStr;

    update();
}

//清除所有障碍物
void MinimapWidget::clearObstacles()
{
    m_obstacles.clear();
    update();
}

//清除动态障碍物
//动态障碍物：雷云
void MinimapWidget::clearDynamicObstacles()
{
    QList<QString> keysToRemove;
    //遍历所有障碍物，检查是否为动态障碍物
    for (auto it = m_obstacles.begin(); it != m_obstacles.end(); ++it) {
        if (isDynamicObstacle(it.value().type)) {
            keysToRemove.append(it.key());
        }
    }
    
    for (const QString &key : keysToRemove) {
        m_obstacles.remove(key);
    }
    
    if (!keysToRemove.isEmpty()) {
        update();
        //qDebug() << "[Minimap] Cleared" << keysToRemove.size() << "dynamic obstacles";
    }
}

/*
@brief 清除静态障碍物
@note 清除静态障碍物，静态障碍物为山体、雷达
*/
void MinimapWidget::clearStaticObstacles()
{
    QList<QString> keysToRemove;
    //遍历所有障碍物，检查是否为静态障碍物
    for (auto it = m_obstacles.begin(); it != m_obstacles.end(); ++it) {
        if (isStaticObstacle(it.value().type)) {
            keysToRemove.append(it.key());
        }
    }

    for (const QString &key : keysToRemove) {
        m_obstacles.remove(key);
    }
    
    if (!keysToRemove.isEmpty()) {
        update();
        //qDebug() << "[Minimap] Cleared" << keysToRemove.size() << "static obstacles";
    }
}

/*
@brief 清除过期障碍物
@param timeoutMs 过期时间
@note 清除过期障碍物，过期时间为timeoutMs毫秒
*/
void MinimapWidget::clearStaleObstacles(int timeoutMs)
{
    QDateTime currentTime = QDateTime::currentDateTime();
    QList<QString> keysToRemove;
    
    for (auto it = m_obstacles.begin(); it != m_obstacles.end(); ++it) {
        const ObstacleInfo &obstacle = it.value();
        
        // 只清除动态障碍物（雷云），静态障碍物（山体、雷达）永久保留
        if (isDynamicObstacle(obstacle.type) && 
            obstacle.timestamp.msecsTo(currentTime) > timeoutMs) {
            keysToRemove.append(it.key());
        }
    }
    
    for (const QString &key : keysToRemove) {
        m_obstacles.remove(key);
    }
    
    if (!keysToRemove.isEmpty()) {
        update();
        //qDebug() << "[Minimap] Cleared" << keysToRemove.size() << "stale dynamic obstacles";
    }
}

/*
@brief 绘制障碍物
@param painter 画笔
*/
void MinimapWidget::drawObstacles(QPainter &painter)
{
    QRect mapRect = rect().adjusted(m_margin, m_margin, -m_margin, -m_margin);
    
    for (auto it = m_obstacles.begin(); it != m_obstacles.end(); ++it) {
        const ObstacleInfo &obstacle = it.value();
        
        // 将世界坐标转换为窗口坐标
        QPoint widgetPos = mapToWidget(QPoint(obstacle.x, obstacle.y));
        
        // 检查是否在可见区域内
        if (!mapRect.contains(widgetPos)) continue;              
        // 2. 计算无人机和障碍物的显示半径（关键修改）
        const int droneDisplayRadius = qMax(2, static_cast<int>(DRONE_BASE_SIZE * m_zoomLevel / 2)); // 无人机视觉半径
        
        // 3. 计算缩放比例
        double scale = static_cast<double>(width()) / m_mapBounds.width(); // 地图到窗口的缩放比
        int obstacleDisplayRadius = obstaclePhysicalRadius * scale *0.7; // 0.7为微调系数

        // 4. 强制外切：障碍物绘制半径 = 物理半径 + 无人机半径
        int finalObstacleRadius = qMax(4, obstacleDisplayRadius + droneDisplayRadius);

        // 5. 绘制障碍物（圆心对齐）
        QColor obstacleColor;
        switch (obstacle.type) {
            case Mountain://山体
                obstacleColor = m_mountainColor;
                drawMountainObstacle(painter, widgetPos, finalObstacleRadius);
                break;
            case Radar://雷达
                obstacleColor = m_radarColor;
                drawRadarObstacle(painter, widgetPos, finalObstacleRadius);
                break;
            case Cloud://雷云   
                obstacleColor = m_cloudColor;
                drawCloudObstacle(painter, widgetPos, finalObstacleRadius);
                break;
            default:
                obstacleColor = Qt::gray;
                break;
        }        
    }
}

/*
@brief 绘制山体障碍物
@param painter 画笔
@param pos 障碍物位置
@param radius 障碍物半径
@note 绘制山体障碍物
*/
void MinimapWidget::drawMountainObstacle(QPainter &painter, const QPoint &pos, int radius)
{
    // 山体障碍物：绘制三角形图标
    painter.setPen(QPen(m_mountainColor, 2));
    painter.setBrush(QBrush(m_mountainColor, Qt::SolidPattern));

    // 绘制背景圆圈
    painter.drawEllipse(pos.x() - radius, pos.y() - radius, radius * 2, radius * 2);

    // 绘制三角形山峰图标
    QPolygon triangle;
    int iconSize = qMax(8, radius / 2);
    triangle << QPoint(pos.x(), pos.y() - iconSize)           // 顶点
             << QPoint(pos.x() - iconSize, pos.y() + iconSize/2)  // 左下
             << QPoint(pos.x() + iconSize, pos.y() + iconSize/2); // 右下

    painter.setPen(QPen(Qt::white, 2));
    painter.setBrush(QBrush(Qt::white, Qt::SolidPattern));
    painter.drawPolygon(triangle);

    // 添加文字标识
    painter.setPen(QPen(Qt::white, 1));
    painter.setFont(QFont("Arial", 8, QFont::Bold));
    painter.drawText(pos.x() - 10, pos.y() + radius + 12, "山体");
}

/*
@brief 绘制雷达障碍物
@param painter 画笔
@param pos 障碍物位置
@param radius 障碍物半径
@note 绘制雷达障碍物
*/
void MinimapWidget::drawRadarObstacle(QPainter &painter, const QPoint &pos, int radius)
{
    // 雷达站障碍物：绘制雷达扫描图标
    painter.setPen(QPen(m_radarColor, 2));
    painter.setBrush(QBrush(m_radarColor, Qt::SolidPattern));

    // 绘制背景圆圈
    painter.drawEllipse(pos.x() - radius, pos.y() - radius, radius * 2, radius * 2);

    // 绘制雷达扫描扇形
    int iconSize = qMax(8, radius / 2);
    painter.setPen(QPen(Qt::white, 2));
    painter.setBrush(QBrush(Qt::white, Qt::SolidPattern));

    // 绘制雷达底座（矩形）
    QRect base(pos.x() - iconSize/2, pos.y() + iconSize/3, iconSize, iconSize/3);
    painter.drawRect(base);

    // 绘制雷达扫描扇形
    QRect scanArea(pos.x() - iconSize, pos.y() - iconSize, iconSize * 2, iconSize * 2);
    painter.setBrush(QBrush(Qt::white, Qt::Dense4Pattern));
    painter.drawPie(scanArea, 45 * 16, 90 * 16); // 45度到135度的扇形

    // 添加文字标识
    painter.setPen(QPen(Qt::white, 1));
    painter.setFont(QFont("Arial", 8, QFont::Bold));
    painter.drawText(pos.x() - 15, pos.y() + radius + 12, "雷达站");
}

/*
@brief 绘制雷云障碍物
@param painter 画笔
@param pos 障碍物位置
@param radius 障碍物半径
@note 绘制雷云障碍物
*/
void MinimapWidget::drawCloudObstacle(QPainter &painter, const QPoint &pos, int radius)
{
    // 雷云障碍物：绘制云朵和闪电图标，带闪烁效果
    QColor cloudColor = m_cloudColor;

    painter.setPen(QPen(cloudColor, 2));
    painter.setBrush(QBrush(cloudColor, Qt::SolidPattern));

    // 绘制背景圆圈
    painter.drawEllipse(pos.x() - radius, pos.y() - radius, radius * 2, radius * 2);

    // 绘制云朵形状
    int iconSize = qMax(8, radius / 2);
    painter.setPen(QPen(Qt::white, 2));
    painter.setBrush(QBrush(Qt::white, Qt::SolidPattern));

    // 绘制多个重叠的圆形组成云朵
    painter.drawEllipse(pos.x() - iconSize, pos.y() - iconSize/2, iconSize, iconSize);
    painter.drawEllipse(pos.x() - iconSize/2, pos.y() - iconSize, iconSize, iconSize);
    painter.drawEllipse(pos.x(), pos.y() - iconSize/2, iconSize, iconSize);

    // 绘制闪电图标
    painter.setPen(QPen(Qt::yellow, 2));
    painter.setBrush(QBrush(Qt::yellow, Qt::SolidPattern));

    QPolygon lightning;
    lightning << QPoint(pos.x() - 2, pos.y() - iconSize/3)
              << QPoint(pos.x() + 2, pos.y() - iconSize/6)
              << QPoint(pos.x() - 1, pos.y())
              << QPoint(pos.x() + 3, pos.y() + iconSize/3)
              << QPoint(pos.x() - 1, pos.y() + iconSize/6)
              << QPoint(pos.x() + 1, pos.y());
    painter.drawPolygon(lightning);

    // 添加文字标识
    painter.setPen(QPen(Qt::white, 1));
    painter.setFont(QFont("Arial", 8, QFont::Bold));
    painter.drawText(pos.x() - 10, pos.y() + radius + 12, "雷云");
}